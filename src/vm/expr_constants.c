/* Expressions known before the program runs. */
#include "vm/expr.h"
#include "vm/expr_parts.h"

/* --- constants ---------------------------------------------------------------- */

static bool fold_binary(const Node *n, int32_t x, int32_t y, int32_t *out)
{
    if ((n->op == OP_DIV || n->op == OP_MOD) && (y == 0 || (!vm_unsigned_rank(n->type) && x == INT32_MIN && y == -1))) {
        return false;
    }
    switch (n->op) {
    case OP_ADD: *out = (int32_t)((uint32_t)x + (uint32_t)y); return true;
    case OP_SUB: *out = (int32_t)((uint32_t)x - (uint32_t)y); return true;
    case OP_MUL: *out = (int32_t)((uint32_t)x * (uint32_t)y); return true;
    case OP_DIV: *out = vm_unsigned_rank(n->type) ? (int32_t)((uint32_t)x / (uint32_t)y) : x / y; return true;
    case OP_MOD: *out = vm_unsigned_rank(n->type) ? (int32_t)((uint32_t)x % (uint32_t)y) : x % y; return true;
    case OP_LT: case OP_GT: case OP_LE: case OP_GE: {
        bool uns = vm_unsigned_op(n->op, vm_node(n->a)->type, vm_node(n->b)->type);
        int64_t a = uns ? (int64_t)(uint32_t)x : x;
        int64_t b = uns ? (int64_t)(uint32_t)y : y;
        *out = n->op == OP_LT ? a < b : n->op == OP_GT ? a > b : n->op == OP_LE ? a <= b : a >= b;
        return true;
    }
    case OP_EQ: *out = x == y; return true;
    case OP_NE: *out = x != y; return true;
    case OP_AND: *out = x && y; return true;
    case OP_OR: *out = x || y; return true;
    case OP_BAND: *out = x & y; return true;
    case OP_BOR: *out = x | y; return true;
    case OP_XOR: *out = x ^ y; return true;
    case OP_SHR:
        if (y < 0 || y >= 32) return false;
        *out = vm_unsigned_rank(n->type) ? (int32_t)((uint32_t)x >> y) : x >> y;
        return true;
    case OP_SHL:
        *out = (int32_t)((uint32_t)x << (y & 31));
        return y >= 0 && y < 32;
    default: return false;
    }
}

bool fold(int node, int32_t *value)
{
    int32_t x;
    int32_t y;
    const Node *n = vm_node(node);
    switch (n->kind) {
    case N_NUM:
        *value = n->value;
        return vm_is_number(n->type);
    case N_CAST:
        if (!vm_is_number(n->type) || !fold(n->a, &x)) return false;
        *value = n->type == T_BOOL ? x != 0 : n->type == T_CHAR ? (int8_t)x : n->type == T_UCHAR ? (uint8_t)x :
                 n->type == T_SHORT ? (int16_t)x : n->type == T_USHORT ? (uint16_t)x : x;
        return true;
    case N_NEG:
        if (!fold(n->a, &x)) {
            return false;
        }
        *value = (int32_t)(0u - (uint32_t)x);
        return true;
    case N_NOT:
        if (!fold(n->a, &x)) return false;
        *value = !x;
        return true;
    case N_COND:
        return fold(n->a, &x) && fold(x ? n->b : n->c, value);
    case N_BIN:
        if (!fold(n->a, &x)) return false;
        if ((n->op == OP_AND && !x) || (n->op == OP_OR && x)) {
            *value = x != 0;
            return true;
        }
        return fold(n->b, &y) && fold_binary(n, x, y, value);
    default: return false;
    }
}

/* A declaration, never an instruction or a step in the player's budget. */
bool parse_static_assert(void)
{
    if (!tok_word("_Static_assert")) return false;
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    tok_expect("(");
    int32_t value;
    if (!fold(parse_expr(), &value)) {
        vm_fail_at(line, col, "_Static_assert precisa de uma expressão inteira constante");
    }
    tok_expect(",");
    if (vm_tok.kind != TK_STR) {
        vm_fail_at(vm_tok.line, vm_tok.col, "_Static_assert espera uma mensagem entre aspas");
    }
    char message[256];
    parse_text(message, sizeof message);
    tok_expect(")");
    tok_expect(";");
    if (!value) vm_fail_at(line, col, "_Static_assert falhou: %s", message);
    return true;
}

int32_t parse_constant(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int32_t value = 0;
    if (!fold(parse_binary_level(0), &value)) {
        vm_fail_at(line, col, "aqui o valor precisa ser uma constante: um número, um #define ou um enum");
    }
    return value;
}
