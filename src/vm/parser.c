#include "vm/parser.h"

#include <string.h>

#include "vm/decl.h"
#include "vm/parser_parts.h"

/* --- functions ---------------------------------------------------------------- */

/* "int soma(int *v, int n)": what a prototype and a definition share. */
typedef struct {
    char name[VM_NAME_BYTES];
    VmType returns;
    int line, col;
    bool is_static;
    Param params[VM_MAX_PARAMS];
    int param_lines[VM_MAX_PARAMS];
    int param_cols[VM_MAX_PARAMS];
    int param_count;
    bool variadic;
} Signature;

/* "int n", "int *v" or "int v[]", which is the same as "int *v". */
static void parse_param(Signature *sig)
{
    if (!at_type()) {
        vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros são 'int nome' (encontrei '%s')", tok_desc());
    }
    VmType type = parse_type();
    if (type == T_VOID && sig->param_count == 0 && tok_is(")")) {
        return; /* (void) */
    }
    if (tok_accept("(")) {
        if (sig->param_count >= VM_MAX_PARAMS)
            vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
        int pos = sig->param_count++;
        Param *p = &sig->params[pos];
        sig->param_lines[pos] = vm_tok.line;
        sig->param_cols[pos] = vm_tok.col;
        Callback c;
        parse_callback(type, true, &c);
        vm_copy_name(p->name, c.name);
        p->fixed = c.fixed;
        p->type = c.sized ? pointer_to(c.type, c.line, c.col) : c.type; /* int (*t[])(int) */
        return;
    }
    if (type == T_VOID || vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome do parâmetro antes de '%s'", tok_desc());
    }
    if (sig->param_count == VM_MAX_PARAMS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
    }
    int i = sig->param_count++;
    vm_copy_name(sig->params[i].name, vm_tok.text);
    sig->param_lines[i] = vm_tok.line;
    sig->param_cols[i] = vm_tok.col;
    vm_next_token();
    if (tok_is("[")) {
        int length;
        parse_dimensions(&length, &sig->params[i].row);
        type = pointer_to(type, vm_tok.line, vm_tok.col);
    }
    sig->params[i].type = type;
}

/* "(void)", "()" or a list. */
static void parse_params(Signature *sig)
{
    tok_expect("(");
    if (tok_accept(")")) {
        return;
    }
    do {
        if (sig->param_count > 0 && parse_ellipsis()) {
            sig->variadic = true;
            break;
        }
        parse_param(sig);
    } while (tok_accept(","));
    tok_expect(")");
}

static void parse_signature(Signature *sig)
{
    if (strcmp(sig->name, "main") == 0 && sig->returns != T_INT) {
        vm_fail_at(sig->line, sig->col, "o programa precisa começar com 'int main(void)': main devolve int");
    }
    if (sym_host_owns(sig->name)) {
        vm_fail_at(sig->line, sig->col, "'%s' já é uma função da API e não pode ser redefinida", sig->name);
    }
    parse_params(sig);
}

static bool same_signature(const FuncEntry *fn, const Signature *sig)
{
    if (fn->returns != sig->returns || fn->param_count != sig->param_count || fn->variadic != sig->variadic) {
        return false;
    }
    for (int i = 0; i < sig->param_count; i++) {
        if (fn->params[i].type != sig->params[i].type || fn->params[i].row != sig->params[i].row) {
            return false;
        }
    }
    return true;
}

/* Finds the function or adds it, refusing a signature that disagrees
 * with an earlier one. Returns its index. */
static int declare_function(const Signature *sig)
{
    int f = vm_lookup_func(sig->name, sym_unit());
    if (f >= 0) {
        const FuncEntry *fn = &vm_prog.funcs[f];
        if (!same_signature(fn, sig)) {
            vm_fail_at(sig->line, sig->col, "tipos conflitantes para '%s' (declarada antes em %s:%d)",
                       sig->name, vm_src.names[fn->file], fn->line);
        }
        return f;
    }
    if (vm_prog.func_count == VM_MAX_FUNCS) {
        vm_fail_at(sig->line, sig->col, "funções demais (limite de %d)", VM_MAX_FUNCS);
    }
    FuncEntry *fn = &vm_prog.funcs[vm_prog.func_count];
    memset(fn, 0, sizeof *fn);
    vm_copy_name(fn->name, sig->name);
    memcpy(fn->params, sig->params, sizeof fn->params);
    fn->returns = sig->returns;
    fn->param_count = sig->param_count;
    fn->variadic = sig->variadic;
    fn->body = -1;
    fn->unit = sig->is_static ? sym_unit() : -1;
    fn->file = vm_tok.file;
    fn->line = sig->line;
    fn->col = sig->col;
    return vm_prog.func_count++;
}

