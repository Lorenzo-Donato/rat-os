#include "vm/expr.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

/* --- types -------------------------------------------------------------------- */

const char *type_name(VmType t)
{
    switch (t) {
    case T_VOID: return "void";
    case T_INT: return "int";
    case T_INT_PTR: return "int *";
    case T_INT_PTR2: return "int **";
    default: return "void *";
    }
}

bool at_type(void)
{
    return tok_word("int") || tok_word("void");
}

VmType parse_type(void)
{
    bool is_void = tok_word("void");
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    int stars = 0;
    while (tok_accept("*")) {
        stars++;
    }
    if (is_void) {
        if (stars > 1) {
            vm_fail_at(line, col, "a RatVM não conhece 'void **'");
        }
        return stars == 0 ? T_VOID : T_VOID_PTR;
    }
    if (stars > 2) {
        vm_fail_at(line, col, "a RatVM conhece até 'int **'");
    }
    return stars == 0 ? T_INT : stars == 1 ? T_INT_PTR : T_INT_PTR2;
}

static VmType pointer_to(VmType t, int line, int col)
{
    if (t == T_INT) {
        return T_INT_PTR;
    }
    if (t == T_INT_PTR) {
        return T_INT_PTR2;
    }
    vm_fail_at(line, col, "a RatVM conhece até 'int **'");
}

static Node *at(int node)
{
    return &vm_prog.nodes[node];
}

static bool is_null(int node)
{
    return at(node)->kind == N_NUM && at(node)->value == 0;
}

