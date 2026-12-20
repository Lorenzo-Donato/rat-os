#include "vm/expr.h"

#include <stdio.h>
#include <string.h>

#include "vm/decl.h"
#include "vm/lib.h"
#include "vm/messages.h"

static Node *at(int node)
{
    return &vm_prog.nodes[node];
}

static bool is_null(int node)
{
    return at(node)->kind == N_NUM && !vm_real(at(node)->type) && at(node)->value == 0;
}

static bool assignable(VmType want, int value)
{
    VmType got = at(value)->type;
    if (want == got) {
        return want != T_VOID && at(value)->row == 0;
    }
    if (vm_arithmetic(want) && vm_arithmetic(got)) {
        return true; /* int and char convert to each other */
    }
    if (!vm_is_pointer(want) || at(value)->row > 0) {
        return false;
    }
    return is_null(value) || want == T_VOID_PTR || got == T_VOID_PTR;
}

static void need_value(int node)
{
    const Node *n = at(node);
    if (n->type == T_VOID) {
        vm_fail_at(n->line, n->col, "'%s' é void e não devolve valor para usar numa expressão",
                   n->kind == N_CALL ? vm_prog.funcs[n->value].name
                   : n->kind == N_HOST ? vm_prog.host->funcs[n->value].name : "free");
    }
    if (vm_is_struct(n->type)) {
        vm_fail_at(n->line, n->col, "uma struct ou union inteira não serve aqui: escolha um campo, com '.' ou '->'");
    }
}

void check_assignable(VmType want, int value, int line, int col, const char *what)
{
    if (!vm_is_struct(at(value)->type)) {
        need_value(value);
    }
    if (at(value)->row > 0) {
        vm_fail_at(line, col, "uma matriz é feita de linhas: use m[i] para uma linha, ou um parâmetro int m[][%d]", at(value)->row);
    }
    if (want == T_BOOL && vm_is_pointer(at(value)->type)) return;
    if (!assignable(want, value)) {
        vm_fail_at(line, col, "tipos incompatíveis: %s é '%s' e recebeu '%s'", vm_text(what), type_name(want),
                   type_name(at(value)->type));
    }
}

static void need_int(int node, int line, int col, const char *op)
{
    if (!vm_is_number(at(node)->type)) {
        vm_fail_at(line, col, "'%s' precisa de int, e recebeu '%s'", op, type_name(at(node)->type));
    }
}

static int new_typed(NodeKind kind, VmType type, int line, int col)
{
    int n = node_new(kind, line, col);
    at(n)->type = type;
    return n;
}

static int new_number(int32_t value, int line, int col)
{
    int n = new_typed(N_NUM, T_INT, line, col);
    at(n)->value = value;
    return n;
}

/* What an address points to. The whole of an array row is, as in C, the
 * address of its first element. */
int new_load(int address, int line, int col)
{
    VmType t = at(address)->type;
    if (t == T_VOID_PTR) {
        vm_fail_at(line, col, "'void *' não diz o tipo do que guarda: passe para um 'int *' antes de usar");
    }
    if (!vm_is_pointer(t)) {
        vm_fail_at(line, col, "só um ponteiro pode ser seguido com '*' ou '[]', e isto é '%s'", type_name(t));
    }
    if (at(address)->row > 0) {
        Node *n = at(address);
        n->limit = n->row;
        n->whole = n->row * type_bytes(t - 1);
        n->row = 0;
        return address;
    }
    int n = new_typed(N_LOAD, t - 1, line, col);
    at(n)->a = address;
    if (at(address)->kind == N_OFFSET) {
        at(address)->strict = true;
    }
    return n;
}

static int new_offset(BinOp op, int pointer, int count, int line, int col)
{
    if (at(pointer)->type == T_VOID_PTR) {
        vm_fail_at(line, col, "aritmética com 'void *': a RatVM não sabe o tamanho do elemento");
    }
    int n = new_typed(N_OFFSET, at(pointer)->type, line, col);
    int row = at(pointer)->row;
    at(n)->op = op;
    at(n)->a = pointer;
    at(n)->b = count;
    at(n)->row = row;
    at(n)->cells = op == OP_ADD ? at(pointer)->limit : 0;
    at(n)->value = type_bytes(at(pointer)->type - 1) * (row > 0 ? row : 1);
    return n;
}

