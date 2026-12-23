/* The parser: assignments and the other statements. */
#include <stdio.h>

#include "vm/decl.h"
#include "vm/parser_parts.h"
#include "vm/print.h"

static int parse_statement(void);
static int parse_statement_inner(void);

/* An expression whose value is needed: a condition, for instance. */
static int parse_condition(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_expr();
    if (vm_node(e)->type == T_VOID || vm_is_struct(vm_node(e)->type)) {
        vm_fail_at(line, col, "a condição precisa de um valor, e isto é %s", type_name(vm_node(e)->type));
    }
    if ((vm_node(e)->kind == N_SET || vm_node(e)->kind == N_PUT) && vm_node(e)->op == OP_NONE && !vm_node(e)->listed) {
        parse_warn(line, col, "'=' guarda um valor; para comparar, use '=='");
    }
    return e;
}

/* --- assignments -------------------------------------------------------------- */

static int assign_variable(VarEntry *v, int line, int col)
{
    char what[VM_NAME_BYTES + 4];
    snprintf(what, sizeof what, "'%s'", v->name);
    if (v->constant) {
        vm_fail_at(line, col, "%s é const: só recebe valor na declaração", what);
    }
    if (v->length > 0) {
        vm_fail_at(line, col, "%s é um vetor: mude um elemento de cada vez, como em %s[0] = ...", what, v->name);
    }
    BinOp op = OP_NONE;
    int value = parse_new_value(&op);
    if (value < 0) {
        vm_fail_at(line, col, "expressão sem efeito: o resultado de '%s' nunca é usado", v->name);
    }
    check_new_value(v->type, op, value, line, col, what);
    if (op != OP_NONE && !v->assigned) {
        parse_warn(line, col, "'%s' pode não ter sido inicializada", v->name);
    }
    v->assigned = true;
    int n = node_new(S_ASSIGN, line, col);
    vm_node(n)->type = v->type;
    vm_node(n)->slot = v->slot;
    vm_node(n)->op = op;
    vm_node(n)->a = value;
    return n;
}

/* "a = b" between structs: every byte. */
static int copy_struct(int place, int value, int line, int col)
{
    int n = node_new(S_COPY, line, col);
    vm_node(n)->type = vm_node(place)->type;
    vm_node(n)->value = type_bytes(vm_node(place)->type);
    vm_node(n)->a = vm_node(place)->a;
    vm_node(n)->b = value;
    return n;
}

/* *p = e, v[i] = e, s.x = e */
static int assign_place(int place, int line, int col)
{
    if (vm_node(place)->kind != N_LOAD) {
        vm_fail_at(line, col, "expressão sem efeito: só '*p', 'v[i]' ou uma variável recebem valor");
    }
    BinOp op = OP_NONE;
    int value = parse_new_value(&op);
    if (value < 0) {
        vm_fail_at(line, col, "expressão sem efeito: o valor lido nunca é usado");
    }
    check_new_value(vm_node(place)->type, op, value, line, col, "o destino");
    if (vm_is_struct(vm_node(place)->type)) {
        return copy_struct(place, value, line, col);
    }
    int n = node_new(S_STORE, line, col);
    vm_node(n)->type = vm_node(place)->type;
    vm_node(n)->op = op;
    vm_node(n)->a = vm_node(place)->a;
    vm_node(n)->b = value;
    return n;
}

/* "++i" reads like "i++" when nobody uses the value. */
static int parse_prefix_step(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_expr();
    if (vm_node(e)->kind != N_SET && vm_node(e)->kind != N_PUT) {
        vm_fail_at(line, col, "expressão sem efeito: o valor lido nunca é usado");
    }
    int n = node_new(S_CALL, line, col);
    vm_node(n)->a = e;
    return n;
}

/* An assignment, without its ';'. */
static int parse_assign(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (tok_is("++") || tok_is("--")) {
        return parse_prefix_step();
    }
    if (tok_is("*") || tok_is("(")) {
        return assign_place(parse_place(), line, col);
    }
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(line, col, "esperava uma atribuição antes de '%s'", tok_desc());
    }
    VarEntry *v = sym_var(vm_tok.text);
    if (v == NULL) {
        vm_fail_at(line, col, "'%s' não foi declarado neste escopo", vm_tok.text);
    }
    vm_next_token();
    if (v->callback) {
        if (tok_is("(")) {
            int call = parse_call(v->name, line, col);
            int s = node_new(S_CALL, line, col);
            vm_node(s)->a = call;
            return s;
        }
        if (v->constant) vm_fail_at(line, col, "'%s' é const: só recebe valor na declaração", v->name);
        tok_expect("=");
        int value = callback_target(v->callback - 1, line, col);
        int s = node_new(v->address != 0 ? S_STORE : S_ASSIGN, line, col);
        vm_node(s)->type = T_INT;
        vm_node(s)->op = OP_NONE;
        if (v->address != 0) { /* a global lives at an address, not in a slot */
            int place = variable_node(v, line, col);
            vm_node(s)->a = vm_node(place)->a;
            vm_node(s)->b = value;
        } else {
            vm_node(s)->slot = v->slot;
            vm_node(s)->a = value;
        }
        return s;
    }
    bool postfix = tok_is("[") || tok_is(".") || tok_is("->");
    if (!postfix && v->address == 0 && !vm_is_struct(v->type)) {
        return assign_variable(v, line, col);
    }
    if (v->length > 0 && !postfix) {
        return assign_variable(v, line, col); /* says why not */
    }
    if (v->constant) {
        vm_fail_at(line, col, "'%s' é const: só recebe valor na declaração", v->name);
    }
    if (!v->assigned) {
        parse_warn(line, col, "'%s' pode não ter sido inicializada", v->name);
    }
    v->assigned = true;
    v->read = true;
    return assign_place(parse_index(variable_node(v, line, col)), line, col);
}

