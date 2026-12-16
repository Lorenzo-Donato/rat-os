#include "vm/parser.h"

#include <stdio.h>
#include <string.h>

#include "vm/expr.h"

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
    if (at(e)->type == T_VOID) {
        vm_fail_at(line, col, "a condição precisa de um valor, e isto é void");
    }
    return e;
}

/* --- declarations ------------------------------------------------------------- */

/* "[4]" or "[]" after a name. Returns the length, 0 for "[]". */
static int parse_length(void)
{
    tok_expect("[");
    if (tok_accept("]")) {
        return 0;
    }
    int line = vm_tok.line;
    int col = vm_tok.col;
    int k = vm_tok.kind == TK_IDENT ? sym_host_const(vm_tok.text) : -1;
    if (vm_tok.kind != TK_NUM && k < 0) {
        vm_fail_at(line, col, "o tamanho do vetor precisa ser um número, como em int v[8]");
    }
    int length = k >= 0 ? vm_prog.host->consts[k].value : vm_tok.num;
    if (length < 1 || length > VM_MAX_ARRAY) {
        vm_fail_at(line, col, "um vetor da RatVM tem de 1 a %d elementos", VM_MAX_ARRAY);
    }
    vm_next_token();
    tok_expect("]");
    return length;
}

/* "{1, 2, 3}". Returns the first expression; counts them. */
static int parse_elements(VmType type, int *count)
{
    NodeList list = {-1, -1};
    *count = 0;
    tok_expect("{");
    while (!tok_is("}")) {
        int line = vm_tok.line;
        int col = vm_tok.col;
        int e = parse_expr();
        check_assignable(type, e, line, col, "o elemento do vetor");
        node_append(&list, e);
        (*count)++;
        if (!tok_accept(",")) {
            break;
        }
    }
    tok_expect("}");
    return list.first;
}

static int parse_array_decl(VmType type, const char *name, int line, int col)
{
    int length = parse_length();
    int n = node_new(S_DECL, line, col);
    if (tok_accept("=")) {
        int count = 0;
        at(n)->b = parse_elements(type, &count);
        at(n)->listed = true;
        if (length == 0) {
            length = count;
        }
        if (count > length) {
            vm_fail_at(line, col, "'%s' tem %d elemento(s) e recebeu %d valores", name, length, count);
        }
    }
    if (length == 0) {
        vm_fail_at(line, col, "falta o tamanho de '%s': int %s[8]", name, name);
    }
    if (length > VM_MAX_ARRAY) {
        vm_fail_at(line, col, "um vetor da RatVM tem de 1 a %d elementos", VM_MAX_ARRAY);
    }
    VarEntry *v = sym_declare(name, type, length, line, col);
    v->assigned = true; /* each element is checked while running */
    at(n)->slot = v->slot;
    at(n)->cells = length;
    at(n)->array = true;
    return n;
}

/* The variable is visible only after its initializer, as in C. */
static int parse_single_decl(VmType type, const char *name, int line, int col)
{
    int init = -1;
    if (tok_accept("=")) {
        init = parse_expr();
        char what[VM_NAME_BYTES + 4];
        snprintf(what, sizeof what, "'%s'", name);
        check_assignable(type, init, line, col, what);
    }
    VarEntry *v = sym_declare(name, type, 0, line, col);
    v->assigned = init >= 0;
    int n = node_new(S_DECL, line, col);
    at(n)->slot = v->slot;
    at(n)->cells = 1;
    at(n)->a = init;
    return n;
}