/* "s.x" or "p->x": struct_address points to the struct, of type record. */
static int new_field(int struct_address, VmType record, const char *name, int line, int col)
{
    const VmField *f = type_field(record, name);
    if (f == NULL) {
        vm_fail_at(line, col, "'%s' não tem um campo '%s'", type_name(record), name);
    }
    int n = new_typed(N_FIELD, pointer_to(f->type, line, col), line, col);
    at(n)->a = struct_address;
    at(n)->value = f->offset;
    at(n)->cells = type_bytes(record);
    if (f->length == 0) {
        return new_load(n, line, col);
    }
    at(n)->row = f->row;
    at(n)->limit = f->length;
    at(n)->whole = f->length * (f->row > 0 ? f->row : 1) * type_bytes(f->type);
    return n;
}

/* --- calls -------------------------------------------------------------------- */

static int parse_arguments(int call)
{
    NodeList args = {-1, -1};
    int argc = 0;
    tok_expect("(");
    if (!tok_is(")")) {
        do {
            const Node *site = at(call);
            const FuncEntry *fn = site->kind == N_CALL ? &vm_prog.funcs[site->value] : NULL;
            const Param *p = fn && argc < fn->param_count ? &fn->params[argc] : NULL;
            int e = p && p->callback ? callback_target(p->callback - 1, vm_tok.line, vm_tok.col) : parse_expr();
            if (!p || !vm_is_struct(p->type)) need_value(e);
            node_append(&args, e);
            argc++;
        } while (tok_accept(","));
    }
    tok_expect(")");
    at(call)->b = args.first;
    at(call)->argc = argc;
    return argc;
}

static void check_argc(const char *name, int expected, int argc, int line, int col)
{
    if (argc != expected) {
        vm_fail_at(line, col, "'%s' espera %d argumento(s) e recebeu %d", name, expected, argc);
    }
}

static int parse_user_call(int f, int line, int col)
{
    FuncEntry *fn = &vm_prog.funcs[f];
    int n = new_typed(N_CALL, fn->returns, line, col);
    at(n)->value = f;
    if (vm_is_struct(fn->returns)) { /* the caller keeps the record returned */
        at(n)->result = sym_reserve_bytes(type_bytes(fn->returns), line, col);
    }
    check_argc(fn->name, fn->param_count, parse_arguments(n), line, col);
    int arg = at(n)->b;
    for (int i = 0; i < fn->param_count; i++, arg = at(arg)->next) {
        char what[VM_NAME_BYTES + 24];
        snprintf(what, sizeof what, vm_text("o parâmetro '%s'"), fn->params[i].name);
        if (fn->params[i].row > 0 && fn->params[i].row == at(arg)->row && fn->params[i].type == at(arg)->type) {
            continue; /* a matrix with the rows the function expects */
        }
        if (fn->params[i].row > 0) {
            vm_fail_at(at(arg)->line, at(arg)->col, "%s recebe uma matriz com linhas de %d elementos", what, fn->params[i].row);
        }
        check_assignable(fn->params[i].type, arg, at(arg)->line, at(arg)->col, what);
    }
    if (!fn->used) {
        fn->used = true;
        fn->use_file = vm_tok.file;
        fn->use_line = line;
        fn->use_col = col;
    }
    return n;
}

static int parse_host_call(int h, int line, int col)
{
    const VmHostFunc *fn = &vm_prog.host->funcs[h];
    int n = new_typed(N_HOST, fn->returns_void ? T_VOID : T_INT, line, col);
    at(n)->value = h;
    check_argc(fn->name, fn->argc, parse_arguments(n), line, col);
    for (int arg = at(n)->b; arg >= 0; arg = at(arg)->next) {
        need_int(arg, at(arg)->line, at(arg)->col, fn->name);
    }
    return n;
}

/* malloc, calloc and free belong to the machine. Returns -1 for others. */
static int parse_heap_call(const char *name, int line, int col)
{
    bool calloc_call = strcmp(name, "calloc") == 0;
    bool free_call = strcmp(name, "free") == 0;
    if (!calloc_call && !free_call && strcmp(name, "malloc") != 0) {
        return -1;
    }
    int n = new_typed(free_call ? N_FREE : N_ALLOC, free_call ? T_VOID : T_VOID_PTR, line, col);
    check_argc(name, calloc_call ? 2 : 1, parse_arguments(n), line, col);
    int first = at(n)->b;
    int second = at(first)->next;
    at(n)->a = first;
    at(n)->b = second;
    if (free_call) {
        check_assignable(T_VOID_PTR, first, line, col, "o argumento de free");
    } else {
        need_int(first, line, col, name);
        if (second >= 0) {
            need_int(second, line, col, name);
        }
    }
    return n;
}

