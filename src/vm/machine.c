#include "vm/machine.h"

#include <stdio.h>
#include <string.h>

#include "vm/lib.h"
#include "vm/memory.h"
#include "vm/messages.h"

static int call_stack[VM_CALL_DEPTH]; /* indices in vm_prog.funcs */
static int call_depth;
static int steps;
static int step_limit;
/* Where the statement just run sends the program. */
static enum { FLOW_NEXT, FLOW_BREAK, FLOW_CONTINUE, FLOW_RETURN } flow;
static int32_t return_value;
static char out_buf[VM_OUTPUT_BYTES];
static size_t out_len;
static const Node *host_call;  /* the call running a host function */
static VmSnapshot trace[VM_TRACE_STEPS];
static int trace_count;
static bool trace_truncated;
static const Node *last_node;   /* the step being run */

static const Node *at(int node)
{
    return &vm_prog.nodes[node];
}

static RATOS_NORETURN void fail_node(const Node *n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_vfail_in(n->file, n->line, n->col, fmt, ap);
}

/* Says, once per line, that a signed operation overflowed. In C that is
 * undefined behavior; the RatVM wraps on purpose, so this is a warning
 * and not an error. */
static void warn_overflow(const Node *n)
{
    const char *text = vm_text("estouro de int com sinal: em C isto é indefinido; a RatVM dá a volta em 32 bits");
    for (int i = 0; i < vm_prog.warning_count; i++) {
        if (vm_prog.warnings[i].line == n->line && strcmp(vm_prog.warnings[i].msg, text) == 0) {
            return;
        }
    }
    if (vm_prog.warning_count >= VM_MAX_WARNINGS) {
        return;
    }
    VmDiag *w = &vm_prog.warnings[vm_prog.warning_count++];
    snprintf(w->file, sizeof w->file, "%s", n->file >= 0 && n->file < vm_src.count ? vm_src.names[n->file] : "");
    w->line = n->line;
    w->col = n->col;
    snprintf(w->msg, sizeof w->msg, "%s", text);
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

int vm_host_steps(void)
{
    return steps;
}

int vm_host_line(void)
{
    return host_call != NULL ? host_call->line : 0;
}

int vm_host_file(void)
{
    return host_call != NULL ? host_call->file : -1;
}

/* How many bytes a value of this type takes in memory. */
static int size_of(VmType t)
{
    return vm_is_byte(t) ? 1 : 4;
}

/* A value as a place of this type keeps it. */
static int32_t fit(VmType t, int32_t value)
{
    if (t == T_BOOL) return value != 0;
    return t == T_CHAR ? (int8_t)(uint8_t)((uint32_t)value & 0xFFu) : value;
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

/* --- trace -------------------------------------------------------------------- */

static void take_snapshot(VmSnapshot *snap)
{
    memset(snap, 0, sizeof *snap);
    if (last_node != NULL) {
        snap->line = last_node->line;
        snap->file = last_node->file;
    }
    snap->depth = call_depth;
    for (int i = 0; i < call_depth && i < VM_TRACE_FRAMES; i++) {
        const char *name = vm_prog.funcs[call_stack[call_depth - 1 - i]].name;
        size_t len = strlen(name);
        memcpy(snap->frames[i], name, len < VM_LABEL_BYTES ? len : VM_LABEL_BYTES - 1);
    }
    mem_snapshot(snap);
}

static VmCoverage *coverage;

void vm_record_lines(VmCoverage *c)
{
    coverage = c;
}

bool vm_line_ran(const VmCoverage *c, int file, int line)
{
    bool inside = file >= 0 && file < VM_COVER_FILES && line > 0 && line < VM_COVER_LINES;
    return inside && (c->ran[file][line / 8] >> (line % 8) & 1) != 0;
}

static void cover(const Node *n)
{
    if (n->file >= 0 && n->file < VM_COVER_FILES && n->line > 0 && n->line < VM_COVER_LINES) {
        coverage->ran[n->file][n->line / 8] |= (uint8_t)(1 << (n->line % 8));
        uint16_t *taken = &coverage->steps[n->file][n->line];
        *taken = (uint16_t)(*taken + (*taken < UINT16_MAX));
    }
}

int vm_line_turns(const VmCoverage *c, int file, int line)
{
    return vm_line_ran(c, file, line) ? c->turns[file][line] : 0;
}

void vm_host_memory(VmSnapshot *out)
{
    take_snapshot(out);
}

static void tick(const Node *n)
{
    last_node = n;
    if (coverage != NULL) {
        cover(n);
    }
    if (trace_count < VM_TRACE_STEPS) {
        take_snapshot(&trace[trace_count++]);
    } else {
        trace_truncated = true;
    }
    if (++steps > step_limit) {
        vm_src.phase = VM_ERR_STEPS;
        fail_node(n, "o programa passou de %d passos sem terminar (laço sem fim, ou a mesma conta refeita muitas vezes?)", step_limit);
    }
}

/* --- calls -------------------------------------------------------------------- */

static int32_t eval(int idx);
static void exec(int idx);

static int32_t call_function(int f, const int32_t *args, int argc, const Node *from)
{
    const FuncEntry *fn = &vm_prog.funcs[f];
    if (call_depth >= VM_CALL_DEPTH) {
        fail_node(from, "a pilha de chamadas estourou: mais de %d chamadas aninhadas (recursão sem fim?)", VM_CALL_DEPTH);
    }
    if (!mem_push_frame(fn->cells)) {
        fail_node(from, "a pilha de chamadas estourou: sem espaço para as variáveis de '%s'", fn->name);
    }
    int mark = mem_scope_mark();
    call_stack[call_depth++] = f;
    for (int i = 0; i < argc; i++) {
        mem_declare_param(&fn->params[i], i * 2, fit(fn->params[i].type, args[i]));
    }
    exec(fn->body);
    int32_t result = flow == FLOW_RETURN ? fit(fn->returns, return_value) : 0;
    flow = FLOW_NEXT;
    call_depth--;
    mem_scope_end(mark);
    mem_pop_frame();
    return result;
}

static int32_t eval_call(const Node *n)
{
    int32_t args[VM_MAX_PARAMS];
    int argc = 0;
    for (int a = n->b; a >= 0 && argc < VM_MAX_PARAMS; a = at(a)->next) {
        args[argc++] = eval(a);
    }
    tick(n);
    if (n->kind == N_CALL) {
        int f = n->indirect ? mem_slot(n->slot) : n->value;
        if (n->indirect && (f < 0 || f >= vm_prog.func_count || vm_prog.funcs[f].body < 0 ||
                            !same_callback(&vm_prog.funcs[f], &vm_prog.funcs[n->value]))) {
            vm_fail_in(n->file, n->line, n->col, "assinatura de função incompatível");
        }
        return call_function(f, args, argc, n);
    }
    if (n->kind == N_LIB) {
        int work = 0;
        int32_t value = lib_call(n->value, args, n, &work);
        steps += work / 4; /* a long text is not free */
        return value;
    }
    const Node *saved = host_call;
    host_call = n;
    int32_t r = vm_prog.host->funcs[n->value].fn(vm_prog.host->ctx, args, argc);
    host_call = saved;
    return r;
}

static int32_t eval_alloc(const Node *n)
{
    int64_t bytes = eval(n->a);
    if (n->b >= 0) {
        bytes *= eval(n->b);
    }
    tick(n);
    return mem_alloc(bytes, n->b >= 0, n);
}

static int32_t eval_free(const Node *n)
{
    int32_t addr = eval(n->a);
    tick(n);
    mem_free(addr, n);
    return 0;
}

/* --- expressions -------------------------------------------------------------- */

static int32_t arithmetic(BinOp op, int64_t x, int64_t y, const Node *n, bool uns)
{
    /* Wrapping add/sub/mul already operate on the same low 32 bits.
     * Avoid multiplying two widened unsigned values as signed int64. */
    if (uns && (op == OP_DIV || op == OP_MOD || op == OP_SHR || (op >= OP_LT && op <= OP_GE))) {
        x = (uint32_t)x;
        if (op != OP_SHR) y = (uint32_t)y;
    }
    switch (op) {
    case OP_ADD: {
        int64_t wide = x + y;
        if (!uns && (wide < INT32_MIN || wide > INT32_MAX)) {
            warn_overflow(n);
        }
        return wrap32(wide);
    }
    case OP_SUB: {
        int64_t wide = x - y;
        if (!uns && (wide < INT32_MIN || wide > INT32_MAX)) {
            warn_overflow(n);
        }
        return wrap32(wide);
    }
    case OP_MUL: {
        int64_t wide = x * y;
        if (!uns && (wide < INT32_MIN || wide > INT32_MAX)) {
            warn_overflow(n);
        }
        return wrap32(wide);
    }
    case OP_DIV:
    case OP_MOD:
        if (y == 0) {
            fail_node(n, "divisão por zero: o divisor é 0 neste ponto");
        }
        if (!uns && x == INT32_MIN && y == -1) {
            warn_overflow(n); /* the one quotient that does not fit */
        }
        return wrap32(op == OP_DIV ? x / y : x % y);
    case OP_LT: return x < y;
    case OP_GT: return x > y;
    case OP_LE: return x <= y;
    case OP_GE: return x >= y;
    case OP_EQ: return x == y;
    case OP_NE: return x != y;
    case OP_BAND: return (int32_t)x & (int32_t)y;
    case OP_BOR: return (int32_t)x | (int32_t)y;
    case OP_XOR: return (int32_t)x ^ (int32_t)y;
    case OP_SHL:
    case OP_SHR:
        if (y < 0 || y > 31) {
            fail_node(n, "um int tem 32 bits: deslocar %d não faz sentido", (int)y);
        }
        return op == OP_SHL ? wrap32((int64_t)((uint64_t)x << y)) : (int32_t)(x >> y);
    default: return 0;
    }
}

static int32_t eval_binary(const Node *n)
{
    if (n->op == OP_AND) {
        return eval(n->a) != 0 && eval(n->b) != 0;
    }
    if (n->op == OP_OR) {
        return eval(n->a) != 0 || eval(n->b) != 0;
    }
    int32_t x = eval(n->a);
    int32_t y = eval(n->b);
    return arithmetic(n->op, x, y, n, vm_unsigned_op(n->op, at(n->a)->type, at(n->b)->type));
}

static int32_t move_pointer(BinOp op, int32_t pointer, int64_t count, int bytes, const Node *n)
{
    return mem_offset(pointer, op == OP_SUB ? -count : count, bytes, n);
}

/* What "*p++" steps over: the size of what p points to. */
static int pointed_bytes(VmType pointer)
{
    VmType t = pointer - 1;
    return vm_is_struct(t) ? vm_prog.structs[t / 4 - BASE_STRUCT].bytes : size_of(t);
}

static int32_t updated(const Node *n, int32_t old, int32_t value)
{
    if (n->op == OP_NONE) {
        return fit(n->type, value);
    }
    int rhs = n->kind == N_PUT || n->kind == S_STORE ? n->b : n->a;
    if (vm_is_pointer(n->type)) {
        int64_t count = at(rhs)->type == T_UINT ? (int64_t)(uint32_t)value : value;
        return move_pointer(n->op, old, count, pointed_bytes(n->type), n);
    }
    return fit(n->type, arithmetic(n->op, old, value, n, vm_unsigned_op(n->op, n->type, at(rhs)->type)));
}

/* "x = e", "x += e" and "x++" used as values. */
static int32_t eval_set(const Node *n)
{
    int32_t value = eval(n->a);
    int32_t old = n->op != OP_NONE ? fit(n->type, mem_slot(n->slot)) : 0;
    int32_t now = updated(n, old, value);
    mem_set_slot(n->slot, now);
    return n->value != 0 ? old : now;
}

static int32_t eval_put(const Node *n)
{
    int32_t addr = eval(n->a);
    int32_t value = eval(n->b);
    int32_t old = n->op != OP_NONE ? mem_load(addr, size_of(n->type), n) : 0;
    int32_t now = updated(n, old, value);
    mem_store(addr, now, size_of(n->type), n);
    return n->value != 0 ? old : now;
}

static int32_t eval_offset(const Node *n)
{
    int32_t pointer = eval(n->a);
    int64_t count = eval(n->b);
    if (at(n->b)->type == T_UINT) count = (uint32_t)count;
    if (n->cells > 0) {
        mem_check_index(count, n->cells, n->strict, n);
    }
    return move_pointer(n->op, pointer, count, n->value, n);
}

static int32_t eval(int idx)
{
    const Node *n = at(idx);
    switch (n->kind) {
    case N_NUM: return n->value;
    case N_VAR: return fit(n->type, mem_slot(n->slot));
    case N_ADDR: return mem_slot_address(n->slot);
    case N_STATIC: return n->value;
    case N_LOAD: return vm_is_struct(n->type) ? eval(n->a) : fit(n->type, mem_load(eval(n->a), size_of(n->type), n));
    case N_FIELD: return mem_field(eval(n->a), n->value, n->cells, n);
    case N_CAST: return fit(n->type, eval(n->a));
    case N_OFFSET: return eval_offset(n);
    case N_DISTANCE: {
        int32_t a = eval(n->a);
        return mem_distance(a, eval(n->b), n->value, n);
    }
    case N_NEG: {
        int32_t v = eval(n->a);
        if (n->type == T_INT && v == INT32_MIN) {
            warn_overflow(n);
        }
        return wrap32(-(int64_t)v);
    }
    case N_NOT: return eval(n->a) == 0;
    case N_BIN: return eval_binary(n);
    case N_COND: return eval(eval(n->a) != 0 ? n->b : n->c);
    case N_SET: return eval_set(n);
    case N_PUT: return eval_put(n);
    case N_CALL:
    case N_LIB:
    case N_HOST: return eval_call(n);
    case N_ALLOC: return eval_alloc(n);
    case N_FREE: return eval_free(n);
    default: return 0;
    }
}

/* --- statements --------------------------------------------------------------- */

static void exec_printf(const Node *n)
{
    int arg = n->b;
    for (const char *p = n->fmt; *p != 0; p++) {
        char text[2] = {*p, 0};
        if (*p != '%' || *++p == '%') {
            out_append(text, n);
            continue;
        }
        int length = lib_specifier(p); /* the parser checked the arguments */
        int32_t value = eval(arg);     /* may print too: before lib_format */
        out_append(lib_format(p, length, value, n), n);
        p += length - 1;
        arg = at(arg)->next;
    }
}

/* The values of an array, a struct or a global, from its address. */
static void run_inits(int first, int32_t base)
{
    for (int i = first; i >= 0; i = at(i)->next) {
        const Node *n = at(i);
        int32_t addr = base + n->value;
        if (n->a < 0) {
            for (int k = 0; k < n->bytes; k++) {
                mem_store(addr + k, n->fmt[k], 1, n);
            }
        } else if (vm_is_struct(n->type)) {
            mem_copy(addr, eval(n->a), n->bytes, n);
        } else {
            mem_store(addr, fit(n->type, eval(n->a)), size_of(n->type), n);
        }
    }
}

static void exec_decl(const Node *n)
{
    if (n->a >= 0) {
        int32_t value = eval(n->a);
        mem_declare(n, true);
        mem_set_slot(n->slot, fit(n->type, value));
    } else {
        /* "int x;" reads as 0 with a warning; an array's cells have no
         * value until written, unless it has a {...} list */
        mem_declare(n, !n->array || n->listed);
        run_inits(n->b, mem_slot_address(n->slot));
    }
    if (n->d >= 0) {
        exec_decl(at(n->d));
    }
}

static void exec_store(const Node *n)
{
    int32_t addr = eval(n->a);
    int32_t value = eval(n->b);
    int32_t old = n->op != OP_NONE ? mem_load(addr, size_of(n->type), n) : 0;
    mem_store(addr, updated(n, old, value), size_of(n->type), n);
}

static void exec_copy(const Node *n)
{
    int32_t to = eval(n->a);
    mem_copy(to, eval(n->b), n->value, n);
}

/* From the label that matches, or the default, down to a break. */
static void exec_switch(const Node *n)
{
    int32_t value = eval(n->a);
    int from = -1;
    for (int s = n->b; s >= 0; s = at(s)->next) {
        if (at(s)->kind == S_CASE && (at(s)->listed ? from < 0 : at(s)->value == value)) {
            from = s;
            if (!at(s)->listed) {
                break;
            }
        }
    }
    int mark = mem_scope_mark();
    for (int s = from; s >= 0 && flow == FLOW_NEXT; s = at(s)->next) {
        exec(s);
    }
    mem_scope_end(mark);
    flow = flow == FLOW_BREAK ? FLOW_NEXT : flow;
}

/* One turn of a loop. Returns false if the loop is over. */
static bool exec_turn(const Node *loop, int body)
{
    if (coverage != NULL && loop->file >= 0 && loop->file < VM_COVER_FILES && loop->line > 0 &&
        loop->line < VM_COVER_LINES) {
        uint16_t *turns = &coverage->turns[loop->file][loop->line];
        if (*turns < UINT16_MAX) {
            (*turns)++;
        }
    }
    exec(body);
    if (flow == FLOW_BREAK) {
        flow = FLOW_NEXT;
        return false;
    }
    if (flow == FLOW_CONTINUE) {
        flow = FLOW_NEXT;
    }
    return flow == FLOW_NEXT;
}

static void exec_for(const Node *n)
{
    int mark = mem_scope_mark();
    if (n->a >= 0) {
        exec(n->a);
    }
    while ((n->b < 0 || eval(n->b) != 0) && exec_turn(n, n->d)) {
        if (n->c >= 0) {
            exec(n->c);
        }
    }
    mem_scope_end(mark);
}

static void exec_block(const Node *n)
{
    int mark = mem_scope_mark();
    for (int s = n->b; s >= 0 && flow == FLOW_NEXT; s = at(s)->next) {
        exec(s);
    }
    mem_scope_end(mark);
}

static void exec(int idx)
{
    if (idx < 0 || flow != FLOW_NEXT) {
        return;
    }
    const Node *n = at(idx);
    tick(n);
    switch (n->kind) {
    case S_DECL: exec_decl(n); break;
    case S_ASSIGN: {
        int32_t value = eval(n->a);
        mem_set_slot(n->slot, updated(n, fit(n->type, mem_slot(n->slot)), value));
        break;
    }
    case S_STORE: exec_store(n); break;
    case S_COPY: exec_copy(n); break;
    case S_SWITCH: exec_switch(n); break;
    case S_PRINTF: exec_printf(n); break;
    case S_CALL: eval(n->a); break;
    case S_IF: exec(eval(n->a) != 0 ? n->b : n->c); break;
    case S_WHILE:
        while (eval(n->a) != 0 && exec_turn(n, n->b)) {
        }
        break;
    case S_DO:
        while (exec_turn(n, n->b) && eval(n->a) != 0) {
        }
        break;
    case S_BREAK: flow = FLOW_BREAK; break;
    case S_CONTINUE: flow = FLOW_CONTINUE; break;
    case S_FOR: exec_for(n); break;
    case S_BLOCK: exec_block(n); break;
    case S_RETURN:
        return_value = n->a >= 0 ? eval(n->a) : 0;
        flow = FLOW_RETURN;
        break;
    default: break;
    }
}

/* --- runs --------------------------------------------------------------------- */

void vm_machine_reset(int limit)
{
    mem_reset();
    call_depth = 0;
    steps = 0;
    step_limit = limit > 0 ? limit : VM_STEP_LIMIT;
    trace_count = 0;
    trace_truncated = false;
    last_node = NULL;
    flow = FLOW_NEXT;
    return_value = 0;
    out_len = 0;
    out_buf[0] = 0;
    host_call = NULL;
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
    return_value = call_function(func, args, argc, &from);
}

void vm_machine_report(VmResult *out, bool ok)
{
    out->ok = ok;
    out->steps = steps;
    out->trace_count = trace_count;
    out->trace_truncated = trace_truncated;
    memcpy(out->trace, trace, sizeof(VmSnapshot) * (size_t)trace_count);
    take_snapshot(&out->last);
    snprintf(out->output, sizeof out->output, "%s", out_buf);
    if (ok) {
        out->exit_code = return_value;
        out->leaked_blocks = mem_leaks(&out->leak);
    } else {
        out->diag = vm_src.diag;
    }
}