static void parse_body(int f, const Signature *sig)
{
    FuncEntry *fn = &vm_prog.funcs[f];
    if (fn->body >= 0) {
        vm_fail_at(sig->line, sig->col, "múltipla definição de '%s'; a primeira está em %s:%d",
                   sig->name, vm_src.names[fn->file], fn->line);
    }
    memcpy(fn->params, sig->params, sizeof fn->params);
    fn->file = vm_tok.file;
    fn->line = sig->line;
    fn->col = sig->col;
    sym_function_begin(f);
    parse_loops_open = 0;
    parse_switches_open = 0;
    sym_scope_enter();
    for (int i = 0; i < sig->param_count; i++) {
        VarEntry *v = sym_declare(sig->params[i].name, sig->params[i].type, 0, 0, sig->param_lines[i], sig->param_cols[i]);
        fn->params[i].slot = v->slot;
        v->constant = sig->params[i].fixed;
        v->row = sig->params[i].row;
        v->assigned = true;
        v->read = true; /* an unused parameter is not worth a warning */
    }
    begin_jumps();
    fn->body = parse_block();
    link_jumps(fn->body);
    sym_scope_exit();
    fn->cells = sym_function_cells();
    sym_function_end();
}

/* After a type and a name, at '('. Returns true if it had a body. */
static bool parse_function(Signature *sig)
{
    parse_signature(sig);
    int f = declare_function(sig);
    sym_set_visible(f);
    if (!tok_is("{")) {
        return false;
    }
    parse_body(f, sig);
    return true;
}

static Storage parse_storage(void)
{
    Storage how = {false, false, false};
    int line = 0, col = 0;
    while (tok_word("static") || tok_word("extern") || tok_word("inline")) {
        if (tok_word("inline")) {
            line = vm_tok.line;
            col = vm_tok.col;
        }
        how.is_static = how.is_static || tok_word("static");
        how.is_extern = how.is_extern || tok_word("extern");
        vm_next_token();
    }
    if (line > 0 && !how.is_static) {
        vm_fail_at(line, col, "escreva static inline: sozinho, em C, inline não garante que a função exista para o linker");
    }
    how.is_const = tok_word("const");
    return how;
}

/* Anything outside functions: a function, variables, a type. */
static void parse_outside(void)
{
    if (tok_word("typedef")) {
        vm_next_token();
        parse_typedef();
        return;
    }
    Storage how = parse_storage();
    if (!at_type()) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperava uma função, como 'int main(void) { ... }', antes de '%s'", tok_desc());
    }
    VmType base = parse_base();
    if (tok_accept(";")) {
        return; /* only a struct or an enum */
    }
    do {
        Signature sig;
        memset(&sig, 0, sizeof sig);
        sig.returns = parse_stars(base);
        sig.is_static = how.is_static;
        if (tok_is("(")) { /* a global pointer to a function */
            parse_global_callback(sig.returns, how);
            continue;
        }
        if (vm_tok.kind != TK_IDENT) {
            vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome da função antes de '%s'", tok_desc());
        }
        vm_copy_name(sig.name, vm_tok.text);
        sig.line = vm_tok.line;
        sig.col = vm_tok.col;
        vm_next_token();
        if (!tok_is("(")) {
            parse_global(sig.returns, sig.name, how, sig.line, sig.col);
        } else if (parse_function(&sig)) {
            return;
        }
    } while (tok_accept(","));
    tok_expect(";");
}

void vm_parse_unit(int file)
{
    vm_lex_start(file);
    sym_unit_begin(file);
    types_unit_begin();
    vm_next_token();
    while (vm_tok.kind != TK_EOF) {
        if (parse_static_assert()) continue;
        parse_outside();
    }
}

/* Every function that is called must be defined somewhere. */
void vm_link_program(void)
{
    for (int i = 0; i < vm_prog.func_count; i++) {
        const FuncEntry *fn = &vm_prog.funcs[i];
        if (fn->used && fn->body < 0) {
            vm_fail_in(fn->use_file, fn->use_line, fn->use_col,
                       "referência indefinida para '%s' (declarada, mas nenhum arquivo a define)", fn->name);
        }
    }
    link_globals();
}