/* strlen, strcmp... A program may define its own instead. */
static int parse_lib_call(int which, int line, int col)
{
    const LibFunc *fn = lib_at(which);
    int n = new_typed(N_LIB, fn->returns, line, col);
    at(n)->value = which;
    check_argc(fn->name, fn->argc, parse_arguments(n), line, col);
    int arg = at(n)->b;
    for (int i = 0; i < fn->argc; i++, arg = at(arg)->next) {
        char what[VM_NAME_BYTES + 24];
        snprintf(what, sizeof what, vm_text("o argumento %d de %s"), i + 1, fn->name);
        check_assignable(fn->params[i], arg, at(arg)->line, at(arg)->col, what);
    }
    return n;
}

int parse_call(const char *name, int line, int col)
{
    VarEntry *v = sym_var(name);
    if (v && v->callback) {
        v->read = true;
        int n = parse_user_call(v->callback - 1, line, col);
        at(n)->indirect = true;
        at(n)->a = variable_node(v, line, col); /* reads a local slot or a global */
        return n;
    }
    if (v != NULL) {
        vm_fail_at(line, col, "'%s' é uma variável, não uma função", name);
    }
    int f = sym_visible_func(name);
    if (f >= 0) {
        return parse_user_call(f, line, col);
    }
    int h = sym_host_func(name);
    if (h >= 0) {
        return parse_host_call(h, line, col);
    }
    int lib = lib_find(name);
    if (lib >= 0) {
        return parse_lib_call(lib, line, col);
    }
    int n = parse_heap_call(name, line, col);
    if (n < 0) {
        vm_fail_at(line, col, "a função '%s' não foi declarada (falta um protótipo ou um #include?)", name);
    }
    return n;
}

/* --- operands ----------------------------------------------------------------- */

static int parse_unary(void);
static int parse_binary_level(int level);
static bool assigns(void);

/* Where a variable is. */
static int variable_address(const VarEntry *v, int line, int col)
{
    int n = new_typed(v->address != 0 ? N_STATIC : N_ADDR, pointer_to(v->type, line, col), line, col);
    at(n)->slot = v->slot;
    at(n)->value = v->address;
    if (v->address != 0 && !vm_prog.globals[v->global].used) {
        VmGlobal *g = &vm_prog.globals[v->global];
        g->used = true;
        g->use_file = vm_tok.file;
        g->use_line = line;
        g->use_col = col;
    }
    return n;
}

/* A variable as it stands. An array becomes the address of its first
 * element, as in C; only a plain one of the function has N_VAR. */
int variable_node(const VarEntry *v, int line, int col)
{
    if (v->length > 0) {
        int n = variable_address(v, line, col);
        at(n)->row = v->row;
        at(n)->whole = v->length * (v->row > 0 ? v->row : 1) * type_bytes(v->type);
        return n;
    }
    if (v->row > 0) { /* a parameter int m[][row] */
        int n = new_typed(N_VAR, v->type, line, col);
        at(n)->slot = v->slot;
        at(n)->row = v->row;
        return n;
    }
    if (v->address != 0 || vm_is_struct(v->type)) {
        return new_load(variable_address(v, line, col), line, col);
    }
    int n = new_typed(N_VAR, v->type, line, col);
    at(n)->slot = v->slot;
    return n;
}

/* A variable in an expression. */
static int variable_value(VarEntry *v, int line, int col)
{
    if (tok_is("(")) {
        vm_fail_at(line, col, "'%s' é uma variável, não uma função", v->name);
    }
    bool target = tok_is("="); /* "x = 1" used as a value: x gets one, it is not read */
    if (!v->assigned && !target) {
        parse_warn(line, col, "'%s' pode não ter sido inicializada", v->name);
    }
    if (v->constant && assigns()) {
        vm_fail_at(line, col, "'%s' é const: só recebe valor na declaração", v->name);
    }
    v->assigned = true; /* warn once per variable */
    v->read = v->read || !target;
    return variable_node(v, line, col);
}

