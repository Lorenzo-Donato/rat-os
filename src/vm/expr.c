#include "vm/expr.h"

#include "vm/expr_parts.h"
#include "vm/messages.h"

static int parse_unary_inner(void);
static int parse_expr_inner(void);

static bool assignable(VmType want, int value)
{
    VmType got = vm_node(value)->type;
    if (vm_is_callback(want)) {
        return want == got || is_null(value);
    }
    if (want == got) {
        return want != T_VOID;
    }
    if (vm_arithmetic(want) && vm_arithmetic(got)) {
        return true; /* int and char convert to each other */
    }
    return vm_is_pointer(want) && (is_null(value) || want == T_VOID_PTR || got == T_VOID_PTR);
}

/* Says what is wrong when a pointer to a whole array meets another type. */
static void check_rows(VmType want, int value, int line, int col, const char *what)
{
    const VmType got = vm_node(value)->type;
    if (vm_points_to_row(want)) {
        vm_fail_at(line, col, "%s aponta para um vetor inteiro de %d elementos: use &v, ou uma matriz com linhas de %d", vm_text(what),
                   vm_row(want - 1)->length, vm_row(want - 1)->length);
    }
    if (vm_points_to_row(got) && vm_node(value)->whole > 0) {
        vm_fail_at(line, col, "uma matriz é feita de linhas: use m[i] para uma linha, ou um parâmetro int m[][%d]", vm_row(got - 1)->length);
    }
    if (vm_points_to_row(got) && want == pointer_to(vm_row(got - 1)->type, line, col)) {
        vm_fail_at(line, col, "este endereço é do vetor inteiro, '%s', e %s é '%s': tire o '&'", type_name(got), vm_text(what), type_name(want));
    }
}

void need_value(int node)
{
    const Node *n = vm_node(node);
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
    if (!vm_is_struct(vm_node(value)->type)) {
        need_value(value);
    }
    if (want == T_BOOL && vm_is_pointer(vm_node(value)->type)) return;
    if (vm_is_callback(want) && vm_is_callback(vm_node(value)->type) && want != vm_node(value)->type) {
        vm_fail_at(line, col, "assinatura de função incompatível: %s é '%s' e recebeu '%s'", vm_text(what), type_name(want),
                   type_name(vm_node(value)->type));
    }
    if (vm_is_callback(want) && !assignable(want, value)) {
        vm_fail_at(line, col, "%s é um ponteiro de função: use o nome de uma função do projeto, e não um '%s'", vm_text(what),
                   type_name(vm_node(value)->type));
    }
    if (!assignable(want, value)) {
        check_rows(want, value, line, col, what);
        vm_fail_at(line, col, "tipos incompatíveis: %s é '%s' e recebeu '%s'", vm_text(what), type_name(want),
                   type_name(vm_node(value)->type));
    }
}

void need_int(int node, int line, int col, const char *op)
{
    if (!vm_is_number(vm_node(node)->type)) {
        vm_fail_at(line, col, "'%s' precisa de int, e recebeu '%s'", op, type_name(vm_node(node)->type));
    }
}

int new_typed(NodeKind kind, VmType type, int line, int col)
{
    int n = node_new(kind, line, col);
    vm_node(n)->type = type;
    return n;
}

int new_number(int32_t value, int line, int col)
{
    int n = new_typed(N_NUM, T_INT, line, col);
    vm_node(n)->value = value;
    return n;
}

int new_size(int32_t bytes, int line, int col)
{
    int n = new_number(bytes, line, col);
    vm_node(n)->type = T_SIZE;
    return n;
}

/* The array an address points to is, as in C, the address of its first
 * element. "*p" of a variable gets a node of its own: nothing can be
 * stored in an array whole. */
static int first_element(int address, int line, int col)
{
    const VmRow row = *vm_row(vm_node(address)->type - 1);
    const NodeKind kind = vm_node(address)->kind;
    int n = address;
    if (kind != N_ADDR && kind != N_STATIC && kind != N_OFFSET && kind != N_FIELD) {
        n = node_new(N_CAST, line, col);
        vm_node(n)->a = address;
    }
    vm_node(n)->type = pointer_to(row.type, line, col);
    vm_node(n)->limit = row.length;
    vm_node(n)->whole = row.length * type_bytes(row.type);
    return n;
}

/* What an address points to. */
int new_load(int address, int line, int col)
{
    VmType t = vm_node(address)->type;
    if (t == T_VOID_PTR) {
        vm_fail_at(line, col, "'void *' não diz o tipo do que guarda: passe para um 'int *' antes de usar");
    }
    if (vm_is_callback(t)) {
        return address; /* (*op)(3) is op(3) */
    }
    if (!vm_is_pointer(t)) {
        vm_fail_at(line, col, "só um ponteiro pode ser seguido com '*' ou '[]', e isto é '%s'", type_name(t));
    }
    if (vm_points_to_row(t)) {
        return first_element(address, line, col);
    }
    int n = new_typed(N_LOAD, t - 1, line, col);
    vm_node(n)->a = address;
    if (vm_node(address)->kind == N_OFFSET) {
        vm_node(address)->strict = true;
    }
    return n;
}

