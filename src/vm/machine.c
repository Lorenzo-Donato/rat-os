#include "vm/machine.h"

#include <stdio.h>
#include <string.h>

#include "vm/lib.h"
#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/threads.h"

int vm_calls[VM_CALL_DEPTH]; /* indices in vm_prog.funcs */
int vm_call_depth;
int vm_steps;
bool vm_in_print, vm_printed_variable;
int vm_step_limit;

Flow vm_flow;
double vm_real_return;
int32_t vm_return_value;
static char out_buf[VM_OUTPUT_BYTES];
static size_t out_len;
const Node *vm_host_call;  /* the call running a host function */
VmSnapshot vm_trace[VM_TRACE_STEPS];

int vm_trace_next, vm_trace_skipped;
int vm_trace_count;
bool vm_trace_truncated;
const Node *vm_last_node;   /* the step being run */

RATOS_NORETURN void vm_fail_node(const Node *n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_vfail_in(n->file, n->line, n->col, fmt, ap);
}

static void out_append(const char *s, const Node *from)
{
    size_t n = strlen(s);
    if (out_len + n >= sizeof out_buf) {
        vm_fail_node(from, "a saída passou de %d bytes", (int)sizeof out_buf - 1);
    }
    memcpy(out_buf + out_len, s, n);
    out_len += n;
    out_buf[out_len] = 0;
}

/* --- statements --------------------------------------------------------------- */

/* All the values come first, then the text: an argument that prints by
 * itself does so before the line it is in. */
static void exec_printf(const Node *n)
{
    enum { MOST = sizeof n->fmt / 2 }; /* each one has at least "%d" */
    union {
        int32_t whole;
        double real;
    } values[MOST];
    const bool outer = vm_in_print;
    vm_in_print = true;
    int count = 0;
    for (int arg = n->b; arg >= 0; arg = vm_node(arg)->next, count++) {
        if (vm_real(vm_node(arg)->type)) {
            values[count].real = vm_eval_real(arg);
        } else {
            values[count].whole = vm_eval(arg);
        }
    }
    vm_in_print = outer;
    int arg = n->b;
    int i = 0;
    for (const char *p = n->fmt; *p != 0; p++) {
        char text[2] = {*p, 0};
        if (*p != '%' || *++p == '%') {
            out_append(text, n);
            continue;
        }
        int length = lib_specifier(p); /* the parser checked the arguments */
        if (vm_real(vm_node(arg)->type)) {
            char format[12], formatted[512];
            snprintf(format, sizeof format, "%%%.*s", length, p);
            snprintf(formatted, sizeof formatted, format, values[i].real);
            out_append(formatted, n);
        } else {
            out_append(lib_format(p, length, values[i].whole, n), n);
        }
        p += length - 1;
        arg = vm_node(arg)->next;
        i++;
    }
}

/* The values of an array, a struct or a global, from its address. */
static void run_inits(int first, int32_t base)
{
    for (int i = first; i >= 0; i = vm_node(i)->next) {
        const Node *n = vm_node(i);
        int32_t addr = base + n->value;
        if (n->a < 0) {
            for (int k = 0; k < n->bytes; k++) {
                mem_store(addr + k, n->fmt[k], 1, n);
            }
        } else if (vm_is_struct(n->type)) {
            mem_copy(addr, vm_eval(n->a), n->bytes, n);
        } else if (vm_real(n->type)) {
            mem_write_real(addr, n->type, vm_rounded(vm_eval_real(n->a), n->type, n), n);
        } else {
            mem_store(addr, vm_converted(n->a, n->type), vm_size_of(n->type), n);
        }
    }
}

static void exec_decl(const Node *n)
{
    if (n->a >= 0) {
        if (vm_real(n->type)) {
            double value = vm_rounded(vm_eval_real(n->a), n->type, n);
            mem_declare(n, true);
            mem_write_real(mem_slot_address(n->slot), n->type, value, n);
        } else {
            int32_t value = vm_converted(n->a, n->type);
            mem_declare(n, true);
            mem_set_slot(n->slot, value);
        }
    } else {
        /* "int x;" reads as 0 with a warning; an array's cells have no
         * value until written, unless it has a {...} list */
        mem_declare(n, !n->array || n->listed);
        run_inits(n->b, mem_slot_address(n->slot));
    }
    if (n->d >= 0) {
        exec_decl(vm_node(n->d));
    }
}