static int parse_name(void)
{
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    VarEntry *v = sym_var(name);
    if (v != NULL) {
        if (v->callback) {
            if (!tok_is("(")) vm_fail_at(line, col, "use o ponteiro para chamar a função");
            return parse_call(name, line, col);
        }
        return variable_value(v, line, col);
    }
    if (tok_is("(")) {
        return parse_call(name, line, col);
    }
    int32_t constant;
    if (type_constant(name, &constant)) {
        return new_number(constant, line, col);
    }
    int k = sym_host_const(name);
    if (k >= 0) {
        return new_number(vm_prog.host->consts[k].value, line, col);
    }
    if (strcmp(name, "NULL") == 0) {
        int n = new_number(0, line, col);
        at(n)->type = T_VOID_PTR;
        return n;
    }
    vm_fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
}

/* "(int *)" already opened. */
static int parse_cast(int line, int col)
{
    VmType want = parse_type();
    tok_expect(")");
    int e = parse_unary();
    need_value(e);
    VmType got = at(e)->type;
    bool both_pointers = vm_is_pointer(want) && (vm_is_pointer(got) || is_null(e));
    bool both_numbers = vm_arithmetic(want) && (vm_arithmetic(got) || (want == T_BOOL && vm_is_pointer(got)));
    if (want == T_VOID || (want != got && !both_pointers && !both_numbers)) {
        vm_fail_at(line, col, "conversão de '%s' para '%s' não existe na RatVM", type_name(got), type_name(want));
    }
    int n = new_typed(N_CAST, want, line, col);
    at(n)->a = e;
    return n;
}

/* One or more "texts" side by side, joined. Returns their length. */
int parse_text(char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    while (vm_tok.kind == TK_STR) {
        size_t n = strlen(vm_tok.str);
        if (used + n >= size) {
            vm_fail_at(vm_tok.line, vm_tok.col, "string longa demais (limite de %d bytes)", (int)size - 1);
        }
        memcpy(out + used, vm_tok.str, n + 1);
        used += n;
        vm_next_token();
    }
    return (int)used;
}

/* The same text written twice is kept once. */
static int keep_text(const char *text, int bytes, int line, int col)
{
    for (int i = 0; i < vm_prog.text_count; i++) {
        const VmText *t = &vm_prog.text_at[i];
        if (t->bytes == bytes && memcmp(vm_prog.texts + t->first, text, (size_t)bytes) == 0) {
            return i;
        }
    }
    int cells = (bytes + 3) / 4 + 1;
    if (vm_prog.text_count == VM_MAX_TEXTS || vm_prog.text_bytes + bytes > VM_TEXT_BYTES ||
        vm_prog.text_cells + cells > VM_TEXT_CELLS) {
        vm_fail_at(line, col, "textos demais no programa");
    }
    VmText *t = &vm_prog.text_at[vm_prog.text_count];
    t->address = VM_TEXT_BASE + vm_prog.text_cells * 4;
    t->first = vm_prog.text_bytes;
    t->bytes = bytes;
    memcpy(vm_prog.texts + t->first, text, (size_t)bytes);
    vm_prog.text_bytes += bytes;
    vm_prog.text_cells += cells;
    return vm_prog.text_count++;
}

static int parse_quoted(int line, int col)
{
    char text[256];
    int bytes = parse_text(text, sizeof text) + 1;
    int n = new_typed(N_STATIC, T_CHAR_PTR, line, col);
    memcpy(at(n)->fmt, text, (size_t)bytes);
    at(n)->value = vm_prog.text_at[keep_text(text, bytes, line, col)].address;
    at(n)->whole = bytes;
    return n;
}

static int parse_primary(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (vm_tok.kind == TK_NUM) {
        int n = new_number(vm_tok.num, line, col);
        if (vm_tok.decimal) {
            at(n)->type = vm_tok.single ? T_FLOAT : T_DOUBLE;
            at(n)->real = vm_tok.real;
        } else if (vm_tok.long_num) at(n)->type = vm_tok.unsigned_num ? T_ULONG : T_LONG;
        else if (vm_tok.unsigned_num) at(n)->type = T_UINT;
        vm_next_token();
        return n;
    }
    if (vm_tok.kind == TK_STR) {
        return parse_quoted(line, col);
    }
    if (vm_tok.kind == TK_IDENT) {
        return parse_name();
    }
    if (tok_accept("(")) {
        if (at_type()) {
            return parse_cast(line, col);
        }
        int e = parse_expr();
        tok_expect(")");
        at(e)->listed = true;
        return e;
    }
    vm_fail_at(line, col, "esperava uma expressão antes de '%s'", tok_desc());
}