/* "int a = 1, *p = &a, v[3]", without its ';'. */
static int parse_decl(void)
{
    int first = -1;
    int last = -1;
    VmType type = parse_type();
    for (;;) {
        if (type == T_VOID || type == T_VOID_PTR) {
            vm_fail_at(vm_tok.line, vm_tok.col, "uma variável é 'int', 'int *' ou 'int **', não '%s'", type_name(type));
        }
        if (vm_tok.kind != TK_IDENT) {
            vm_fail_at(vm_tok.line, vm_tok.col, "esperado um nome de variável antes de '%s'", tok_desc());
        }
        char name[32];
        snprintf(name, sizeof name, "%s", vm_tok.text);
        int line = vm_tok.line;
        int col = vm_tok.col;
        vm_next_token();
        int n = tok_is("[") ? parse_array_decl(type, name, line, col) : parse_single_decl(type, name, line, col);
        at(n)->type = type;
        vm_copy_name(at(n)->name, name);
        if (first < 0) {
            first = n;
        } else {
            at(last)->d = n;
        }
        last = n;
        if (!tok_accept(",")) {
            return first;
        }
        type = tok_accept("*") ? (tok_accept("*") ? T_INT_PTR2 : T_INT_PTR) : T_INT;
    }
}

/* --- assignments -------------------------------------------------------------- */

/* "= e", "+= e" or "++". Returns the value node and sets op, or -1 if
 * the current token assigns nothing. */
static int parse_new_value(BinOp *op)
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
static void check_new_value(VmType type, BinOp op, int value, int line, int col, const char *what)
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

static int assign_variable(VarEntry *v, int line, int col)
{
    char what[VM_NAME_BYTES + 4];
    snprintf(what, sizeof what, "'%s'", v->name);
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

/* *p = e, v[i] = e */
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
    BinOp op = OP_NONE;
    int one = parse_new_value(&op);
    VarEntry *v = vm_tok.kind == TK_IDENT ? sym_var(vm_tok.text) : NULL;
    if (v == NULL || v->length > 0) {
        vm_fail_at(line, col, "'++' e '--' antes do nome só funcionam com uma variável");
    }
    vm_next_token();
    int n = node_new(S_ASSIGN, line, col);
    at(n)->type = v->type;
    at(n)->slot = v->slot;
    at(n)->op = op;
    at(n)->a = one;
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
    if (!tok_is("[")) {
        return assign_variable(v, line, col);
    }
    int base = node_new(v->length > 0 ? N_ADDR : N_VAR, line, col);
    at(base)->slot = v->slot;
    at(base)->type = v->length == 0 ? v->type : v->type == T_INT ? T_INT_PTR : T_INT_PTR2;
    v->read = true;
    return assign_place(parse_index(base), line, col);
}

/* --- statements --------------------------------------------------------------- */

static int parse_statement(void);

static int loops_open;   /* around the statement being parsed */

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
        node_append(&body, parse_statement());
    }
    sym_scope_exit();
    vm_next_token();
    at(block)->b = body.first;
    return block;
}

/* Checks a printf argument against its specifier, 'd' or 'p'. */
static void check_printf_arg(char spec, int arg, int line, int col)
{
    VmType t = at(arg)->type;
    if (spec == 'd' && t != T_INT) {
        vm_fail_at(line, col, "%%d mostra um int, e o argumento é '%s' (para um endereço, use %%p)", type_name(t));
    }
    if (spec == 'p' && !vm_is_pointer(t)) {
        vm_fail_at(line, col, "%%p mostra um endereço, e o argumento é '%s'", type_name(t));
    }
}

/* Collects the specifiers of a printf format, refusing unknown ones. */
static int read_format(const char *fmt, char *specs, int max, int line, int col)
{
    int count = 0;
    for (const char *p = fmt; *p != 0; p++) {
        if (*p != '%') {
            continue;
        }
        p++;
        if (*p == '%') {
            continue;
        }
        if (*p != 'd' && *p != 'p') {
            vm_fail_at(line, col, "especificador de formato não suportado: '%%%c' (a RatVM conhece %%d, %%p e %%%%)", *p ? *p : '?');
        }
        if (count < max) {
            specs[count] = *p;
        }
        count++;
    }
    return count;
}