static void exec_store(const Node *n)
{
    int32_t addr = vm_eval(n->a);
    int32_t value = vm_converted(n->b, n->op == OP_NONE ? n->type : vm_node(n->b)->type);
    int32_t old = n->op != OP_NONE ? vm_fit(n->type, mem_load(addr, vm_size_of(n->type), n)) : 0;
    mem_store(addr, vm_updated(n, old, value), vm_size_of(n->type), n);
}

static void exec_copy(const Node *n)
{
    int32_t to = vm_eval(n->a);
    mem_copy(to, vm_eval(n->b), n->value, n);
}

/* From the label that matches, or the default, down to a break. */
static void exec_switch(const Node *n)
{
    int32_t value = vm_eval(n->a);
    int from = -1;
    for (int s = n->b; s >= 0; s = vm_node(s)->next) {
        if (vm_node(s)->kind == S_CASE && (vm_node(s)->listed ? from < 0 : vm_node(s)->value == value)) {
            from = s;
            if (!vm_node(s)->listed) {
                break;
            }
        }
    }
    int mark = mem_scope_mark();
    for (int s = from; s >= 0 && vm_flow == FLOW_NEXT; s = vm_node(s)->next) {
        vm_exec(s);
    }
    mem_scope_end(mark);
    vm_flow = vm_flow == FLOW_BREAK ? FLOW_NEXT : vm_flow;
}

/* One turn of a loop. Returns false if the loop is over. */
static bool exec_turn(const Node *loop, int body)
{
    if (vm_coverage != NULL && loop->file >= 0 && loop->file < VM_COVER_FILES && loop->line > 0 &&
        loop->line < VM_COVER_LINES) {
        uint16_t *turns = &vm_coverage->turns[loop->file][loop->line];
        if (*turns < UINT16_MAX) {
            (*turns)++;
        }
    }
    vm_exec(body);
    if (vm_flow == FLOW_BREAK) {
        vm_flow = FLOW_NEXT;
        return false;
    }
    if (vm_flow == FLOW_CONTINUE) {
        vm_flow = FLOW_NEXT;
    }
    return vm_flow == FLOW_NEXT;
}

static void exec_for(const Node *n)
{
    int mark = mem_scope_mark();
    if (n->a >= 0) {
        vm_exec(n->a);
    }
    while ((n->b < 0 || vm_truth(n->b)) && exec_turn(n, n->d)) {
        if (n->c >= 0) {
            vm_exec(n->c);
        }
    }
    mem_scope_end(mark);
}

static void exec_block(const Node *n)
{
    int mark = mem_scope_mark();
    for (int s = n->b; s >= 0 && vm_flow == FLOW_NEXT; s = vm_node(s)->next) {
        vm_exec(s);
    }
    mem_scope_end(mark);
}

