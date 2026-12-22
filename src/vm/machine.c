#include "vm/machine.h"

#include "vm/types.h"

#include <math.h>
#include <float.h>
#include <stdio.h>
#include <string.h>

#include "vm/lib.h"
#include "vm/memory.h"
#include "vm/messages.h"

static int call_stack[VM_CALL_DEPTH]; /* indices in vm_prog.funcs */
static int call_depth;
static int steps;
static bool in_print, printed_variable;
static int step_limit;
/* Where the statement just run sends the program. */
static enum { FLOW_NEXT, FLOW_BREAK, FLOW_CONTINUE, FLOW_RETURN } flow;
static double real_return;
static int32_t return_value;
static char out_buf[VM_OUTPUT_BYTES];
static size_t out_len;
static const Node *host_call;  /* the call running a host function */
static VmSnapshot trace[VM_TRACE_STEPS];
enum { TAIL = VM_TRACE_STEPS - VM_TRACE_HEAD, SAMPLE_PERIOD = 16 };
static int tail_next, skipped;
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
    return vm_scalar_bytes(t);
}

/* A value as a place of this type keeps it. */
static int32_t fit(VmType t, int32_t value)
{
    if (t == T_SHORT) return (int16_t)(uint16_t)value;
    if (t == T_USHORT) return (uint16_t)value;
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
    snap->step = steps + 1;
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
    if (trace_count < VM_TRACE_HEAD) {
        take_snapshot(&trace[trace_count++]);
    } else {
        /* Sample long loops without taking a full snapshot on every tick.
         * The clock is independent of the extra work charged by library calls. */
        if (skipped == 0) {
            take_snapshot(&trace[VM_TRACE_HEAD + tail_next]);
            tail_next = (tail_next + 1) % TAIL;
            if (trace_count < VM_TRACE_STEPS) trace_count++;
            else trace_truncated = true;
        } else {
            trace_truncated = true;
        }
        skipped = (skipped + 1) % SAMPLE_PERIOD;
    }
    if (++steps > step_limit) {
        vm_src.phase = VM_ERR_STEPS;
        fail_node(n, "o programa passou de %d passos sem terminar (laço sem fim, ou a mesma conta refeita muitas vezes?)", step_limit);
    }
}

/* --- calls -------------------------------------------------------------------- */

static int32_t eval(int idx);
static double eval_real(int idx);

static double rounded(double x, VmType type, const Node *n)
{
    if (!isfinite(x) || (type == T_FLOAT && fabs(x) > FLT_MAX))
        fail_node(n, "número decimal inválido ou fora do intervalo");
    return type == T_FLOAT ? (double)(float)x : x;
}

static bool truth(int idx)
{
    return vm_real(at(idx)->type) ? eval_real(idx) != 0 : eval(idx) != 0;
}

static int32_t integral(double x, VmType type, const Node *n)
{
    if (type == T_BOOL) return x != 0;
    x = trunc(x);
    bool uns = vm_unsigned_rank(type) || type == T_USHORT;
    double low = uns ? 0 : type == T_CHAR ? INT8_MIN : type == T_SHORT ? INT16_MIN : INT32_MIN;
    double high = type == T_CHAR ? INT8_MAX : type == T_SHORT ? INT16_MAX :
                  type == T_USHORT ? UINT16_MAX : uns ? (double)UINT32_MAX : (double)INT32_MAX;
    if (!isfinite(x) || x < low || x > high) fail_node(n, "número decimal inválido ou fora do intervalo");
    return (int32_t)(int64_t)x;
}

static int32_t converted(int idx, VmType type)
{
    return vm_real(at(idx)->type) ? integral(eval_real(idx), type, at(idx)) : fit(type, eval(idx));
}

static void exec(int idx);