static int parse_printf(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    tok_expect("(");
    if (vm_tok.kind != TK_STR) {
        vm_fail_at(vm_tok.line, vm_tok.col, "printf espera um texto entre aspas como primeiro argumento");
    }
    int n = node_new(S_PRINTF, line, col);
    snprintf(at(n)->fmt, sizeof at(n)->fmt, "%s", vm_tok.str);
    char specs[128];
    int spec_count = read_format(vm_tok.str, specs, (int)sizeof specs, vm_tok.line, vm_tok.col);
    vm_next_token();
    NodeList args = {-1, -1};
    int argc = 0;
    while (tok_accept(",")) {
        int e = parse_expr();
        if (argc < spec_count) {
            check_printf_arg(specs[argc], e, line, col);
        }
        node_append(&args, e);
        argc++;
    }
    if (argc != spec_count) {
        vm_fail_at(line, col, "printf tem %d especificador(es) %%d e %d argumento(s)", spec_count, argc);
    }
    at(n)->b = args.first;
    at(n)->argc = argc;
    tok_expect(")");
    tok_expect(";");
    return n;
}

/* 'puts("ok");' is a printf of the text and a line break. */
static int parse_puts(void)
{
    int n = node_new(S_PRINTF, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    if (vm_tok.kind != TK_STR) {
        vm_fail_at(vm_tok.line, vm_tok.col, "puts espera um texto entre aspas");
    }
    char *fmt = at(n)->fmt;
    size_t used = 0;
    for (const char *p = vm_tok.str; *p != 0; p++) {
        if (used + 4 > sizeof at(n)->fmt) {
            vm_fail_at(vm_tok.line, vm_tok.col, "string longa demais (limite de %d bytes)", (int)used);
        }
        if (*p == '%') {
            fmt[used++] = '%'; /* puts prints it as it is */
        }
        fmt[used++] = *p;
    }
    fmt[used] = '\n';
    vm_next_token();
    tok_expect(")");
    tok_expect(";");
    return n;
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
    if (loops_open == 0) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' só existe dentro de um laço", vm_tok.text);
    }
    vm_next_token();
    tok_expect(";");
    return n;
}

/* Words of C that the RatVM has no meaning for, with a way around them. */
static int parse_missing_word(void)
{
    vm_fail_at(vm_tok.line, vm_tok.col, "a RatVM ainda não conhece '%s': use if/else ou um laço", vm_tok.text);
}