static int parse_element(int base, int line, int col)
{
    vm_next_token();
    int index = parse_expr();
    need_int(index, line, col, "[]");
    tok_expect("]");
    if (!vm_is_pointer(at(base)->type)) {
        vm_fail_at(line, col, "só um vetor ou um ponteiro aceita '[]', e isto é '%s'", type_name(at(base)->type));
    }
    int element = new_offset(OP_ADD, base, index, line, col);
    at(element)->strict = true;
    return new_load(element, line, col);
}

/* ".x" of a struct, "->x" of a pointer to one. */
static int parse_member(int base, int line, int col)
{
    bool arrow = tok_is("->");
    VmType t = at(base)->type;
    vm_next_token();
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome do campo antes de '%s'", tok_desc());
    }
    bool pointer = vm_is_pointer(t) && vm_is_struct(t - 1);
    if (arrow ? vm_is_struct(t) : pointer) {
        vm_fail_at(line, col, arrow ? "isto é um valor de struct ou union: use '.' em vez de '->'"
                                    : "isto é um ponteiro para struct ou union: use '->' em vez de '.'");
    }
    if (arrow ? !pointer : !vm_is_struct(t)) {
        vm_fail_at(line, col, "'%s' não tem campos: use uma struct ou union", type_name(t));
    }
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    vm_next_token();
    /* A call or a choice that returns a record is already its address;
     * anything else keeps the record in the place its value came from. */
    const int address = arrow || at(base)->kind == N_CALL || at(base)->kind == N_COND ? base : at(base)->a;
    return new_field(address, arrow ? t - 1 : t, name, line, col);
}

int parse_index(int base)
{
    for (;;) {
        int line = vm_tok.line;
        int col = vm_tok.col;
        if (tok_is("[")) {
            base = parse_element(base, line, col);
        } else if (tok_is(".") || tok_is("->")) {
            base = parse_member(base, line, col);
        } else {
            return base;
        }
    }
}

/* The size in bytes of an expression. An array counts whole; a parameter
 * written as int v[] is a pointer, so it counts 4. */
static int32_t sizeof_operand(void)
{
    VarEntry *v = vm_tok.kind == TK_IDENT ? sym_var(vm_tok.text) : NULL;
    if (v != NULL) {
        v->assigned = true; /* only its type matters */
    }
    int e = parse_unary();
    if (at(e)->whole > 0) {
        return at(e)->whole;
    }
    return type_bytes(at(e)->type);
}

static int parse_sizeof(int line, int col)
{
    int32_t size;
    bool opened = tok_accept("(");
    if (opened && at_type()) {
        VmType t = parse_type();
        if (t == T_VOID) {
            vm_fail_at(line, col, "'void' não tem tamanho");
        }
        size = type_bytes(t);
    } else {
        size = sizeof_operand();
    }
    if (opened) {
        tok_expect(")");
    }
    return new_number(size, line, col);
}