static int32_t call_function(int f, const int32_t *args, const double *reals, int argc, int result_slot, const Node *from)
{
    const FuncEntry *fn = &vm_prog.funcs[f];
    if (call_depth >= VM_CALL_DEPTH) {
        fail_node(from, "a pilha de chamadas estourou: mais de %d chamadas aninhadas (recursão sem fim?)", VM_CALL_DEPTH);
    }
    /* A record returned is copied into the caller's frame: find its place
     * while that frame is still the current one. */
    const bool record = vm_is_struct(fn->returns);
    const int record_bytes = record ? type_bytes(fn->returns) : 0;
    int32_t result_at = 0;
    if (record) {
        if (result_slot < 0) {
            fail_node(from, "'%s' devolve struct ou union, e não há lugar para guardar o retorno", fn->name);
        }
        result_at = mem_slot_address(result_slot);
        mem_declare_temp(fn->returns, result_slot, record_bytes);
    }
    if (!mem_push_frame(fn->cells)) {
        fail_node(from, "a pilha de chamadas estourou: sem espaço para as variáveis de '%s'", fn->name);
    }
    int mark = mem_scope_mark();
    call_stack[call_depth++] = f;
    if (coverage != NULL && f >= 0 && f < VM_MAX_FUNCS && coverage->calls[f] < UINT16_MAX) {
        coverage->calls[f]++;
    }
    for (int i = 0; i < argc; i++) {
        const Param *p = &fn->params[i];
        if (vm_real(p->type)) {
            mem_declare_record(p, vm_scalar_bytes(p->type));
            mem_write_real(mem_slot_address(p->slot), p->type, reals[i], from);
        } else if (vm_is_struct(p->type)) {
            int bytes = vm_prog.structs[p->type / 4 - BASE_STRUCT].bytes;
            mem_declare_record(p, bytes);
            mem_copy(mem_slot_address(p->slot), args[i], bytes, from);
        } else {
            mem_declare_param(p, p->slot, fit(p->type, args[i]));
        }
    }
    exec(fn->body);
    if (flow != FLOW_RETURN) real_return = 0;
    int32_t result = 0;
    if (flow == FLOW_RETURN && record) {
        mem_copy(result_at, return_value, record_bytes, from); /* before the frame goes */
        result = result_at;
    } else if (flow == FLOW_RETURN && !vm_real(fn->returns)) {
        result = fit(fn->returns, return_value);
    } else if (record) {
        fail_node(from, "'%s' devolve struct ou union e terminou sem return", fn->name);
    }
    flow = FLOW_NEXT;
    call_depth--;
    mem_scope_end(mark);
    mem_pop_frame();
    return result;
}