void vm_exec(int idx)
{
    if (idx < 0 || vm_flow != FLOW_NEXT) {
        return;
    }
    const Node *n = vm_node(idx);
    vm_tick(n);
    switch (n->kind) {
    case S_DECL: exec_decl(n); break;
    case S_ASSIGN: {
        if (vm_real(n->type)) { vm_change_real(n); break; }
        int32_t value = vm_converted(n->a, n->op == OP_NONE ? n->type : vm_node(n->a)->type);
        mem_set_slot(n->slot, vm_updated(n, vm_fit(n->type, mem_slot(n->slot)), value));
        break;
    }
    case S_STORE: if (vm_real(n->type)) vm_change_real(n); else exec_store(n); break;
    case S_COPY: exec_copy(n); break;
    case S_SWITCH: exec_switch(n); break;
    case S_PRINTF: exec_printf(n); break;
    case S_CALL: if (vm_real(vm_node(n->a)->type)) vm_eval_real(n->a); else vm_eval(n->a); break;
    case S_IF: vm_exec(vm_truth(n->a) ? n->b : n->c); break;
    case S_WHILE:
        while (vm_truth(n->a) && exec_turn(n, n->b)) {
        }
        break;
    case S_DO:
        while (exec_turn(n, n->b) && vm_truth(n->a)) {
        }
        break;
    case S_BREAK: vm_flow = FLOW_BREAK; break;
    case S_CONTINUE: vm_flow = FLOW_CONTINUE; break;
    case S_FOR: exec_for(n); break;
    case S_BLOCK: exec_block(n); break;
    case S_RETURN: {
        VmType type = vm_prog.funcs[vm_calls[vm_call_depth - 1]].returns;
        if (vm_real(type)) vm_real_return = n->a >= 0 ? vm_rounded(vm_eval_real(n->a), type, n) : 0;
        else vm_return_value = n->a >= 0 ? vm_converted(n->a, type) : 0;
        vm_flow = FLOW_RETURN;
        break;
    }
    default: break;
    }
}

/* --- runs --------------------------------------------------------------------- */

void vm_machine_reset(int limit)
{
    mem_reset();
    thr_reset();
    vm_call_depth = 0;
    vm_steps = 0;
    vm_in_print = vm_printed_variable = false;
    vm_step_limit = limit > 0 ? limit : VM_STEP_LIMIT;
    vm_trace_next = vm_trace_skipped = 0;
    vm_trace_count = 0;
    vm_trace_truncated = false;
    vm_last_node = NULL;
    vm_flow = FLOW_NEXT;
    vm_return_value = 0;
    out_len = 0;
    out_buf[0] = 0;
    vm_host_call = NULL;
}

void vm_machine_run(int func, const int32_t *args, int argc)
{
    const FuncEntry *fn = &vm_prog.funcs[func];
    Node from; /* errors in the entry call itself point at the definition */
    memset(&from, 0, sizeof from);
    from.file = fn->file;
    from.line = fn->line;
    from.col = fn->col;
    for (int i = 0; i < vm_prog.text_count; i++) {
        mem_declare_text(&vm_prog.text_at[i], vm_prog.texts + vm_prog.text_at[i].first);
    }
    for (int i = 0; i < vm_prog.global_count; i++) {
        mem_declare_global(&vm_prog.globals[i]);
    }
    for (int i = 0; i < vm_prog.global_count; i++) {
        run_inits(vm_prog.globals[i].inits, vm_prog.globals[i].address);
    }
    vm_return_value = vm_call_function(func, args, NULL, argc, -1, &from);
    thr_finish();
}

void vm_machine_report(VmResult *out, bool ok)
{
    out->ok = ok;
    out->steps = vm_steps;
    out->peak_heap_bytes = mem_heap_peak();
    out->heap_requests = mem_heap_requests();
    out->threads = thr_created();
    out->printed_variable = vm_printed_variable;
    out->trace_count = vm_trace_count;
    out->trace_truncated = vm_trace_truncated;
    int split = vm_trace_count == VM_TRACE_STEPS ? vm_trace_next : 0;
    if (!split) {
        memcpy(out->trace, vm_trace, sizeof(VmSnapshot) * (size_t)vm_trace_count);
    } else {
        memcpy(out->trace, vm_trace, sizeof(VmSnapshot) * VM_TRACE_HEAD);
        memcpy(out->trace + VM_TRACE_HEAD, vm_trace + VM_TRACE_HEAD + split, sizeof(VmSnapshot) * (size_t)(VM_TRACE_TAIL - split));
        memcpy(out->trace + VM_TRACE_STEPS - split, vm_trace + VM_TRACE_HEAD, sizeof(VmSnapshot) * (size_t)split);
    }
    vm_take_snapshot(&out->last);
    snprintf(out->output, sizeof out->output, "%s", out_buf);
    if (ok) {
        out->exit_code = vm_return_value;
        out->leaked_blocks = mem_leaks(&out->leak);
    } else {
        out->diag = vm_src.diag;
    }
}