/* "&x", "&v[i]", "&p->x". */
static int parse_address_of(int line, int col)
{
    VarEntry *v = vm_tok.kind == TK_IDENT ? sym_var(vm_tok.text) : NULL;
    if (vm_tok.kind == TK_IDENT && v == NULL) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não foi declarado neste escopo", vm_tok.text);
    }
    if (v == NULL && !tok_is("(") && !tok_is("*")) {
        vm_fail_at(line, col, "'&' pega o endereço de uma variável: &nome");
    }
    if (v != NULL) {
        v->read = true;
        v->assigned = true; /* it may receive a value through the address */
    }
    int e = parse_unary();
    if (at(e)->whole > 0) {
        vm_fail_at(line, col, "'%s' é um vetor e já vale o endereço do primeiro elemento: tire o '&'", v != NULL ? v->name : "isto");
    }
    if (at(e)->kind == N_LOAD) {
        int address = at(e)->a;
        at(address)->strict = false; /* &v[n], one past the end, may be held */
        return address;
    }
    if (at(e)->kind != N_VAR || at(e)->row > 0) {
        vm_fail_at(line, col, "'&' pega o endereço de uma variável: &nome");
    }
    int n = new_typed(N_ADDR, pointer_to(at(e)->type, line, col), line, col);
    at(n)->slot = at(e)->slot;
    return n;
}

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
        bool uns = vm_unsigned_op(n->op, at(n->a)->type, at(n->b)->type);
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
    const Node *n = at(node);
    switch (n->kind) {
    case N_NUM:
        *value = n->value;
        return vm_is_number(n->type);
    case N_CAST:
        if (!vm_is_number(n->type) || !fold(n->a, &x)) return false;
        *value = n->type == T_BOOL ? x != 0 : n->type == T_CHAR ? (int8_t)x :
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

/* --- assignments as values ----------------------------------------------------- */

/* "= e", "+= e" or "++". Returns the value node and sets op, or -1 if
 * the current token assigns nothing. */
int parse_new_value(BinOp *op)
{
    static const struct { const char *text; BinOp op; } table[] = {
        {"=", OP_NONE}, {"+=", OP_ADD}, {"-=", OP_SUB}, {"*=", OP_MUL}, {"/=", OP_DIV}, {"%=", OP_MOD},
        {"&=", OP_BAND}, {"|=", OP_BOR}, {"^=", OP_XOR}, {"<<=", OP_SHL}, {">>=", OP_SHR},
    };
    int line = vm_tok.line;
    int col = vm_tok.col;
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
        if (tok_accept(table[i].text)) {
            *op = table[i].op;
            return parse_expr();
        }
    }
    if (tok_is("++") || tok_is("--")) {
        *op = tok_is("++") ? OP_ADD : OP_SUB;
        vm_next_token();
        int one = node_new(N_NUM, line, col);
        at(one)->type = T_INT;
        at(one)->value = 1;
        return one;
    }
    return -1;
}

/* The place's type against the new value's. */
void check_new_value(VmType type, BinOp op, int value, int line, int col, const char *what)
{
    if (op == OP_NONE) {
        check_assignable(type, value, line, col, what);
        return;
    }
    if (vm_is_struct(type)) {
        vm_fail_at(line, col, "uma struct ou union inteira não serve aqui: escolha um campo, com '.' ou '->'");
    }
    if (vm_real(type) && op >= OP_ADD && op <= OP_DIV &&
        vm_arithmetic(at(value)->type)) return;
    if (vm_real(type) || !vm_is_number(at(value)->type)) {
        vm_fail_at(line, col, "essa operação precisa de int, e recebeu '%s'", type_name(at(value)->type));
    }
    if (vm_is_pointer(type) && op != OP_ADD && op != OP_SUB) {
        vm_fail_at(line, col, "um ponteiro só anda com += e -=");
    }
}

static bool assigns(void)
{
    static const char *const ops[] = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="};
    for (size_t i = 0; i < sizeof ops / sizeof ops[0]; i++) {
        if (tok_is(ops[i])) {
            return true;
        }
    }
    return false;
}

/* The node that stores value in place and is worth the new value, or the
 * old one for "x++". */
static int new_set(int place, BinOp op, int value, bool old, int line, int col)
{
    NodeKind kind = at(place)->kind;
    if ((kind != N_VAR && kind != N_LOAD) || at(place)->row > 0) {
        vm_fail_at(line, col, "só '*p', 'v[i]' ou uma variável podem mudar de valor aqui");
    }
    check_new_value(at(place)->type, op, value, line, col, "o destino");
    if (vm_is_struct(at(place)->type)) {
        vm_fail_at(line, col, "copiar uma struct é uma instrução sozinha: a = b;");
    }
    int n = new_typed(kind == N_VAR ? N_SET : N_PUT, at(place)->type, line, col);
    at(n)->op = op;
    at(n)->slot = at(place)->slot;
    at(n)->a = kind == N_VAR ? value : at(place)->a;
    at(n)->b = kind == N_VAR ? -1 : value;
    at(n)->value = old;
    return n;
}

static int parse_step(int place, bool old, int line, int col)
{
    BinOp op = OP_NONE;
    int one = parse_new_value(&op);
    return new_set(old ? place : parse_unary(), op, one, old, line, col);
}