int parse_loops_open;   /* around the statement being parsed */
int parse_switches_open;

static int parse_loop_body(void)
{
    parse_loops_open++;
    int body = parse_statement();
    parse_loops_open--;
    return body;
}

int parse_block(void)
{
    int block = node_new(S_BLOCK, vm_tok.line, vm_tok.col);
    NodeList body = {-1, -1};
    tok_expect("{");
    sym_scope_enter();
    while (!tok_is("}")) {
        if (vm_tok.kind == TK_EOF) {
            vm_fail_at(vm_tok.line, vm_tok.col, "bloco sem fechamento: falta '}'");
        }
        if (parse_static_assert()) continue;
        node_append(&body, parse_statement());
    }
    sym_scope_exit();
    vm_next_token();
    vm_node(block)->b = body.first;
    return block;
}

static int parse_if(void)
{
    int n = node_new(S_IF, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    vm_node(n)->a = parse_condition();
    tok_expect(")");
    vm_node(n)->b = parse_statement();
    if (tok_word("else")) {
        vm_next_token();
        vm_node(n)->c = parse_statement();
    }
    return n;
}

static int parse_while(void)
{
    int n = node_new(S_WHILE, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    vm_node(n)->a = parse_condition();
    tok_expect(")");
    vm_node(n)->b = parse_loop_body();
    return n;
}

static int parse_do(void)
{
    int n = node_new(S_DO, vm_tok.line, vm_tok.col);
    vm_next_token();
    vm_node(n)->b = parse_loop_body();
    if (!tok_word("while")) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado '%s' antes de '%s'", "while", tok_desc());
    }
    vm_next_token();
    tok_expect("(");
    vm_node(n)->a = parse_condition();
    tok_expect(")");
    tok_expect(";");
    return n;
}

/* 'break;' and 'continue;' */
static int parse_jump(void)
{
    int n = node_new(tok_word("break") ? S_BREAK : S_CONTINUE, vm_tok.line, vm_tok.col);
    if (parse_loops_open == 0 && (parse_switches_open == 0 || tok_word("continue"))) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' só existe dentro de um laço", vm_tok.text);
    }
    vm_next_token();
    tok_expect(";");
    return n;
}

/* "case 3:" or "default:". Two with the same value are an error. */
static int parse_case(int first)
{
    int n = node_new(S_CASE, vm_tok.line, vm_tok.col);
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_node(n)->listed = tok_word("default");
    vm_next_token();
    if (!vm_node(n)->listed) {
        vm_node(n)->value = parse_constant();
    }
    for (int s = first; s >= 0; s = vm_node(s)->next) {
        if (vm_node(s)->kind == S_CASE && vm_node(s)->listed == vm_node(n)->listed && vm_node(s)->value == vm_node(n)->value) {
            vm_fail_at(line, col, "este caso já existe na linha %d", vm_node(s)->line);
        }
    }
    tok_expect(":");
    return n;
}

static int parse_switch(void)
{
    int n = node_new(S_SWITCH, vm_tok.line, vm_tok.col);
    NodeList body = {-1, -1};
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    tok_expect("(");
    vm_node(n)->a = parse_condition();
    if (!vm_is_number(vm_node(vm_node(n)->a)->type)) {
        vm_fail_at(line, col, "switch escolhe por um int, e recebeu '%s'", type_name(vm_node(vm_node(n)->a)->type));
    }
    tok_expect(")");
    tok_expect("{");
    sym_scope_enter();
    parse_switches_open++;
    while (!tok_is("}")) {
        if (vm_tok.kind == TK_EOF) {
            vm_fail_at(vm_tok.line, vm_tok.col, "bloco sem fechamento: falta '}'");
        }
        if (parse_static_assert()) continue;
        bool label = tok_word("case") || tok_word("default");
        if (!label && body.first < 0) {
            vm_fail_at(vm_tok.line, vm_tok.col, "um switch começa com case ou default");
        }
        node_append(&body, label ? parse_case(body.first) : parse_statement());
    }
    parse_switches_open--;
    sym_scope_exit();
    vm_next_token();
    vm_node(n)->b = body.first;
    return n;
}

