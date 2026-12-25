#include "vm/vm.h"

#include <stdio.h>
#include <string.h>

#include "vm/machine.h"
#include "vm/memory.h"
#include "vm/messages.h"
#include "vm/parser.h"

VmProgram vm_programs[2];
int vm_slot;

int vm_lookup_func(const char *name, int unit)
{
    for (int i = 0; i < vm_prog.func_count; i++) {
        const FuncEntry *fn = &vm_prog.funcs[i];
        if ((fn->unit < 0 || fn->unit == unit) && strcmp(fn->name, name) == 0) {
            return i;
        }
    }
    return -1;
}

void vm_copy_name(char *dst, const char *src_name)
{
    size_t len = strlen(src_name);
    if (len >= VM_NAME_BYTES) {
        len = VM_NAME_BYTES - 1;
    }
    memcpy(dst, src_name, len);
    dst[len] = 0;
}

static int ids[2];
#define program_id (ids[vm_slot])
static int next_program_id = 1;
static int compiled_warnings[2]; /* of each slot's last compile, before any run */

static void copy_warnings(VmResult *out)
{
    out->warning_count = vm_prog.warning_count;
    memcpy(out->warnings, vm_prog.warnings, sizeof(VmDiag) * (size_t)vm_prog.warning_count);
}

static bool ends_with(const char *s, const char *suffix)
{
    size_t n = strlen(s);
    size_t m = strlen(suffix);
    return n >= m && strcmp(s + n - m, suffix) == 0;
}

static int compile(const VmFile *files, int count, const VmHost *with_host, bool single, VmResult *out)
{
    vm_slot = 1 - vm_slot;
    memset(out, 0, sizeof *out);
    memset(&vm_src.diag, 0, sizeof vm_src.diag);
    memset(&vm_src.depth, 0, sizeof vm_src.depth);
    vm_src.phase = VM_ERR_COMPILE;
    program_id = 0;
    vm_prog.node_count = 0;
    vm_prog.func_count = 0;
    vm_prog.signature_count = 0;
    vm_prog.struct_count = 0;
    vm_prog.row_count = 0;
    vm_prog.global_count = 0;
    vm_prog.global_cells = 0;
    vm_prog.text_count = 0;
    vm_prog.text_cells = 0;
    vm_prog.text_bytes = 0;
    vm_prog.warning_count = 0;
    vm_prog.host = with_host;
    vm_src.count = 0;
    memset(vm_src.included, 0, sizeof vm_src.included);
    memset(vm_src.hosted, 0, sizeof vm_src.hosted);
    if (setjmp(vm_src.escape) != 0) {
        copy_warnings(out);
        out->diag = vm_src.diag;
        return 0;
    }
    if (count > VM_MAX_FILES) {
        vm_fail_in(-1, 0, 0, "arquivos demais no projeto (limite de %d)", VM_MAX_FILES);
    }
    for (int i = 0; i < count; i++) {
        snprintf(vm_src.names[i], sizeof vm_src.names[i], "%s", files[i].name != NULL ? files[i].name : "");
        vm_src.texts[i] = files[i].text != NULL ? files[i].text : "";
    }
    vm_src.count = count;
    for (int i = 0; i < count; i++) {
        if (single || ends_with(vm_src.names[i], ".c")) {
            vm_parse_unit(i);
        }
    }
    vm_link_program();
    copy_warnings(out);
    compiled_warnings[vm_slot] = vm_prog.warning_count;
    out->ok = true;
    program_id = next_program_id++;
    return program_id;
}

int vm_compile(const VmFile *files, int count, const VmHost *with_host, VmResult *out)
{
    return compile(files, count, with_host, false, out);
}

bool vm_activate(int program, const VmHost *host)
{
    if (!program) return false;
    int slot = program == program_id ? vm_slot : 1 - vm_slot;
    if (ids[slot] != program || vm_programs[slot].host != host) return false;
    vm_slot = slot;
    return true;
}

bool vm_has_function(int program, const char *name)
{
    if (program == 0 || program != program_id) {
        return false;
    }
    int f = vm_lookup_func(name, -1);
    return f >= 0 && vm_prog.funcs[f].body >= 0;
}

bool vm_function_at(int program, int index, VmFunction *out)
{
    for (int i = 0; program != 0 && program == program_id && i < vm_prog.func_count; i++) {
        const FuncEntry *fn = &vm_prog.funcs[i];
        if (fn->body < 0 || index-- > 0) {
            continue;
        }
        vm_copy_name(out->name, fn->name);
        snprintf(out->file, sizeof out->file, "%s", vm_src.names[fn->file]);
        out->file_index = fn->file;
        out->line = fn->line;
        out->is_static = fn->unit >= 0;
        out->params = fn->param_count;
        out->returns = fn->returns != T_VOID;
        return true;
    }
    return false;
}

