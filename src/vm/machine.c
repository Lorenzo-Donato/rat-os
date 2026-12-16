#include "vm/machine.h"

#include <stdio.h>
#include <string.h>

static int32_t stack[VM_STACK_SLOTS];
static int stack_top;
static int frame;          /* base of the running function's slots */
static int call_depth;
static int steps;
static int step_limit;
static bool returning;
static int32_t return_value;
static char out_buf[VM_OUTPUT_BYTES];
static size_t out_len;
static const Node *host_call;  /* the call running a host function */

static RATOS_NORETURN void fail_node(const Node *n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_vfail_in(n->file, n->line, n->col, fmt, ap);
}

void vm_host_fail(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (host_call == NULL) {
        vm_vfail_in(-1, 0, 0, fmt, ap);
    }
    vm_vfail_in(host_call->file, host_call->line, host_call->col, fmt, ap);
}

int vm_host_line(void)
{
    return host_call != NULL ? host_call->line : 0;
}

static int32_t wrap32(int64_t v)
{
    return (int32_t)(uint32_t)(uint64_t)v;
}

static void out_append(const char *s, const Node *at)
{
    size_t n = strlen(s);
    if (out_len + n >= sizeof out_buf) {
        fail_node(at, "a saída passou de %d bytes", (int)sizeof out_buf - 1);
    }
    memcpy(out_buf + out_len, s, n);
    out_len += n;
    out_buf[out_len] = 0;
}

/* The variables alive while the program runs: declared, and their block
 * or function has not ended yet. Blocks and calls restore this count
 * when they finish. Slots are absolute indices into the stack. */
static int live_slots[VM_STACK_SLOTS];
static char live_names[VM_STACK_SLOTS][VM_NAME_BYTES];
static int live_count;

static VmSnapshot trace[VM_TRACE_STEPS];
static int trace_count;
static bool trace_truncated;

static void live_add(int slot, const char *name)
{
    if (live_count < VM_STACK_SLOTS) {
        live_slots[live_count] = slot;
        vm_copy_name(live_names[live_count], name);
        live_count++;
    }
}

/* The innermost VM_TRACE_VARS variables, so a call shows its own. */
static void record_snapshot(int line)
{
    if (trace_count >= VM_TRACE_STEPS) {
        trace_truncated = true;
        return;
    }
    VmSnapshot *snap = &trace[trace_count++];
    snap->line = line;
    snap->var_count = 0;
    int first = live_count > VM_TRACE_VARS ? live_count - VM_TRACE_VARS : 0;
    for (int i = first; i < live_count; i++) {
        vm_copy_name(snap->names[snap->var_count], live_names[i]);
        snap->values[snap->var_count] = stack[live_slots[i]];
        snap->var_count++;
    }
}

static void tick(const Node *n)
{
    record_snapshot(n->line);
    if (++steps > step_limit) {
        fail_node(n, "o programa passou de %d passos sem terminar (loop infinito?)", step_limit);
    }
}

static int32_t eval(int idx);
static void exec(int idx);

static int32_t call_function(int f, const int32_t *args, int argc, const Node *at)
{
    const FuncEntry *fn = &vm_prog.funcs[f];
    if (call_depth >= VM_CALL_DEPTH) {
        fail_node(at, "a pilha de chamadas estourou: mais de %d chamadas aninhadas (recursão sem fim?)", VM_CALL_DEPTH);
    }
    if (stack_top + fn->slot_count > VM_STACK_SLOTS) {
        fail_node(at, "a pilha de chamadas estourou: sem espaço para as variáveis de '%s'", fn->name);
    }
    int saved_frame = frame;
    int saved_live = live_count;
    frame = stack_top;
    stack_top += fn->slot_count;
    memset(&stack[frame], 0, sizeof(int32_t) * (size_t)fn->slot_count);
    for (int i = 0; i < argc; i++) {
        stack[frame + i] = args[i];
        live_add(frame + i, fn->params[i]);
    }
    call_depth++;
    exec(fn->body);
    int32_t result = returning ? return_value : 0;
    returning = false;
    call_depth--;
    stack_top = frame;
    frame = saved_frame;
    live_count = saved_live;
    return result;
}

static int32_t eval_call(const Node *n)
{
    int32_t args[VM_MAX_PARAMS];
    int argc = 0;
    for (int a = n->b; a >= 0 && argc < VM_MAX_PARAMS; a = vm_prog.nodes[a].next) {
        args[argc++] = eval(a);
    }
    tick(n);
    if (n->op == 1) {
        const VmHostFunc *hf = &vm_prog.host->funcs[n->value];
        const Node *saved = host_call;
        host_call = n;
        int32_t r = hf->fn(vm_prog.host->ctx, args, argc);
        host_call = saved;
        return r;
    }
    return call_function(n->value, args, argc, n);
}