static int parse_stray_case(void)
{
    vm_fail_at(vm_tok.line, vm_tok.col, "'%s' só existe direto dentro de um switch", vm_tok.text);
}

static int parse_local_typedef(void)
{
    int n = node_new(S_BLOCK, vm_tok.line, vm_tok.col);
    vm_next_token();
    parse_typedef();
    return n;
}

/* Words of C that the RatVM has no meaning for, with a way around them. */
static int parse_missing_word(void)
{
    vm_fail_at(vm_tok.line, vm_tok.col, "a RatVM ainda não conhece '%s': use if/else ou um laço", vm_tok.text);
}

/* "i++, j--": a block without braces. */
static int parse_assign_list(void)
{
    int first = parse_assign();
    if (!tok_is(",")) {
        return first;
    }
    int block = node_new(S_BLOCK, vm_tok.line, vm_tok.col);
    NodeList list = {-1, -1};
    node_append(&list, first);
    while (tok_accept(",")) {
        node_append(&list, parse_assign());
    }
    vm_node(block)->b = list.first;
    return block;
}

static int parse_for(void)
{
    int n = node_new(S_FOR, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    sym_scope_enter();
    if (at_type()) {
        vm_node(n)->a = parse_decl();
    } else if (!tok_is(";")) {
        vm_node(n)->a = parse_assign_list();
    }
    tok_expect(";");
    if (!tok_is(";")) {
        vm_node(n)->b = parse_condition();
    }
    tok_expect(";");
    if (!tok_is(")")) {
        vm_node(n)->c = parse_assign_list();
    }
    tok_expect(")");
    vm_node(n)->d = parse_loop_body();
    sym_scope_exit();
    return n;
}

static int parse_return(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    const FuncEntry *fn = &vm_prog.funcs[sym_function()];
    vm_next_token();
    int n = node_new(S_RETURN, line, col);
    if (!tok_is(";")) {
        if (fn->returns == T_VOID) {
            vm_fail_at(line, col, "'return' com valor numa função void");
        }
        vm_node(n)->a = parse_expr();
        check_assignable(fn->returns, vm_node(n)->a, line, col, "o retorno da função");
    } else if (vm_is_struct(fn->returns)) {
        vm_fail_at(line, col, "uma função que devolve struct ou union precisa de 'return' com valor");
    }
    tok_expect(";");
    return n;
}

/* A call used as a statement: 'move(NORTH);' */
static int parse_call_statement(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    vm_next_token();
    if (vm_tok.kind == TK_IDENT) {
        vm_fail_at(line, col, "tipo desconhecido '%s': a RatVM conhece int, char, struct e enum", name);
    }
    if (!tok_is("(")) {
        vm_fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
    }
    int call = parse_call(name, line, col);
    if (vm_node(call)->kind == N_ALLOC) {
        parse_warn(line, col, "o endereço que '%s' devolveu se perdeu: guarde num ponteiro", name);
    }
    tok_expect(";");
    int n = node_new(S_CALL, line, col);
    vm_node(n)->a = call;
    return n;
}

static bool starts_call(void)
{
    return vm_tok.kind == TK_IDENT && sym_var(vm_tok.text) == NULL &&
           (sym_visible_func(vm_tok.text) >= 0 || sym_host_func(vm_tok.text) >= 0 || sym_host_const(vm_tok.text) < 0);
}

static int parse_statement(void)
{
    if (++vm_src.depth.stmt > 64)
        vm_fail_at(vm_tok.line, vm_tok.col, "aninhamento excessivo (limite de %d níveis)", 64);
    int result = parse_statement_inner();
    --vm_src.depth.stmt;
    return result;
}

static int parse_statement_inner(void)
{
    static const struct { const char *word; int (*parse)(void); } by_word[] = {
        {"printf", parse_printf}, {"if", parse_if}, {"while", parse_while},
        {"for", parse_for}, {"return", parse_return},
        {"do", parse_do}, {"break", parse_jump}, {"continue", parse_jump}, {"puts", parse_puts},
        {"putchar", parse_putchar}, {"switch", parse_switch}, {"typedef", parse_local_typedef},
        {"case", parse_stray_case}, {"default", parse_stray_case}, {"goto", parse_missing_word},
    };
    for (size_t i = 0; i < sizeof by_word / sizeof by_word[0]; i++) {
        if (tok_word(by_word[i].word)) {
            return by_word[i].parse();
        }
    }
    if (tok_is("{")) {
        return parse_block();
    }
    if (tok_accept(";")) {
        return node_new(S_BLOCK, vm_tok.line, vm_tok.col); /* nothing to do */
    }
    bool place = tok_is("*") || tok_is("(") || tok_is("++") || tok_is("--");
    if (vm_tok.kind != TK_IDENT && !place) {
        vm_fail_at(vm_tok.line, vm_tok.col, "instrução não reconhecida antes de '%s'", tok_desc());
    }
    bool declares = at_type() || tok_word("static");
    if (!declares && starts_call()) {
        return parse_call_statement();
    }
    int s = declares ? parse_decl() : parse_assign();
    tok_expect(";");
    return s;
}