/* cells: what to lend the function; NULL for one of plain numbers. */
static void call(int program, const char *name, const int32_t *args, int argc, int32_t *cells, int count, int limit, VmResult *out)
{
    memset(out, 0, sizeof *out);
    vm_prog.warning_count = compiled_warnings[vm_slot]; /* the run starts from the compile's */
    copy_warnings(out);
    vm_machine_reset(limit);
    memset(&vm_src.diag, 0, sizeof vm_src.diag);
    vm_src.phase = VM_ERR_RUNTIME;
    if (setjmp(vm_src.escape) != 0) {
        vm_machine_report(out, false);
        copy_warnings(out);
        return;
    }
    if (program == 0 || program != program_id) {
        vm_fail_in(-1, 0, 0, "o programa foi recompilado ou não compilou");
    }
    int f = vm_lookup_func(name, -1);
    if (f < 0 || vm_prog.funcs[f].body < 0) {
        vm_fail_in(-1, 0, 0, "referência indefinida para '%s'", name);
    }
    if (argc != vm_prog.funcs[f].param_count) {
        vm_fail_in(vm_prog.funcs[f].file, vm_prog.funcs[f].line, vm_prog.funcs[f].col,
                "'%s' precisa receber %d argumento(s), mas o jogo chama com %d", name, vm_prog.funcs[f].param_count, argc);
    }
    if (vm_real(vm_prog.funcs[f].returns) || vm_is_struct(vm_prog.funcs[f].returns) || vm_is_callback(vm_prog.funcs[f].returns) ||
        vm_prog.funcs[f].variadic)
        vm_fail_in(vm_prog.funcs[f].file, vm_prog.funcs[f].line, vm_prog.funcs[f].col, "assinatura de função incompatível");
    for (int i = 0; i < argc; i++) {
        const Param *p = &vm_prog.funcs[f].params[i];
        if (vm_is_callback(p->type) || vm_real(p->type) || vm_is_struct(p->type))
            vm_fail_in(vm_prog.funcs[f].file, vm_prog.funcs[f].line, vm_prog.funcs[f].col,
                       "assinatura de função incompatível");
    }
    int32_t lent[2] = {0, count};
    if (cells != NULL) {
        lent[0] = mem_lend(cells, count);
    }
    vm_machine_run(f, cells != NULL ? lent : args);
    if (cells != NULL) {
        mem_take_back(cells, count);
    }
    vm_machine_report(out, true);
    copy_warnings(out); /* the run may have added some, like an overflow */
}

void vm_call(int program, const char *name, const int32_t *args, int argc, int limit, VmResult *out)
{
    call(program, name, args, argc, NULL, 0, limit, out);
}

bool vm_takes_array(int program, const char *name)
{
    int f = program != 0 && program == program_id ? vm_lookup_func(name, -1) : -1;
    return f >= 0 && vm_prog.funcs[f].param_count == 2 && vm_prog.funcs[f].params[0].type == T_INT_PTR && vm_prog.funcs[f].params[1].type == T_INT;
}

void vm_call_with_array(int program, const char *name, int32_t *cells, int count, int limit, VmResult *out)
{
    call(program, name, NULL, 2, cells, count, limit, out);
}

void vm_run(const char *source, VmResult *out)
{
    VmFile file = {"", source};
    static VmResult compiled; /* large */
    int program = compile(&file, 1, NULL, true, &compiled);
    if (program == 0) {
        *out = compiled;
        return;
    }
    if (!vm_has_function(program, "main")) {
        memset(out, 0, sizeof *out);
        copy_warnings(out);
        out->diag.line = 1;
        out->diag.col = 1;
        snprintf(out->diag.msg, sizeof out->diag.msg, "%s", vm_text("o programa precisa começar com 'int main(void)'"));
        return;
    }
    vm_call(program, "main", NULL, 0, 0, out);
}

void vm_format_warning(const VmDiag *d, const char *filename, char *out, size_t size)
{
    snprintf(out, size, "%s:%d:%d: %s: %s", d->file[0] != 0 ? d->file : filename, d->line, d->col, vm_text("aviso"), d->msg);
}

void vm_format_diag(const VmDiag *d, const char *filename, char *out, size_t size)
{
    snprintf(out, size, "%s:%d:%d: %s: %s", d->file[0] != 0 ? d->file : filename, d->line, d->col, vm_text("erro"), d->msg);
}