int new_offset(BinOp op, int pointer, int count, int line, int col)
{
    if (vm_node(pointer)->type == T_VOID_PTR) {
        vm_fail_at(line, col, "aritmética com 'void *': a RatVM não sabe o tamanho do elemento");
    }
    int n = new_typed(N_OFFSET, vm_node(pointer)->type, line, col);
    vm_node(n)->op = op;
    vm_node(n)->a = pointer;
    vm_node(n)->b = count;
    vm_node(n)->cells = op == OP_ADD ? vm_node(pointer)->limit : 0;
    vm_node(n)->value = type_bytes(vm_node(pointer)->type - 1);
    return n;
}

/* "s.x" or "p->x": struct_address points to the struct, of type record. */
int new_field(int struct_address, VmType record, const char *name, int line, int col)
{
    const VmField *f = type_field(record, name);
    if (f == NULL) {
        vm_fail_at(line, col, "'%s' não tem um campo '%s'", type_name(record), name);
    }
    int n = new_typed(N_FIELD, pointer_to_first(f->type, f->row, line, col), line, col);
    vm_node(n)->a = struct_address;
    vm_node(n)->value = f->offset;
    vm_node(n)->cells = type_bytes(record);
    vm_node(n)->record = record;
    vm_node(n)->field = (int)(f - vm_prog.structs[record / 4 - BASE_STRUCT].fields);
    if (f->length == 0 && !f->flexible) {
        return new_load(n, line, col);
    }
    vm_node(n)->limit = f->length;
    vm_node(n)->whole = f->length * (f->row > 0 ? f->row : 1) * type_bytes(f->type);
    return n;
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
        vm_node(one)->type = T_INT;
        vm_node(one)->value = 1;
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
    if (vm_is_callback(type)) {
        vm_fail_at(line, col, "um ponteiro de função só recebe outra função, com '='");
    }
    if (vm_is_struct(type)) {
        vm_fail_at(line, col, "uma struct ou union inteira não serve aqui: escolha um campo, com '.' ou '->'");
    }
    if (vm_real(type) && op >= OP_ADD && op <= OP_DIV &&
        vm_arithmetic(vm_node(value)->type)) return;
    if (vm_real(type) || !vm_is_number(vm_node(value)->type)) {
        vm_fail_at(line, col, "essa operação precisa de int, e recebeu '%s'", type_name(vm_node(value)->type));
    }
    if (vm_is_pointer(type) && op != OP_ADD && op != OP_SUB) {
        vm_fail_at(line, col, "um ponteiro só anda com += e -=");
    }
}

bool assigns(void)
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
    NodeKind kind = vm_node(place)->kind;
    if (kind != N_VAR && kind != N_LOAD) {
        vm_fail_at(line, col, "só '*p', 'v[i]' ou uma variável podem mudar de valor aqui");
    }
    check_new_value(vm_node(place)->type, op, value, line, col, "o destino");
    if (vm_is_struct(vm_node(place)->type)) {
        vm_fail_at(line, col, "copiar uma struct é uma instrução sozinha: a = b;");
    }
    int n = new_typed(kind == N_VAR ? N_SET : N_PUT, vm_node(place)->type, line, col);
    vm_node(n)->op = op;
    vm_node(n)->slot = vm_node(place)->slot;
    vm_node(n)->a = kind == N_VAR ? value : vm_node(place)->a;
    vm_node(n)->b = kind == N_VAR ? -1 : value;
    vm_node(n)->value = old;
    return n;
}

static int parse_step(int place, bool old, int line, int col)
{
    BinOp op = OP_NONE;
    int one = parse_new_value(&op);
    return new_set(old ? place : parse_unary(), op, one, old, line, col);
}

int parse_postfix(int e, int line, int col)
{
    e = parse_index(e);
    return tok_is("++") || tok_is("--") ? parse_step(e, true, line, col) : e;
}

int parse_unary(void)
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
        if (!vm_real(vm_node(e)->type)) need_int(e, line, col, "+");
        int n = new_typed(N_CAST, vm_promote(vm_node(e)->type), line, col);
        vm_node(n)->a = e;
        return n;
    }
    if (tok_accept("-")) {
        int e = parse_unary();
        if (!vm_real(vm_node(e)->type)) need_int(e, line, col, "-");
        int n = new_typed(N_NEG, vm_promote(vm_node(e)->type), line, col);
        vm_node(n)->a = e;
        return n;
    }
    if (tok_accept("!")) {
        int e = parse_unary();
        need_value(e);
        int n = new_typed(N_NOT, T_INT, line, col);
        vm_node(n)->a = e;
        return n;
    }
    if (tok_accept("~")) {
        int e = parse_unary();
        need_int(e, line, col, "~");
        int n = new_typed(N_BIN, vm_promote(vm_node(e)->type), line, col);
        vm_node(n)->op = OP_XOR;
        vm_node(n)->a = e;
        vm_node(n)->b = new_number(-1, line, col);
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
        return new_size(alignment, line, col);
    }
    if (tok_word("sizeof")) {
        vm_next_token();
        return parse_sizeof(line, col);
    }
    return parse_postfix(parse_primary(), line, col);
}