static int32_t eval_call(const Node *n)
{
    int32_t args[VM_MAX_PARAMS];
    double reals[VM_MAX_PARAMS];
    int argc = 0;
    for (int a = n->b; a >= 0 && argc < VM_MAX_PARAMS; a = at(a)->next) {
        VmType type = n->kind == N_CALL ? vm_prog.funcs[n->value].params[argc].type : T_INT;
        if (vm_real(type)) reals[argc] = rounded(eval_real(a), type, n);
        else args[argc] = converted(a, type);
        argc++;
    }
    tick(n);
    if (n->kind == N_CALL) {
        int f = n->indirect ? eval(n->a) : n->value;
        if (n->indirect && (f < 0 || f >= vm_prog.func_count || vm_prog.funcs[f].body < 0 ||
                            !same_callback(&vm_prog.funcs[f], &vm_prog.funcs[n->value]))) {
            vm_fail_in(n->file, n->line, n->col, "assinatura de função incompatível");
        }
        return call_function(f, args, reals, argc, n->result, n);
    }
    if (n->kind == N_LIB) {
        int work = 0;
        int32_t value = lib_call(n->value, args, n, &work);
        if (work > 0) {
            steps += work / 4; /* a long text is not free */
            if (steps > step_limit) {
                vm_src.phase = VM_ERR_STEPS;
                fail_node(n, "o programa passou de %d passos sem terminar (laço sem fim, ou a mesma conta refeita muitas vezes?)", step_limit);
            }
        }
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
    uint64_t a = (uint32_t)eval(n->a);
    uint64_t b = n->b >= 0 ? (uint32_t)eval(n->b) : 1;
    int64_t bytes = a > VM_HEAP_CELLS * 4 || b > VM_HEAP_CELLS * 4 ? -1 : (int64_t)(a * b);
    tick(n);
    int32_t got = mem_alloc(bytes, n->b >= 0, n);
    if (coverage != NULL && call_depth > 0) {
        const int f = call_stack[call_depth - 1];
        if (f >= 0 && f < VM_MAX_FUNCS && coverage->allocs[f] < UINT16_MAX) {
            coverage->allocs[f]++;
        }
    }
    return got;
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

static double real_op(BinOp op, double x, double y, VmType type, const Node *n)
{
    x = rounded(x, type, n);
    y = rounded(y, type, n);
    switch (op) {
    case OP_ADD: return rounded(x + y, type, n);
    case OP_SUB: return rounded(x - y, type, n);
    case OP_MUL: return rounded(x * y, type, n);
    case OP_DIV:
        if (y == 0) fail_node(n, "divisão por zero: o divisor é 0 neste ponto");
        return rounded(x / y, type, n);
    case OP_LT: return x < y;
    case OP_LE: return x <= y;
    case OP_GT: return x > y;
    case OP_GE: return x >= y;
    case OP_EQ: return x == y;
    case OP_NE: return x != y;
    default: fail_node(n, "número decimal inválido ou fora do intervalo");
    }
}

static double real_binary(const Node *n)
{
    double x = eval_real(n->a);
    double y = eval_real(n->b);
    return real_op(n->op, x, y, vm_common(n->op, at(n->a)->type, at(n->b)->type), n);
}

static double change_real(const Node *n)
{
    bool local = n->kind == N_SET || n->kind == S_ASSIGN;
    int rhs = local ? n->a : n->b;
    int32_t addr = local ? mem_slot_address(n->slot) : eval(n->a);
    double value = eval_real(rhs);
    double old = 0;
    if (n->op != OP_NONE) {
        old = mem_read_real(addr, n->type, n);
        value = real_op(n->op, old, value, vm_common(n->op, n->type, at(rhs)->type), n);
    }
    value = rounded(value, n->type, n);
    mem_write_real(addr, n->type, value, n);
    return n->value ? old : value;
}

/* Follow only branches actually evaluated, including calls inside printf. */
static void note_print_operand(const Node *n)
{
    if (in_print && (n->kind == N_VAR || n->kind == N_LOAD || n->kind == N_SET || n->kind == N_PUT)) {
        printed_variable = true;
    }
}

static double eval_real(int idx)
{
    const Node *n = at(idx);
    if (!vm_real(n->type)) {
        int32_t x = eval(idx);
        return vm_unsigned_rank(n->type) ? (double)(uint32_t)x : (double)x;
    }
    double value;
    note_print_operand(n);
    switch (n->kind) {
    case N_NUM: value = n->real; break;
    case N_VAR: value = mem_read_real(mem_slot_address(n->slot), n->type, n); break;
    case N_LOAD: value = mem_read_real(eval(n->a), n->type, n); break;
    case N_CAST: value = eval_real(n->a); break;
    case N_NEG: value = -eval_real(n->a); break;
    case N_BIN: value = real_binary(n); break;
    case N_COND: value = eval_real(truth(n->a) ? n->b : n->c); break;
    case N_SET: case N_PUT: return change_real(n);
    case N_CALL: eval_call(n); value = real_return; break;
    default: fail_node(n, "número decimal inválido ou fora do intervalo");
    }
    return rounded(value, n->type, n);
}

static int32_t eval_binary(const Node *n)
{
    if (n->op == OP_AND) {
        return truth(n->a) && truth(n->b);
    }
    if (n->op == OP_OR) {
        return truth(n->a) || truth(n->b);
    }
    if (vm_real(at(n->a)->type) || vm_real(at(n->b)->type)) return (int32_t)real_binary(n);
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
        int64_t count = vm_unsigned_rank(at(rhs)->type) ? (int64_t)(uint32_t)value : value;
        return move_pointer(n->op, old, count, pointed_bytes(n->type), n);
    }
    return fit(n->type, arithmetic(n->op, old, value, n, vm_unsigned_op(n->op, n->type, at(rhs)->type)));
}

/* "x = e", "x += e" and "x++" used as values. */
static int32_t eval_set(const Node *n)
{
    int32_t value = converted(n->a, n->op == OP_NONE ? n->type : at(n->a)->type);
    int32_t old = n->op != OP_NONE ? fit(n->type, mem_slot(n->slot)) : 0;
    int32_t now = updated(n, old, value);
    mem_set_slot(n->slot, now);
    return n->value != 0 ? old : now;
}

static int32_t eval_put(const Node *n)
{
    int32_t addr = eval(n->a);
    int32_t value = converted(n->b, n->op == OP_NONE ? n->type : at(n->b)->type);
    int32_t old = n->op != OP_NONE ? fit(n->type, mem_load(addr, size_of(n->type), n)) : 0;
    int32_t now = updated(n, old, value);
    mem_store(addr, now, size_of(n->type), n);
    return n->value != 0 ? old : now;
}

static int32_t eval_offset(const Node *n)
{
    int32_t pointer = eval(n->a);
    int64_t count = eval(n->b);
    if (vm_unsigned_rank(at(n->b)->type)) count = (uint32_t)count;
    if (n->cells > 0) {
        mem_check_index(count, n->cells, n->strict, n);
    }
    return move_pointer(n->op, pointer, count, n->value, n);
}

static int32_t eval(int idx)
{
    const Node *n = at(idx);
    note_print_operand(n);
    switch (n->kind) {
    case N_NUM: return n->value;
    case N_VAR: return fit(n->type, mem_slot(n->slot));
    case N_ADDR: return mem_slot_address(n->slot);
    case N_STATIC: return n->value;
    case N_LOAD: return vm_is_struct(n->type) ? eval(n->a) : fit(n->type, mem_load(eval(n->a), size_of(n->type), n));
    case N_FIELD: return mem_field(eval(n->a), n->value, n->cells, n);
    case N_CAST: return converted(n->a, n->type);
    case N_OFFSET: return eval_offset(n);
    case N_DISTANCE: {
        int32_t a = eval(n->a);
        return mem_distance(a, eval(n->b), n->value, n);
    }
    case N_NEG: {
        int32_t v = eval(n->a);
        if ((n->type == T_INT || n->type == T_LONG) && v == INT32_MIN) {
            warn_overflow(n);
        }
        return wrap32(-(int64_t)v);
    }
    case N_NOT: return !truth(n->a);
    case N_BIN: return eval_binary(n);
    case N_COND: return eval(truth(n->a) ? n->b : n->c);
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
    const bool outer = in_print;
    in_print = true;
    int arg = n->b;
    for (const char *p = n->fmt; *p != 0; p++) {
        char text[2] = {*p, 0};
        if (*p != '%' || *++p == '%') {
            out_append(text, n);
            continue;
        }
        int length = lib_specifier(p); /* the parser checked the arguments */
        if (vm_real(at(arg)->type)) {
            char format[12], formatted[512];
            snprintf(format, sizeof format, "%%%.*s", length, p);
            snprintf(formatted, sizeof formatted, format, eval_real(arg));
            out_append(formatted, n);
        } else {
            int32_t value = eval(arg);
            out_append(lib_format(p, length, value, n), n);
        }
        p += length - 1;
        arg = at(arg)->next;
    }
    in_print = outer;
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
        } else if (vm_real(n->type)) {
            mem_write_real(addr, n->type, rounded(eval_real(n->a), n->type, n), n);
        } else {
            mem_store(addr, converted(n->a, n->type), size_of(n->type), n);
        }
    }
}

