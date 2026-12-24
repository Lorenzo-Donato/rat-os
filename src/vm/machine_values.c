/* The machine: the value of each expression. */
#include <float.h>
#include <math.h>

#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/threads.h"
#include "vm/varargs.h"

double vm_rounded(double x, VmType type, const Node *n)
{
    if (!isfinite(x) || (type == T_FLOAT && fabs(x) > FLT_MAX))
        vm_fail_node(n, "número decimal inválido ou fora do intervalo");
    return type == T_FLOAT ? (double)(float)x : x;
}

bool vm_truth(int idx)
{
    return vm_real(vm_node(idx)->type) ? vm_eval_real(idx) != 0 : vm_eval(idx) != 0;
}

static int32_t vm_integral(double x, VmType type, const Node *n)
{
    if (type == T_BOOL) return x != 0;
    x = trunc(x);
    bool uns = vm_unsigned_rank(type) || type == T_USHORT || type == T_UCHAR;
    double low = uns ? 0 : type == T_CHAR ? INT8_MIN : type == T_SHORT ? INT16_MIN : INT32_MIN;
    double high = type == T_CHAR ? INT8_MAX : type == T_UCHAR ? UINT8_MAX : type == T_SHORT ? INT16_MAX :
                  type == T_USHORT ? UINT16_MAX : uns ? (double)UINT32_MAX : (double)INT32_MAX;
    if (!isfinite(x) || x < low || x > high) vm_fail_node(n, "número decimal inválido ou fora do intervalo");
    return (int32_t)(int64_t)x;
}

int32_t vm_converted(int idx, VmType type)
{
    return vm_real(vm_node(idx)->type) ? vm_integral(vm_eval_real(idx), type, vm_node(idx)) : vm_fit(type, vm_eval(idx));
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
            vm_warn_overflow(n);
        }
        return vm_wrap32(wide);
    }
    case OP_SUB: {
        int64_t wide = x - y;
        if (!uns && (wide < INT32_MIN || wide > INT32_MAX)) {
            vm_warn_overflow(n);
        }
        return vm_wrap32(wide);
    }
    case OP_MUL: {
        int64_t wide = x * y;
        if (!uns && (wide < INT32_MIN || wide > INT32_MAX)) {
            vm_warn_overflow(n);
        }
        return vm_wrap32(wide);
    }
    case OP_DIV:
    case OP_MOD:
        if (y == 0) {
            vm_fail_node(n, "divisão por zero: o divisor é 0 neste ponto");
        }
        if (!uns && x == INT32_MIN && y == -1) {
            vm_warn_overflow(n); /* the one quotient that does not fit */
        }
        return vm_wrap32(op == OP_DIV ? x / y : x % y);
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
            vm_fail_node(n, "um int tem 32 bits: deslocar %d não faz sentido", (int)y);
        }
        return op == OP_SHL ? vm_wrap32((int64_t)((uint64_t)x << y)) : (int32_t)(x >> y);
    default: return 0;
    }
}

static double real_op(BinOp op, double x, double y, VmType type, const Node *n)
{
    x = vm_rounded(x, type, n);
    y = vm_rounded(y, type, n);
    switch (op) {
    case OP_ADD: return vm_rounded(x + y, type, n);
    case OP_SUB: return vm_rounded(x - y, type, n);
    case OP_MUL: return vm_rounded(x * y, type, n);
    case OP_DIV:
        if (y == 0) vm_fail_node(n, "divisão por zero: o divisor é 0 neste ponto");
        return vm_rounded(x / y, type, n);
    case OP_LT: return x < y;
    case OP_LE: return x <= y;
    case OP_GT: return x > y;
    case OP_GE: return x >= y;
    case OP_EQ: return x == y;
    case OP_NE: return x != y;
    default: vm_fail_node(n, "número decimal inválido ou fora do intervalo");
    }
}

static double real_binary(const Node *n)
{
    double x = vm_eval_real(n->a);
    double y = vm_eval_real(n->b);
    return real_op(n->op, x, y, vm_common(n->op, vm_node(n->a)->type, vm_node(n->b)->type), n);
}

double vm_change_real(const Node *n)
{
    bool local = n->kind == N_SET || n->kind == S_ASSIGN;
    int rhs = local ? n->a : n->b;
    int32_t addr = local ? mem_slot_address(n->slot) : vm_eval(n->a);
    double value = vm_eval_real(rhs);
    double old = 0;
    if (n->op != OP_NONE) {
        old = mem_read_real(addr, n->type, n);
        value = real_op(n->op, old, value, vm_common(n->op, n->type, vm_node(rhs)->type), n);
    }
    value = vm_rounded(value, n->type, n);
    mem_write_real(addr, n->type, value, n);
    return n->value ? old : value;
}

/* Follow only branches actually evaluated, including calls inside printf. */
static void note_print_operand(const Node *n)
{
    if (vm_in_print && (n->kind == N_VAR || n->kind == N_LOAD || n->kind == N_SET || n->kind == N_PUT)) {
        vm_printed_variable = true;
    }
}

