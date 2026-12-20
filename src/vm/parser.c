#include "vm/parser.h"

#include <stdio.h>
#include <string.h>

#include "vm/decl.h"
#include "vm/print.h"

static Node *at(int node)
{
    return &vm_prog.nodes[node];
}

/* An expression whose value is needed: a condition, for instance. */
static int parse_condition(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_expr();
    if (at(e)->type == T_VOID || vm_is_struct(at(e)->type)) {
        vm_fail_at(line, col, "a condição precisa de um valor, e isto é %s", type_name(at(e)->type));
    }
    if ((at(e)->kind == N_SET || at(e)->kind == N_PUT) && at(e)->op == OP_NONE && !at(e)->listed) {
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
    at(n)->type = v->type;
    at(n)->slot = v->slot;
    at(n)->op = op;
    at(n)->a = value;
    return n;
}

/* "a = b" between structs: every byte. */
static int copy_struct(int place, int value, int line, int col)
{
    int n = node_new(S_COPY, line, col);
    at(n)->type = at(place)->type;
    at(n)->value = type_bytes(at(place)->type);
    at(n)->a = at(place)->a;
    at(n)->b = value;
    return n;
}

/* *p = e, v[i] = e, s.x = e */
static int assign_place(int place, int line, int col)
{
    if (at(place)->kind != N_LOAD) {
        vm_fail_at(line, col, "expressão sem efeito: só '*p', 'v[i]' ou uma variável recebem valor");
    }
    BinOp op = OP_NONE;
    int value = parse_new_value(&op);
    if (value < 0) {
        vm_fail_at(line, col, "expressão sem efeito: o valor lido nunca é usado");
    }
    check_new_value(at(place)->type, op, value, line, col, "o destino");
    if (vm_is_struct(at(place)->type)) {
        return copy_struct(place, value, line, col);
    }
    int n = node_new(S_STORE, line, col);
    at(n)->type = at(place)->type;
    at(n)->op = op;
    at(n)->a = at(place)->a;
    at(n)->b = value;
    return n;
}

/* "++i" reads like "i++" when nobody uses the value. */
static int parse_prefix_step(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_expr();
    if (at(e)->kind != N_SET && at(e)->kind != N_PUT) {
        vm_fail_at(line, col, "expressão sem efeito: o valor lido nunca é usado");
    }
    int n = node_new(S_CALL, line, col);
    at(n)->a = e;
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
            at(s)->a = call;
            return s;
        }
        if (v->constant) vm_fail_at(line, col, "'%s' é const: só recebe valor na declaração", v->name);
        tok_expect("=");
        int value = callback_target(v->callback - 1, line, col);
        int s = node_new(v->address != 0 ? S_STORE : S_ASSIGN, line, col);
        at(s)->type = T_INT;
        at(s)->op = OP_NONE;
        if (v->address != 0) { /* a global lives at an address, not in a slot */
            int place = variable_node(v, line, col);
            at(s)->a = at(place)->a;
            at(s)->b = value;
        } else {
            at(s)->slot = v->slot;
            at(s)->a = value;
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

/* --- statements --------------------------------------------------------------- */

static int parse_statement(void);

static int loops_open;   /* around the statement being parsed */
static int switches_open;

static int parse_loop_body(void)
{
    loops_open++;
    int body = parse_statement();
    loops_open--;
    return body;
}

static int parse_block(void)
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
    at(block)->b = body.first;
    return block;
}

static int parse_if(void)
{
    int n = node_new(S_IF, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    at(n)->a = parse_condition();
    tok_expect(")");
    at(n)->b = parse_statement();
    if (tok_word("else")) {
        vm_next_token();
        at(n)->c = parse_statement();
    }
    return n;
}

static int parse_while(void)
{
    int n = node_new(S_WHILE, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    at(n)->a = parse_condition();
    tok_expect(")");
    at(n)->b = parse_loop_body();
    return n;
}

static int parse_do(void)
{
    int n = node_new(S_DO, vm_tok.line, vm_tok.col);
    vm_next_token();
    at(n)->b = parse_loop_body();
    if (!tok_word("while")) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado '%s' antes de '%s'", "while", tok_desc());
    }
    vm_next_token();
    tok_expect("(");
    at(n)->a = parse_condition();
    tok_expect(")");
    tok_expect(";");
    return n;
}

/* 'break;' and 'continue;' */
static int parse_jump(void)
{
    int n = node_new(tok_word("break") ? S_BREAK : S_CONTINUE, vm_tok.line, vm_tok.col);
    if (loops_open == 0 && (switches_open == 0 || tok_word("continue"))) {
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
    at(n)->listed = tok_word("default");
    vm_next_token();
    if (!at(n)->listed) {
        at(n)->value = parse_constant();
    }
    for (int s = first; s >= 0; s = at(s)->next) {
        if (at(s)->kind == S_CASE && at(s)->listed == at(n)->listed && at(s)->value == at(n)->value) {
            vm_fail_at(line, col, "este caso já existe na linha %d", at(s)->line);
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
    at(n)->a = parse_condition();
    if (!vm_is_number(at(at(n)->a)->type)) {
        vm_fail_at(line, col, "switch escolhe por um int, e recebeu '%s'", type_name(at(at(n)->a)->type));
    }
    tok_expect(")");
    tok_expect("{");
    sym_scope_enter();
    switches_open++;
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
    switches_open--;
    sym_scope_exit();
    vm_next_token();
    at(n)->b = body.first;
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
    at(block)->b = list.first;
    return block;
}

static int parse_for(void)
{
    int n = node_new(S_FOR, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    sym_scope_enter();
    if (at_type()) {
        at(n)->a = parse_decl();
    } else if (!tok_is(";")) {
        at(n)->a = parse_assign_list();
    }
    tok_expect(";");
    if (!tok_is(";")) {
        at(n)->b = parse_condition();
    }
    tok_expect(";");
    if (!tok_is(")")) {
        at(n)->c = parse_assign_list();
    }
    tok_expect(")");
    at(n)->d = parse_loop_body();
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
        at(n)->a = parse_expr();
        check_assignable(fn->returns, at(n)->a, line, col, "o retorno da função");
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
    if (at(call)->kind == N_ALLOC) {
        parse_warn(line, col, "o endereço que '%s' devolveu se perdeu: guarde num ponteiro", name);
    }
    tok_expect(";");
    int n = node_new(S_CALL, line, col);
    at(n)->a = call;
    return n;
}

static bool starts_call(void)
{
    return vm_tok.kind == TK_IDENT && sym_var(vm_tok.text) == NULL &&
           (sym_visible_func(vm_tok.text) >= 0 || sym_host_func(vm_tok.text) >= 0 || sym_host_const(vm_tok.text) < 0);
}

static int parse_statement_inner(void);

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

/* --- functions ---------------------------------------------------------------- */

/* "int soma(int *v, int n)": what a prototype and a definition share. */
typedef struct {
    char name[VM_NAME_BYTES];
    VmType returns;
    int line, col;
    bool is_static;
    Param params[VM_MAX_PARAMS];
    int param_lines[VM_MAX_PARAMS];
    int param_cols[VM_MAX_PARAMS];
    int param_count;
} Signature;

/* "int n", "int *v" or "int v[]", which is the same as "int *v". */
static void parse_param(Signature *sig)
{
    if (!at_type()) {
        vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros são 'int nome' (encontrei '%s')", tok_desc());
    }
    VmType type = parse_type();
    if (type == T_VOID && sig->param_count == 0 && tok_is(")")) {
        return; /* (void) */
    }
    if (tok_accept("(")) {
        if (sig->param_count >= VM_MAX_PARAMS)
            vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
        int pos = sig->param_count++;
        Param *p = &sig->params[pos];
        sig->param_lines[pos] = vm_tok.line;
        sig->param_cols[pos] = vm_tok.col;
        p->type = T_INT;
        p->callback = callback_decl(type, p->name, &p->fixed) + 1;
        return;
    }
    if (type == T_VOID || vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome do parâmetro antes de '%s'", tok_desc());
    }
    if (sig->param_count == VM_MAX_PARAMS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
    }
    int i = sig->param_count++;
    vm_copy_name(sig->params[i].name, vm_tok.text);
    sig->param_lines[i] = vm_tok.line;
    sig->param_cols[i] = vm_tok.col;
    vm_next_token();
    if (tok_is("[")) {
        int length;
        parse_dimensions(&length, &sig->params[i].row);
        type = pointer_to(type, vm_tok.line, vm_tok.col);
    }
    sig->params[i].type = type;
}

/* "(void)", "()" or a list. */
static void parse_params(Signature *sig)
{
    tok_expect("(");
    if (tok_accept(")")) {
        return;
    }
    do {
        parse_param(sig);
    } while (tok_accept(","));
    tok_expect(")");
}

static void parse_signature(Signature *sig)
{
    if (strcmp(sig->name, "main") == 0 && sig->returns != T_INT) {
        vm_fail_at(sig->line, sig->col, "o programa precisa começar com 'int main(void)': main devolve int");
    }
    if (sym_host_owns(sig->name)) {
        vm_fail_at(sig->line, sig->col, "'%s' já é uma função da API e não pode ser redefinida", sig->name);
    }
    parse_params(sig);
}

static bool same_signature(const FuncEntry *fn, const Signature *sig)
{
    if (fn->returns != sig->returns || fn->param_count != sig->param_count) {
        return false;
    }
    for (int i = 0; i < sig->param_count; i++) {
        if (fn->params[i].type != sig->params[i].type || fn->params[i].row != sig->params[i].row ||
            fn->params[i].callback != sig->params[i].callback) {
            return false;
        }
    }
    return true;
}

/* Finds the function or adds it, refusing a signature that disagrees
 * with an earlier one. Returns its index. */
static int declare_function(const Signature *sig)
{
    int f = vm_lookup_func(sig->name, sym_unit());
    if (f >= 0) {
        const FuncEntry *fn = &vm_prog.funcs[f];
        if (!same_signature(fn, sig)) {
            vm_fail_at(sig->line, sig->col, "tipos conflitantes para '%s' (declarada antes em %s:%d)",
                       sig->name, vm_src.names[fn->file], fn->line);
        }
        return f;
    }
    if (vm_prog.func_count == VM_MAX_FUNCS) {
        vm_fail_at(sig->line, sig->col, "funções demais (limite de %d)", VM_MAX_FUNCS);
    }
    FuncEntry *fn = &vm_prog.funcs[vm_prog.func_count];
    memset(fn, 0, sizeof *fn);
    vm_copy_name(fn->name, sig->name);
    memcpy(fn->params, sig->params, sizeof fn->params);
    fn->returns = sig->returns;
    fn->param_count = sig->param_count;
    fn->body = -1;
    fn->unit = sig->is_static ? sym_unit() : -1;
    fn->file = vm_tok.file;
    fn->line = sig->line;
    fn->col = sig->col;
    return vm_prog.func_count++;
}

static void parse_body(int f, const Signature *sig)
{
    FuncEntry *fn = &vm_prog.funcs[f];
    if (fn->body >= 0) {
        vm_fail_at(sig->line, sig->col, "múltipla definição de '%s'; a primeira está em %s:%d",
                   sig->name, vm_src.names[fn->file], fn->line);
    }
    memcpy(fn->params, sig->params, sizeof fn->params);
    fn->file = vm_tok.file;
    fn->line = sig->line;
    fn->col = sig->col;
    sym_function_begin(f);
    loops_open = 0;
    switches_open = 0;
    sym_scope_enter();
    for (int i = 0; i < sig->param_count; i++) {
        VarEntry *v = sym_declare(sig->params[i].name, sig->params[i].type, 0, 0, sig->param_lines[i], sig->param_cols[i]);
        fn->params[i].slot = v->slot;
        v->callback = sig->params[i].callback;
        v->constant = sig->params[i].fixed;
        v->row = sig->params[i].row;
        v->assigned = true;
        v->read = true; /* an unused parameter is not worth a warning */
    }
    fn->body = parse_block();
    sym_scope_exit();
    fn->cells = sym_function_cells();
    sym_function_end();
}

/* After a type and a name, at '('. Returns true if it had a body. */
static bool parse_function(Signature *sig)
{
    parse_signature(sig);
    int f = declare_function(sig);
    sym_set_visible(f);
    if (!tok_is("{")) {
        return false;
    }
    parse_body(f, sig);
    return true;
}

static Storage parse_storage(void)
{
    Storage how = {false, false, false};
    while (tok_word("static") || tok_word("extern")) {
        how.is_static = how.is_static || tok_word("static");
        how.is_extern = how.is_extern || tok_word("extern");
        vm_next_token();
    }
    how.is_const = tok_word("const");
    return how;
}

/* Anything outside functions: a function, variables, a type. */
static void parse_outside(void)
{
    if (tok_word("typedef")) {
        vm_next_token();
        parse_typedef();
        return;
    }
    Storage how = parse_storage();
    if (!at_type()) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperava uma função, como 'int main(void) { ... }', antes de '%s'", tok_desc());
    }
    VmType base = parse_base();
    if (tok_accept(";")) {
        return; /* only a struct or an enum */
    }
    do {
        Signature sig;
        memset(&sig, 0, sizeof sig);
        sig.returns = parse_stars(base);
        sig.is_static = how.is_static;
        if (tok_is("(")) { /* a global pointer to a function */
            parse_global_callback(sig.returns, how);
            break;
        }
        if (vm_tok.kind != TK_IDENT) {
            vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome da função antes de '%s'", tok_desc());
        }
        vm_copy_name(sig.name, vm_tok.text);
        sig.line = vm_tok.line;
        sig.col = vm_tok.col;
        vm_next_token();
        if (!tok_is("(")) {
            parse_global(sig.returns, sig.name, how, sig.line, sig.col);
        } else if (parse_function(&sig)) {
            return;
        }
    } while (tok_accept(","));
    tok_expect(";");
}

void vm_parse_unit(int file)
{
    vm_lex_start(file);
    sym_unit_begin(file);
    types_unit_begin();
    vm_next_token();
    while (vm_tok.kind != TK_EOF) {
        if (parse_static_assert()) continue;
        parse_outside();
    }
}

/* Every function that is called must be defined somewhere. */
void vm_link_program(void)
{
    for (int i = 0; i < vm_prog.func_count; i++) {
        const FuncEntry *fn = &vm_prog.funcs[i];
        if (fn->used && fn->body < 0) {
            vm_fail_in(fn->use_file, fn->use_line, fn->use_col,
                       "referência indefinida para '%s' (declarada, mas nenhum arquivo a define)", fn->name);
        }
    }
    link_globals();
}