/* --- binary operators --------------------------------------------------------- */

/* Pointer + int, int + pointer, pointer - int, pointer - pointer. */
static int pointer_arithmetic(BinOp op, int left, int right, int line, int col)
{
    if (op == OP_SUB && vm_node(left)->type == T_VOID_PTR) {
        vm_fail_at(line, col, "aritmética com 'void *': a RatVM não sabe o tamanho do elemento");
    }
    bool lp = vm_is_pointer(vm_node(left)->type);
    bool rp = vm_is_pointer(vm_node(right)->type);
    if (lp && rp && op == OP_SUB && vm_node(left)->type == vm_node(right)->type) {
        int n = new_typed(N_DISTANCE, T_INT, line, col);
        vm_node(n)->value = type_bytes(vm_node(left)->type - 1);
        vm_node(n)->a = left;
        vm_node(n)->b = right;
        return n;
    }
    if (lp && !rp) {
        return new_offset(op, left, right, line, col);
    }
    if (rp && !lp && op == OP_ADD) {
        return new_offset(op, right, left, line, col);
    }
    vm_fail_at(line, col, "operação inválida entre '%s' e '%s'", type_name(vm_node(left)->type), type_name(vm_node(right)->type));
}

static bool is_quoted(int node)
{
    return vm_node(node)->kind == N_STATIC && vm_node(node)->fmt[0] != 0;
}

static int binary_node(BinOp op, VmType type, int left, int right, int line, int col)
{
    int n = new_typed(N_BIN, type, line, col);
    vm_node(n)->op = op;
    vm_node(n)->a = left;
    vm_node(n)->b = right;
    return n;
}

static int real_arithmetic(BinOp op, int left, int right, int line, int col)
{
    const VmType a = vm_node(left)->type, b = vm_node(right)->type;
    if (!vm_arithmetic(a) || !vm_arithmetic(b) || op == OP_MOD || op >= OP_BAND) {
        vm_fail_at(line, col, "operação inválida entre '%s' e '%s'", type_name(a), type_name(b));
    }
    return binary_node(op, op <= OP_DIV ? vm_common(op, a, b) : T_INT, left, right, line, col);
}

static bool is_logic(BinOp op)
{
    return op == OP_AND || op == OP_OR;
}

static bool is_comparison(BinOp op)
{
    return op >= OP_LT && op <= OP_NE;
}

/* Fails unless these two values can be on the sides of op. */
static void check_operands(BinOp op, const char *text, int left, int right, int line, int col)
{
    const VmType a = vm_node(left)->type, b = vm_node(right)->type;
    const bool pointers = vm_is_pointer(a) || vm_is_pointer(b);
    const bool callbacks = vm_is_callback(a) || vm_is_callback(b);
    if ((pointers && is_comparison(op)) || (callbacks && (op == OP_EQ || op == OP_NE))) {
        if (!assignable(a, right) && !assignable(b, left)) {
            vm_fail_at(line, col, "comparação entre '%s' e '%s'", type_name(a), type_name(b));
        }
    } else if (callbacks && !is_logic(op)) {
        vm_fail_at(line, col, "um ponteiro de função serve para chamar, guardar e comparar, não para contas");
    } else if (!is_logic(op)) {
        need_int(left, line, col, text);
        need_int(right, line, col, text);
    }
}

static int new_binary(BinOp op, const char *text, int left, int right, int line, int col)
{
    need_value(left);
    need_value(right);
    const VmType a = vm_node(left)->type, b = vm_node(right)->type;
    if (vm_real(a) || vm_real(b)) {
        return real_arithmetic(op, left, right, line, col);
    }
    if ((vm_is_pointer(a) || vm_is_pointer(b)) && (op == OP_ADD || op == OP_SUB)) {
        return pointer_arithmetic(op, left, right, line, col);
    }
    if (is_comparison(op) && (is_quoted(left) || is_quoted(right))) {
        parse_warn(line, col, "'%s' compara endereços; para comparar textos, use strcmp", text);
    }
    check_operands(op, text, left, right, line, col);
    const VmType type = is_logic(op) || is_comparison(op) ? T_INT : vm_common(op, a, b);
    return binary_node(op, type, left, right, line, col);
}

int parse_binary_level(int level)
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
    if (!assignable(vm_node(yes)->type, no) && !assignable(vm_node(no)->type, yes)) {
        vm_fail_at(line, col, "os dois lados de '? :' têm tipos diferentes: '%s' e '%s'", type_name(vm_node(yes)->type),
                   type_name(vm_node(no)->type));
    }
    VmType type = vm_node(is_null(yes) ? no : yes)->type;
    if (vm_arithmetic(vm_node(yes)->type) && vm_arithmetic(vm_node(no)->type))
        type = vm_common(OP_ADD, vm_node(yes)->type, vm_node(no)->type);
    int n = new_typed(N_COND, type, line, col);
    vm_node(n)->a = condition;
    vm_node(n)->b = yes;
    vm_node(n)->c = no;
    return n;
}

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