static int32_t eval_binary(const Node *n)
{
    if (n->op == OP_AND) {
        return eval(n->a) != 0 && eval(n->b) != 0;
    }
    if (n->op == OP_OR) {
        return eval(n->a) != 0 || eval(n->b) != 0;
    }
    int64_t x = eval(n->a);
    int64_t y = eval(n->b);
    switch ((BinOp)n->op) {
    case OP_ADD: return wrap32(x + y);
    case OP_SUB: return wrap32(x - y);
    case OP_MUL: return wrap32(x * y);
    case OP_DIV:
    case OP_MOD:
        if (y == 0) {
            fail_node(n, "divisão por zero: o divisor é 0 neste ponto");
        }
        return wrap32(n->op == OP_DIV ? x / y : x % y);
    case OP_LT: return x < y;
    case OP_GT: return x > y;
    case OP_LE: return x <= y;
    case OP_GE: return x >= y;
    case OP_EQ: return x == y;
    case OP_NE: return x != y;
    default: return 0;
    }
}

static int32_t eval(int idx)
{
    const Node *n = &vm_prog.nodes[idx];
    switch (n->kind) {
    case N_NUM: return n->value;
    case N_VAR: return stack[frame + n->slot];
    case N_NEG: return wrap32(-(int64_t)eval(n->a));
    case N_NOT: return eval(n->a) == 0;
    case N_BIN: return eval_binary(n);
    case N_CALL: return eval_call(n);
    default: return 0;
    }
}

static void exec_printf(const Node *n)
{
    int arg = n->b;
    for (const char *p = n->fmt; *p != 0; p++) {
        if (*p != '%') {
            char one[2] = {*p, 0};
            out_append(one, n);
            continue;
        }
        p++;
        if (*p == '%') {
            out_append("%", n);
            continue;
        }
        /* 'd': the parser guaranteed one argument per specifier */
        char num[16];
        snprintf(num, sizeof num, "%d", (int)eval(arg));
        out_append(num, n);
        arg = vm_prog.nodes[arg].next;
    }
}

static void exec(int idx)
{
    if (idx < 0 || returning) {
        return;
    }
    const Node *n = &vm_prog.nodes[idx];
    tick(n);
    switch (n->kind) {
    case S_DECL:
        stack[frame + n->slot] = n->a >= 0 ? eval(n->a) : 0;
        live_add(frame + n->slot, n->name);
        break;
    case S_ASSIGN:
        stack[frame + n->slot] = eval(n->a);
        break;
    case S_PRINTF:
        exec_printf(n);
        break;
    case S_CALL:
        eval_call(&vm_prog.nodes[n->a]);
        break;
    case S_IF:
        if (eval(n->a) != 0) {
            exec(n->b);
        } else if (n->c >= 0) {
            exec(n->c);
        }
        break;
    case S_WHILE:
        while (!returning && eval(n->a) != 0) {
            exec(n->b);
        }
        break;
    case S_FOR:
        if (n->a >= 0) {
            exec(n->a);
        }
        while (!returning && (n->b < 0 || eval(n->b) != 0)) {
            exec(n->d);
            if (n->c >= 0 && !returning) {
                exec(n->c);
            }
        }
        break;
    case S_BLOCK: {
        int alive = live_count;
        for (int s = n->b; s >= 0 && !returning; s = vm_prog.nodes[s].next) {
            exec(s);
        }
        live_count = alive;
        break;
    }
    case S_RETURN:
        return_value = n->a >= 0 ? eval(n->a) : 0;
        returning = true;
        break;
    default:
        break;
    }
}

void vm_machine_reset(int limit)
{
    memset(stack, 0, sizeof stack);
    stack_top = 0;
    frame = 0;
    call_depth = 0;
    steps = 0;
    step_limit = limit > 0 ? limit : VM_STEP_LIMIT;
    live_count = 0;
    trace_count = 0;
    trace_truncated = false;
    returning = false;
    return_value = 0;
    out_len = 0;
    out_buf[0] = 0;
    host_call = NULL;
}

void vm_machine_run(int func, const int32_t *args, int argc)
{
    const FuncEntry *fn = &vm_prog.funcs[func];
    Node at; /* errors in the entry call itself point at the definition */
    memset(&at, 0, sizeof at);
    at.file = fn->file;
    at.line = fn->line;
    at.col = fn->col;
    return_value = call_function(func, args, argc, &at);
}

void vm_machine_report(VmResult *out, bool ok)
{
    out->ok = ok;
    out->steps = steps;
    out->trace_count = trace_count;
    out->trace_truncated = trace_truncated;
    memcpy(out->trace, trace, sizeof(VmSnapshot) * (size_t)trace_count);
    snprintf(out->output, sizeof out->output, "%s", out_buf);
    if (ok) {
        out->exit_code = return_value;
    } else {
        out->diag = vm_src.diag;
    }
}