static int parse_for(void)
{
    int n = node_new(S_FOR, vm_tok.line, vm_tok.col);
    vm_next_token();
    tok_expect("(");
    sym_scope_enter();
    if (tok_word("int")) {
        at(n)->a = parse_decl();
    } else if (!tok_is(";")) {
        at(n)->a = parse_assign();
    }
    tok_expect(";");
    if (!tok_is(";")) {
        at(n)->b = parse_condition();
    }
    tok_expect(";");
    if (!tok_is(")")) {
        at(n)->c = parse_assign();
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
        vm_fail_at(line, col, "tipo desconhecido '%s': a RatVM conhece só int", name);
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

static int parse_statement(void)
{
    static const struct { const char *word; int (*parse)(void); } by_word[] = {
        {"printf", parse_printf}, {"if", parse_if}, {"while", parse_while},
        {"for", parse_for}, {"return", parse_return},
        {"do", parse_do}, {"break", parse_jump}, {"continue", parse_jump}, {"puts", parse_puts},
        {"switch", parse_missing_word}, {"goto", parse_missing_word},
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
    if (!at_type() && starts_call()) {
        return parse_call_statement();
    }
    int s = at_type() ? parse_decl() : parse_assign();
    tok_expect(";");
    return s;
}

/* --- functions ---------------------------------------------------------------- */

/* "int soma(int *v, int n)": what a prototype and a definition share. */
typedef struct {
    char name[VM_NAME_BYTES];
    VmType returns;
    int line, col;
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
        parse_length();
        type = type == T_INT ? T_INT_PTR : T_INT_PTR2;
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
    if (!at_type()) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperava uma função, como 'int main(void) { ... }', antes de '%s'", tok_desc());
    }
    sig->returns = parse_type();
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome da função antes de '%s'", tok_desc());
    }
    vm_copy_name(sig->name, vm_tok.text);
    sig->line = vm_tok.line;
    sig->col = vm_tok.col;
    vm_next_token();
    if (!tok_is("(")) {
        vm_fail_at(sig->line, sig->col, "variáveis globais ainda não existem na RatVM: declare '%s' dentro de uma função", sig->name);
    }
    if (strcmp(sig->name, "main") == 0 && sig->returns != T_INT) {
        vm_fail_at(sig->line, sig->col, "o programa precisa começar com 'int main(void)': main devolve int");
    }
    if (sym_host_func(sig->name) >= 0) {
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
        if (fn->params[i].type != sig->params[i].type) {
            return false;
        }
    }
    return true;
}

/* Finds the function or adds it, refusing a signature that disagrees
 * with an earlier one. Returns its index. */
static int declare_function(const Signature *sig)
{
    int f = vm_lookup_func(sig->name);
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
    sym_scope_enter();
    for (int i = 0; i < sig->param_count; i++) {
        VarEntry *v = sym_declare(sig->params[i].name, sig->params[i].type, 0, sig->param_lines[i], sig->param_cols[i]);
        v->assigned = true;
        v->read = true; /* an unused parameter is not worth a warning */
    }
    fn->body = parse_block();
    sym_scope_exit();
    fn->cells = sym_function_cells();
}

static void parse_function(void)
{
    Signature sig;
    memset(&sig, 0, sizeof sig);
    parse_signature(&sig);
    int f = declare_function(&sig);
    sym_set_visible(f);
    if (!tok_accept(";")) {
        parse_body(f, &sig);
    }
}

void vm_parse_unit(int file)
{
    vm_lex_start(file);
    sym_unit_begin();
    vm_next_token();
    while (vm_tok.kind != TK_EOF) {
        parse_function();
    }
}

static bool is_reading(const Node *n)
{
    return n->kind == N_VAR || n->kind == N_LOAD;
}

/* True if the expression, or a part of it, reads a variable. */
static bool reads_variable(int e)
{
    if (e < 0) {
        return false;
    }
    const Node *n = at(e);
    if (is_reading(n)) {
        return true;
    }
    if (n->kind == N_CALL || n->kind == N_HOST) {
        for (int arg = n->b; arg >= 0; arg = at(arg)->next) {
            if (reads_variable(arg)) {
                return true;
            }
        }
        return false;
    }
    return reads_variable(n->a) || reads_variable(n->b) || reads_variable(n->c);
}

static uint32_t add_shape(uint32_t h, const Node *n)
{
    const int parts[] = {(int)n->kind, (int)n->type, (int)n->op, n->value, n->slot, n->cells, n->argc};
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        h = (h ^ (uint32_t)parts[i]) * 16777619u;
    }
    for (const char *p = n->fmt; *p != 0; p++) {
        h = (h ^ (unsigned char)*p) * 16777619u;
    }
    return h;
}

void vm_facts(int file, VmFacts *out)
{
    memset(out, 0, sizeof *out);
    if (file < 0 || file >= vm_src.count) {
        return;
    }
    out->includes = vm_src.included[file];
    out->shape = 2166136261u;
    for (int i = 0; i < vm_prog.node_count; i++) {
        const Node *n = at(i);
        if (n->file != file) {
            continue;
        }
        out->shape = add_shape(out->shape, n);
        out->variables += n->kind == S_DECL;
        out->loops += n->kind == S_FOR || n->kind == S_WHILE || n->kind == S_DO;
        out->branches += n->kind == S_IF || n->kind == N_COND;
        out->allocations += n->kind == N_ALLOC;
        for (int arg = n->kind == S_PRINTF ? n->b : -1; arg >= 0; arg = at(arg)->next) {
            out->prints_variable = out->prints_variable || reads_variable(arg);
        }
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
}