double vm_eval_real(int idx)
{
    const Node *n = vm_node(idx);
    if (!vm_real(n->type)) {
        int32_t x = vm_eval(idx);
        return vm_unsigned_rank(n->type) ? (double)(uint32_t)x : (double)x;
    }
    double value;
    note_print_operand(n);
    switch (n->kind) {
    case N_NUM: value = n->real; break;
    case N_VAR: value = mem_read_real(mem_slot_address(n->slot), n->type, n); break;
    case N_LOAD: value = mem_read_real(vm_eval(n->a), n->type, n); break;
    case N_CAST: value = vm_eval_real(n->a); break;
    case N_NEG: value = -vm_eval_real(n->a); break;
    case N_BIN: value = real_binary(n); break;
    case N_COND: value = vm_eval_real(vm_truth(n->a) ? n->b : n->c); break;
    case N_SET: case N_PUT: return vm_change_real(n);
    case N_CALL: vm_eval_call(n); value = vm_real_return; break;
    case N_VARARG: value = va_next_real(n); break;
    default: vm_fail_node(n, "número decimal inválido ou fora do intervalo");
    }
    return vm_rounded(value, n->type, n);
}

static int32_t eval_binary(const Node *n)
{
    if (n->op == OP_AND) {
        return vm_truth(n->a) && vm_truth(n->b);
    }
    if (n->op == OP_OR) {
        return vm_truth(n->a) || vm_truth(n->b);
    }
    if (vm_real(vm_node(n->a)->type) || vm_real(vm_node(n->b)->type)) return (int32_t)real_binary(n);
    int32_t x = vm_eval(n->a);
    int32_t y = vm_eval(n->b);
    return arithmetic(n->op, x, y, n, vm_unsigned_op(n->op, vm_node(n->a)->type, vm_node(n->b)->type));
}

static int32_t move_pointer(BinOp op, int32_t pointer, int64_t count, int bytes, const Node *n)
{
    return mem_offset(pointer, op == OP_SUB ? -count : count, bytes, n);
}

/* What "*p++" steps over: the size of what p points to. */
static int pointed_bytes(VmType pointer)
{
    VmType t = pointer - 1;
    return vm_is_struct(t) ? vm_prog.structs[t / 4 - BASE_STRUCT].bytes : vm_size_of(t);
}

int32_t vm_updated(const Node *n, int32_t old, int32_t value)
{
    if (n->op == OP_NONE) {
        return vm_fit(n->type, value);
    }
    int rhs = n->kind == N_PUT || n->kind == S_STORE ? n->b : n->a;
    if (vm_is_pointer(n->type)) {
        int64_t count = vm_unsigned_rank(vm_node(rhs)->type) ? (int64_t)(uint32_t)value : value;
        return move_pointer(n->op, old, count, pointed_bytes(n->type), n);
    }
    return vm_fit(n->type, arithmetic(n->op, old, value, n, vm_unsigned_op(n->op, n->type, vm_node(rhs)->type)));
}

/* "x = e", "x += e" and "x++" used as values. */
static int32_t eval_set(const Node *n)
{
    int32_t value = vm_converted(n->a, n->op == OP_NONE ? n->type : vm_node(n->a)->type);
    int32_t old = n->op != OP_NONE ? vm_fit(n->type, mem_slot(n->slot)) : 0;
    int32_t now = vm_updated(n, old, value);
    mem_set_slot(n->slot, now);
    return n->value != 0 ? old : now;
}

static int32_t eval_put(const Node *n)
{
    int32_t addr = vm_eval(n->a);
    int32_t value = vm_converted(n->b, n->op == OP_NONE ? n->type : vm_node(n->b)->type);
    int32_t old = n->op != OP_NONE ? vm_fit(n->type, mem_load(addr, vm_size_of(n->type), n)) : 0;
    int32_t now = vm_updated(n, old, value);
    mem_store(addr, now, vm_size_of(n->type), n);
    return n->value != 0 ? old : now;
}

static int32_t eval_offset(const Node *n)
{
    int32_t pointer = vm_eval(n->a);
    int64_t count = vm_eval(n->b);
    if (vm_unsigned_rank(vm_node(n->b)->type)) count = (uint32_t)count;
    if (n->cells > 0) {
        mem_check_index(pointer, count, n);
    }
    return move_pointer(n->op, pointer, count, n->value, n);
}

int32_t vm_eval(int idx)
{
    const Node *n = vm_node(idx);
    note_print_operand(n);
    switch (n->kind) {
    case N_NUM: return n->value;
    case N_VAR: return vm_fit(n->type, mem_slot(n->slot));
    case N_ADDR: return mem_slot_address(n->slot);
    case N_STATIC: return n->value;
    case N_LOAD: return vm_is_struct(n->type) ? vm_eval(n->a) : vm_fit(n->type, mem_load(vm_eval(n->a), vm_size_of(n->type), n));
    case N_FIELD: return mem_field(vm_eval(n->a), n);
    case N_CAST: return vm_converted(n->a, n->type);
    case N_OFFSET: return eval_offset(n);
    case N_DISTANCE: {
        int32_t a = vm_eval(n->a);
        return mem_distance(a, vm_eval(n->b), n->value, n);
    }
    case N_NEG: {
        int32_t v = vm_eval(n->a);
        if ((n->type == T_INT || n->type == T_LONG) && v == INT32_MIN) {
            vm_warn_overflow(n);
        }
        return vm_wrap32(-(int64_t)v);
    }
    case N_NOT: return !vm_truth(n->a);
    case N_BIN: return eval_binary(n);
    case N_COND: return vm_eval(vm_truth(n->a) ? n->b : n->c);
    case N_SET: return eval_set(n);
    case N_PUT: return eval_put(n);
    case N_CALL:
    case N_LIB:
    case N_HOST: return vm_eval_call(n);
    case N_ALLOC: return vm_eval_alloc(n);
    case N_FREE: return vm_eval_free(n);
    case N_THREAD: return thr_call(n);
    case N_VARARG: return va_call(n);
    default: return 0;
    }
}