static int parse_unary_inner(void);

static int parse_unary(void)
{
    if (++vm_src.depth.unary > 96)
        vm_fail_at(vm_tok.line, vm_tok.col, "aninhamento excessivo (limite de %d níveis)", 96);
    int result = parse_unary_inner();
    --vm_src.depth.unary;
    return result;
}

static int parse_unary_inner(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (tok_accept("+")) {
        int e = parse_unary();
        if (!vm_real(at(e)->type)) need_int(e, line, col, "+");
        int n = new_typed(N_CAST, vm_promote(at(e)->type), line, col);
        at(n)->a = e;
        return n;
    }
    if (tok_accept("-")) {
        int e = parse_unary();
        if (!vm_real(at(e)->type)) need_int(e, line, col, "-");
        int n = new_typed(N_NEG, vm_promote(at(e)->type), line, col);
        at(n)->a = e;
        return n;
    }
    if (tok_accept("!")) {
        int e = parse_unary();
        need_value(e);
        int n = new_typed(N_NOT, T_INT, line, col);
        at(n)->a = e;
        return n;
    }
    if (tok_accept("~")) {
        int e = parse_unary();
        need_int(e, line, col, "~");
        int n = new_typed(N_BIN, vm_promote(at(e)->type), line, col);
        at(n)->op = OP_XOR;
        at(n)->a = e;
        at(n)->b = new_number(-1, line, col);
        return n;
    }
    if (tok_is("++") || tok_is("--")) {
        return parse_step(-1, false, line, col);
    }
    if (tok_accept("&")) {
        return parse_address_of(line, col);
    }
    if (tok_accept("*")) {
        return new_load(parse_unary(), line, col);
    }
    if (tok_word("_Alignof")) {
        vm_next_token();
        tok_expect("(");
        int alignment = type_alignment(parse_type());
        tok_expect(")");
        int n = new_number(alignment, line, col);
        at(n)->type = T_UINT;
        return n;
    }
    if (tok_word("sizeof")) {
        vm_next_token();
        return parse_sizeof(line, col);
    }
    int e = parse_index(parse_primary());
    return tok_is("++") || tok_is("--") ? parse_step(e, true, line, col) : e;
}

int parse_place(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_unary();
    if (at(e)->kind != N_LOAD) {
        vm_fail_at(line, col, "expressão sem efeito: só '*p', 'v[i]' ou uma variável recebem valor");
    }
    return e;
}

/* --- binary operators --------------------------------------------------------- */

/* Pointer + int, int + pointer, pointer - int, pointer - pointer. */
static int pointer_arithmetic(BinOp op, int left, int right, int line, int col)
{
    if (op == OP_SUB && (at(left)->type == T_VOID_PTR || at(left)->row != at(right)->row)) {
        vm_fail_at(line, col, "aritmética com 'void *': a RatVM não sabe o tamanho do elemento");
    }
    bool lp = vm_is_pointer(at(left)->type);
    bool rp = vm_is_pointer(at(right)->type);
    if (lp && rp && op == OP_SUB && at(left)->type == at(right)->type) {
        int n = new_typed(N_DISTANCE, T_INT, line, col);
        at(n)->value = type_bytes(at(left)->type - 1);
        at(n)->a = left;
        at(n)->b = right;
        return n;
    }
    if (lp && !rp) {
        return new_offset(op, left, right, line, col);
    }
    if (rp && !lp && op == OP_ADD) {
        return new_offset(op, right, left, line, col);
    }
    vm_fail_at(line, col, "operação inválida entre '%s' e '%s'", type_name(at(left)->type), type_name(at(right)->type));
}

static bool is_quoted(int node)
{
    return at(node)->kind == N_STATIC && at(node)->fmt[0] != 0;
}