static void exec_decl(const Node *n)
{
    if (n->a >= 0) {
        if (vm_real(n->type)) {
            double value = rounded(eval_real(n->a), n->type, n);
            mem_declare(n, true);
            mem_write_real(mem_slot_address(n->slot), n->type, value, n);
        } else {
            int32_t value = converted(n->a, n->type);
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
        exec_decl(at(n->d));
    }
}

static void exec_store(const Node *n)
{
    int32_t addr = eval(n->a);
    int32_t value = converted(n->b, n->op == OP_NONE ? n->type : at(n->b)->type);
    int32_t old = n->op != OP_NONE ? fit(n->type, mem_load(addr, size_of(n->type), n)) : 0;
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
    while ((n->b < 0 || truth(n->b)) && exec_turn(n, n->d)) {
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
        if (vm_real(n->type)) { change_real(n); break; }
        int32_t value = converted(n->a, n->op == OP_NONE ? n->type : at(n->a)->type);
        mem_set_slot(n->slot, updated(n, fit(n->type, mem_slot(n->slot)), value));
        break;
    }
    case S_STORE: if (vm_real(n->type)) change_real(n); else exec_store(n); break;
    case S_COPY: exec_copy(n); break;
    case S_SWITCH: exec_switch(n); break;
    case S_PRINTF: exec_printf(n); break;
    case S_CALL: if (vm_real(at(n->a)->type)) eval_real(n->a); else eval(n->a); break;
    case S_IF: exec(truth(n->a) ? n->b : n->c); break;
    case S_WHILE:
        while (truth(n->a) && exec_turn(n, n->b)) {
        }
        break;
    case S_DO:
        while (exec_turn(n, n->b) && truth(n->a)) {
        }
        break;
    case S_BREAK: flow = FLOW_BREAK; break;
    case S_CONTINUE: flow = FLOW_CONTINUE; break;
    case S_FOR: exec_for(n); break;
    case S_BLOCK: exec_block(n); break;
    case S_RETURN: {
        VmType type = vm_prog.funcs[call_stack[call_depth - 1]].returns;
        if (vm_real(type)) real_return = n->a >= 0 ? rounded(eval_real(n->a), type, n) : 0;
        else return_value = n->a >= 0 ? converted(n->a, type) : 0;
        flow = FLOW_RETURN;
        break;
    }
    default: break;
    }
}