static bool assignable(VmType want, int value)
{
    VmType got = at(value)->type;
    if (want == got) {
        return want != T_VOID;
    }
    if (!vm_is_pointer(want)) {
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
}

void check_assignable(VmType want, int value, int line, int col, const char *what)
{
    need_value(value);
    if (!assignable(want, value)) {
        vm_fail_at(line, col, "tipos incompatíveis: %s é '%s' e recebeu '%s'", vm_text(what), type_name(want),
                   type_name(at(value)->type));
    }
}

static void need_int(int node, int line, int col, const char *op)
{
    if (at(node)->type != T_INT) {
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

static int new_load(int address, int line, int col)
{
    VmType t = at(address)->type;
    if (t == T_VOID_PTR) {
        vm_fail_at(line, col, "'void *' não diz o tipo do que guarda: passe para um 'int *' antes de usar");
    }
    if (t != T_INT_PTR && t != T_INT_PTR2) {
        vm_fail_at(line, col, "só um ponteiro pode ser seguido com '*' ou '[]', e isto é '%s'", type_name(t));
    }
    int n = new_typed(N_LOAD, t == T_INT_PTR2 ? T_INT_PTR : T_INT, line, col);
    at(n)->a = address;
    return n;
}

static int new_offset(BinOp op, int pointer, int count, int line, int col)
{
    if (at(pointer)->type == T_VOID_PTR) {
        vm_fail_at(line, col, "aritmética com 'void *': a RatVM não sabe o tamanho do elemento");
    }
    int n = new_typed(N_OFFSET, at(pointer)->type, line, col);
    at(n)->op = op;
    at(n)->a = pointer;
    at(n)->b = count;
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
            int e = parse_expr();
            need_value(e);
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
    check_argc(fn->name, fn->param_count, parse_arguments(n), line, col);
    int arg = at(n)->b;
    for (int i = 0; i < fn->param_count; i++, arg = at(arg)->next) {
        char what[VM_NAME_BYTES + 24];
        snprintf(what, sizeof what, vm_text("o parâmetro '%s'"), fn->params[i].name);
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

int parse_call(const char *name, int line, int col)
{
    if (sym_var(name) != NULL) {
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
    int n = parse_heap_call(name, line, col);
    if (n < 0) {
        vm_fail_at(line, col, "a função '%s' não foi declarada (falta um protótipo ou um #include?)", name);
    }
    return n;
}

/* --- operands ----------------------------------------------------------------- */

static int parse_unary(void);

/* A variable in an expression. An array becomes the address of its
 * first element, as in C. */
static int variable_value(VarEntry *v, int line, int col)
{
    if (tok_is("(")) {
        vm_fail_at(line, col, "'%s' é uma variável, não uma função", v->name);
    }
    bool target = tok_is("="); /* "x = 1" used as a value: x gets one, it is not read */
    if (!v->assigned && !target) {
        parse_warn(line, col, "'%s' pode não ter sido inicializada", v->name);
    }
    v->assigned = true; /* warn once per variable */
    v->read = v->read || !target;
    bool array = v->length > 0;
    int n = new_typed(array ? N_ADDR : N_VAR, array ? pointer_to(v->type, line, col) : v->type, line, col);
    at(n)->slot = v->slot;
    return n;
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
        return variable_value(v, line, col);
    }
    if (tok_is("(")) {
        return parse_call(name, line, col);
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
    if (want == T_VOID || (want != got && !both_pointers)) {
        vm_fail_at(line, col, "conversão de '%s' para '%s' não existe na RatVM", type_name(got), type_name(want));
    }
    at(e)->type = want;
    return e;
}

static int parse_primary(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (vm_tok.kind == TK_NUM) {
        int n = new_number(vm_tok.num, line, col);
        vm_next_token();
        return n;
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

int parse_index(int base)
{
    while (tok_is("[")) {
        int line = vm_tok.line;
        int col = vm_tok.col;
        vm_next_token();
        int index = parse_expr();
        need_int(index, line, col, "[]");
        tok_expect("]");
        if (!vm_is_pointer(at(base)->type)) {
            vm_fail_at(line, col, "só um vetor ou um ponteiro aceita '[]', e isto é '%s'", type_name(at(base)->type));
        }
        base = new_load(new_offset(OP_ADD, base, index, line, col), line, col);
    }
    return base;
}

/* The size in bytes of a name or expression. An array counts whole; a
 * parameter written as int v[] is a pointer, so it counts 4. */
static int32_t sizeof_operand(void)
{
    VarEntry *v = vm_tok.kind == TK_IDENT ? sym_var(vm_tok.text) : NULL;
    if (v == NULL || v->length == 0) {
        need_value(parse_unary());
        return 4;
    }
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    if (tok_is("[")) {
        parse_index(variable_value(v, line, col));
        return 4;
    }
    return v->length * 4;
}

static int parse_sizeof(int line, int col)
{
    int32_t size;
    if (tok_accept("(")) {
        if (at_type()) {
            if (parse_type() == T_VOID) {
                vm_fail_at(line, col, "'void' não tem tamanho");
            }
            size = 4;
        } else {
            size = sizeof_operand();
        }
        tok_expect(")");
    } else {
        size = sizeof_operand();
    }
    return new_number(size, line, col);
}

/* "&x" or "&v[i]". */
static int parse_address_of(int line, int col)
{
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(line, col, "'&' pega o endereço de uma variável: &nome");
    }
    VarEntry *v = sym_var(vm_tok.text);
    if (v == NULL) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não foi declarado neste escopo", vm_tok.text);
    }
    v->read = true;
    v->assigned = true; /* it may receive a value through the address */
    vm_next_token();
    if (tok_is("[")) {
        int element = parse_index(variable_value(v, line, col));
        return at(element)->a;
    }
    if (v->length > 0) {
        vm_fail_at(line, col, "'%s' é um vetor e já vale o endereço do primeiro elemento: tire o '&'", v->name);
    }
    int n = new_typed(N_ADDR, pointer_to(v->type, line, col), line, col);
    at(n)->slot = v->slot;
    return n;
}

/* --- assignments as values ----------------------------------------------------- */

/* "= e", "+= e" or "++". Returns the value node and sets op, or -1 if
 * the current token assigns nothing. */
int parse_new_value(BinOp *op)
{
    static const struct { const char *text; BinOp op; } table[] = {
        {"=", OP_NONE}, {"+=", OP_ADD}, {"-=", OP_SUB}, {"*=", OP_MUL}, {"/=", OP_DIV}, {"%=", OP_MOD},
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
    if (at(value)->type != T_INT) {
        vm_fail_at(line, col, "essa operação precisa de int, e recebeu '%s'", type_name(at(value)->type));
    }
    if (vm_is_pointer(type) && op != OP_ADD && op != OP_SUB) {
        vm_fail_at(line, col, "um ponteiro só anda com += e -=");
    }
}

static bool assigns(void)
{
    static const char *const ops[] = {"=", "+=", "-=", "*=", "/=", "%="};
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
    if (kind != N_VAR && kind != N_LOAD) {
        vm_fail_at(line, col, "só '*p', 'v[i]' ou uma variável podem mudar de valor aqui");
    }
    check_new_value(at(place)->type, op, value, line, col, "o destino");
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

static int parse_unary(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (tok_accept("-")) {
        int e = parse_unary();
        need_int(e, line, col, "-");
        int n = new_typed(N_NEG, T_INT, line, col);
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
    if (tok_is("++") || tok_is("--")) {
        return parse_step(-1, false, line, col);
    }
    if (tok_accept("&")) {
        return parse_address_of(line, col);
    }
    if (tok_accept("*")) {
        return new_load(parse_unary(), line, col);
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
    bool lp = vm_is_pointer(at(left)->type);
    bool rp = vm_is_pointer(at(right)->type);
    if (lp && rp && op == OP_SUB && at(left)->type == at(right)->type) {
        int n = new_typed(N_DISTANCE, T_INT, line, col);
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

static int new_binary(BinOp op, const char *text, int left, int right, int line, int col)
{
    need_value(left);
    need_value(right);
    bool pointers = vm_is_pointer(at(left)->type) || vm_is_pointer(at(right)->type);
    if (pointers && (op == OP_ADD || op == OP_SUB)) {
        return pointer_arithmetic(op, left, right, line, col);
    }
    bool logic = op == OP_AND || op == OP_OR;
    bool compares = op >= OP_LT && op <= OP_NE;
    if (pointers && compares) {
        if (!assignable(at(left)->type, right) && !assignable(at(right)->type, left)) {
            vm_fail_at(line, col, "comparação entre '%s' e '%s'", type_name(at(left)->type), type_name(at(right)->type));
        }
    } else if (!logic) {
        need_int(left, line, col, text);
        need_int(right, line, col, text);
    }
    int n = new_typed(N_BIN, T_INT, line, col);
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
        {{"==", OP_EQ}, {"!=", OP_NE}},
        {{"<", OP_LT}, {">", OP_GT}, {"<=", OP_LE}, {">=", OP_GE}},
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
    int n = new_typed(N_COND, at(is_null(yes) ? no : yes)->type, line, col);
    at(n)->a = condition;
    at(n)->b = yes;
    at(n)->c = no;
    return n;
}

int parse_expr(void)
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