static int new_binary(BinOp op, const char *text, int left, int right, int line, int col)
{
    need_value(left);
    need_value(right);
    bool pointers = vm_is_pointer(at(left)->type) || vm_is_pointer(at(right)->type);
    if (vm_real(at(left)->type) || vm_real(at(right)->type)) {
        if (!vm_arithmetic(at(left)->type) || !vm_arithmetic(at(right)->type) || op == OP_MOD || op >= OP_BAND)
            vm_fail_at(line, col, "operação inválida entre '%s' e '%s'", type_name(at(left)->type), type_name(at(right)->type));
        VmType type = op <= OP_DIV ? vm_common(op, at(left)->type, at(right)->type) : T_INT;
        int n = new_typed(N_BIN, type, line, col);
        at(n)->op = op;
        at(n)->a = left;
        at(n)->b = right;
        return n;
    }
    if (pointers && (op == OP_ADD || op == OP_SUB)) {
        return pointer_arithmetic(op, left, right, line, col);
    }
    bool logic = op == OP_AND || op == OP_OR;
    bool compares = op >= OP_LT && op <= OP_NE;
    if (compares && (is_quoted(left) || is_quoted(right))) {
        parse_warn(line, col, "'%s' compara endereços; para comparar textos, use strcmp", text);
    }
    if (pointers && compares) {
        if (!assignable(at(left)->type, right) && !assignable(at(right)->type, left)) {
            vm_fail_at(line, col, "comparação entre '%s' e '%s'", type_name(at(left)->type), type_name(at(right)->type));
        }
    } else if (!logic) {
        need_int(left, line, col, text);
        need_int(right, line, col, text);
    }
    VmType type = logic || compares ? T_INT : vm_common(op, at(left)->type, at(right)->type);
    int n = new_typed(N_BIN, type, line, col);
    at(n)->op = op;
    at(n)->a = left;
    at(n)->b = right;
    return n;
}

static int parse_binary_level(int level)
{
    /* levels, from loosest to tightest */
    static const struct { const char *text; BinOp op; } table[][4] = {
        {{"||", OP_OR}},
        {{"&&", OP_AND}},
        {{"|", OP_BOR}},
        {{"^", OP_XOR}},
        {{"&", OP_BAND}},
        {{"==", OP_EQ}, {"!=", OP_NE}},
        {{"<", OP_LT}, {">", OP_GT}, {"<=", OP_LE}, {">=", OP_GE}},
        {{"<<", OP_SHL}, {">>", OP_SHR}},
        {{"+", OP_ADD}, {"-", OP_SUB}},
        {{"*", OP_MUL}, {"/", OP_DIV}, {"%", OP_MOD}},
    };
    if (level == (int)(sizeof table / sizeof table[0])) {
        return parse_unary();
    }
    int left = parse_binary_level(level + 1);
    for (;;) {
        int found = -1;
        for (int i = 0; i < 4 && table[level][i].text != NULL; i++) {
            if (tok_is(table[level][i].text)) {
                found = i;
            }
        }
        if (found < 0) {
            return left;
        }
        int line = vm_tok.line;
        int col = vm_tok.col;
        vm_next_token();
        int right = parse_binary_level(level + 1);
        left = new_binary(table[level][found].op, table[level][found].text, left, right, line, col);
    }
}

/* "c ? a : b": both sides must be the same kind of thing. */
static int parse_choice(int condition, int line, int col)
{
    need_value(condition);
    int yes = parse_expr();
    need_value(yes);
    tok_expect(":");
    int no = parse_expr();
    need_value(no);
    if (!assignable(at(yes)->type, no) && !assignable(at(no)->type, yes)) {
        vm_fail_at(line, col, "os dois lados de '? :' têm tipos diferentes: '%s' e '%s'", type_name(at(yes)->type),
                   type_name(at(no)->type));
    }
    VmType type = at(is_null(yes) ? no : yes)->type;
    if (vm_arithmetic(at(yes)->type) && vm_arithmetic(at(no)->type))
        type = vm_common(OP_ADD, at(yes)->type, at(no)->type);
    int n = new_typed(N_COND, type, line, col);
    at(n)->a = condition;
    at(n)->b = yes;
    at(n)->c = no;
    return n;
}

static int parse_expr_inner(void);

int parse_expr(void)
{
    if (++vm_src.depth.expr > 48)
        vm_fail_at(vm_tok.line, vm_tok.col, "aninhamento excessivo (limite de %d níveis)", 48);
    int result = parse_expr_inner();
    --vm_src.depth.expr;
    return result;
}

static int parse_expr_inner(void)
{
    int e = parse_binary_level(0);
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (assigns()) {
        BinOp op = OP_NONE;
        int value = parse_new_value(&op);
        return new_set(e, op, value, false, line, col);
    }
    return tok_accept("?") ? parse_choice(e, line, col) : e;
}