/* --- runs --------------------------------------------------------------------- */

void vm_machine_reset(int limit)
{
    mem_reset();
    call_depth = 0;
    steps = 0;
    in_print = printed_variable = false;
    step_limit = limit > 0 ? limit : VM_STEP_LIMIT;
    tail_next = skipped = 0;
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
    return_value = call_function(func, args, NULL, argc, -1, &from);
}

void vm_machine_report(VmResult *out, bool ok)
{
    out->ok = ok;
    out->steps = steps;
    out->peak_heap_bytes = mem_heap_peak();
    out->printed_variable = printed_variable;
    out->trace_count = trace_count;
    out->trace_truncated = trace_truncated;
    int split = trace_count == VM_TRACE_STEPS ? tail_next : 0;
    if (!split) {
        memcpy(out->trace, trace, sizeof(VmSnapshot) * (size_t)trace_count);
    } else {
        memcpy(out->trace, trace, sizeof(VmSnapshot) * VM_TRACE_HEAD);
        memcpy(out->trace + VM_TRACE_HEAD, trace + VM_TRACE_HEAD + split, sizeof(VmSnapshot) * (size_t)(TAIL - split));
        memcpy(out->trace + VM_TRACE_STEPS - split, trace + VM_TRACE_HEAD, sizeof(VmSnapshot) * (size_t)split);
    }
    take_snapshot(&out->last);
    snprintf(out->output, sizeof out->output, "%s", out_buf);
    if (ok) {
        out->exit_code = return_value;
        out->leaked_blocks = mem_leaks(&out->leak);
    } else {
        out->diag = vm_src.diag;
    }
}
