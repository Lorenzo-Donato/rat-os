#include "vm/parser.h"

#include <stdio.h>
#include <string.h>

#include "vm/lexer.h"

static bool visible[VM_MAX_FUNCS];   /* declared in the current translation unit */
static int cur_func;                 /* the function being parsed */

typedef struct {
    char name[VM_NAME_BYTES];
    int depth;
    int slot;
    int line;
    int col;
    bool read;       /* used in an expression */
    bool assigned;   /* has a value, from its initializer or an assignment */
} VarEntry;

static void add_warning(int line, int col, const char *fmt, ...)
{
    if (vm_prog.warning_count >= VM_MAX_WARNINGS) {
        return;
    }
    VmDiag *w = &vm_prog.warnings[vm_prog.warning_count++];
    snprintf(w->file, sizeof w->file, "%s", vm_src.names[vm_tok.file]);
    w->line = line;
    w->col = col;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(w->msg, sizeof w->msg, fmt, ap);
    va_end(ap);
}

static VarEntry vars[VM_MAX_VARS];
static int var_count;
static int scope_depth;
static int slot_count;

static int new_node(NodeKind kind, int line, int col)
{
    if (vm_prog.node_count == VM_MAX_NODES) {
        vm_fail_at(line, col, "programa grande demais para a RatVM (limite de %d construções)", VM_MAX_NODES);
    }
    Node *n = &vm_prog.nodes[vm_prog.node_count];
    memset(n, 0, sizeof *n);
    n->kind = kind;
    n->file = vm_tok.file;
    n->line = line;
    n->col = col;
    n->a = n->b = n->c = n->d = -1;
    n->next = -1;
    return vm_prog.node_count++;
}

static bool is_punct(const char *s)
{
    return vm_tok.kind == TK_PUNCT && strcmp(vm_tok.text, s) == 0;
}

static bool is_word(const char *s)
{
    return vm_tok.kind == TK_IDENT && strcmp(vm_tok.text, s) == 0;
}

static const char *tok_desc(void)
{
    static char buf[48];
    switch (vm_tok.kind) {
    case TK_EOF:
        return "fim do arquivo";
    case TK_STR:
        return "string";
    default:
        snprintf(buf, sizeof buf, "%s", vm_tok.text);
        return buf;
    }
}

static void expect_punct(const char *s)
{
    if (!is_punct(s)) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado '%s' antes de '%s'", s, tok_desc());
    }
    vm_next_token();
}

static int lookup_var(const char *name)
{
    for (int i = var_count - 1; i >= 0; i--) {
        if (strcmp(vars[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int lookup_host_func(const char *name)
{
    if (vm_prog.host == NULL) {
        return -1;
    }
    for (int i = 0; i < vm_prog.host->func_count; i++) {
        if (strcmp(vm_prog.host->funcs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int lookup_host_const(const char *name)
{
    if (vm_prog.host == NULL) {
        return -1;
    }
    for (int i = 0; i < vm_prog.host->const_count; i++) {
        if (strcmp(vm_prog.host->consts[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void scope_enter(void)
{
    scope_depth++;
}

static void scope_exit(void)
{
    while (var_count > 0 && vars[var_count - 1].depth >= scope_depth) {
        var_count--;
        if (!vars[var_count].read) {
            add_warning(vars[var_count].line, vars[var_count].col,
                        "'%s' foi declarada e nunca lida", vars[var_count].name);
        }
    }
    scope_depth--;
}

static int parse_expr(void);

/* After the name: '(' arguments ')'. */
static int parse_call(const char *name, int line, int col, bool want_value)
{
    int user = -1;
    if (lookup_var(name) < 0) {
        user = vm_lookup_func(name);
        if (user >= 0 && !visible[user]) {
            user = -1;
        }
    }
    int hosted = user < 0 ? lookup_host_func(name) : -1;
    if (user < 0 && hosted < 0) {
        if (lookup_var(name) >= 0) {
            vm_fail_at(line, col, "'%s' é uma variável, não uma função", name);
        }
        vm_fail_at(line, col, "a função '%s' não foi declarada (falta um protótipo ou um #include?)", name);
    }
    int expected = user >= 0 ? vm_prog.funcs[user].param_count : vm_prog.host->funcs[hosted].argc;
    bool is_void = user >= 0 ? vm_prog.funcs[user].returns_void : vm_prog.host->funcs[hosted].returns_void;
    if (want_value && is_void) {
        vm_fail_at(line, col, "'%s' é void e não devolve valor para usar numa expressão", name);
    }
    expect_punct("(");
    int n = new_node(N_CALL, line, col);
    vm_prog.nodes[n].op = hosted >= 0 ? 1 : 0;
    vm_prog.nodes[n].value = hosted >= 0 ? hosted : user;
    int last = -1;
    int argc = 0;
    if (!is_punct(")")) {
        for (;;) {
            int e = parse_expr();
            if (last < 0) {
                vm_prog.nodes[n].b = e;
            } else {
                vm_prog.nodes[last].next = e;
            }
            last = e;
            argc++;
            if (!is_punct(",")) {
                break;
            }
            vm_next_token();
        }
    }
    expect_punct(")");
    if (argc != expected) {
        vm_fail_at(line, col, "'%s' espera %d argumento(s) e recebeu %d", name, expected, argc);
    }
    vm_prog.nodes[n].argc = argc;
    if (user >= 0 && !vm_prog.funcs[user].used) {
        vm_prog.funcs[user].used = true;
        vm_prog.funcs[user].use_file = vm_tok.file;
        vm_prog.funcs[user].use_line = line;
        vm_prog.funcs[user].use_col = col;
    }
    return n;
}

static int parse_primary(void)
{
    if (vm_tok.kind == TK_NUM) {
        int n = new_node(N_NUM, vm_tok.line, vm_tok.col);
        vm_prog.nodes[n].value = vm_tok.num;
        vm_next_token();
        return n;
    }
    if (vm_tok.kind == TK_IDENT) {
        char name[32];
        snprintf(name, sizeof name, "%s", vm_tok.text);
        int line = vm_tok.line;
        int col = vm_tok.col;
        vm_next_token();
        int idx = lookup_var(name);
        if (idx < 0 && is_punct("(")) {
            return parse_call(name, line, col, true);
        }
        if (idx < 0) {
            int k = lookup_host_const(name);
            if (k >= 0) {
                int n = new_node(N_NUM, line, col);
                vm_prog.nodes[n].value = vm_prog.host->consts[k].value;
                return n;
            }
            vm_fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
        }
        if (is_punct("(")) {
            vm_fail_at(line, col, "'%s' é uma variável, não uma função", name);
        }
        if (!vars[idx].assigned) {
            add_warning(line, col, "'%s' pode não ter sido inicializada", vars[idx].name);
            vars[idx].assigned = true; /* warn once per variable */
        }
        vars[idx].read = true;
        int n = new_node(N_VAR, line, col);
        vm_prog.nodes[n].slot = vars[idx].slot;
        return n;
    }
    if (is_punct("(")) {
        vm_next_token();
        int e = parse_expr();
        expect_punct(")");
        return e;
    }
    vm_fail_at(vm_tok.line, vm_tok.col, "esperava uma expressão antes de '%s'", tok_desc());
}

static int parse_unary(void)
{
    if (is_punct("-") || is_punct("!")) {
        int kind = is_punct("-") ? N_NEG : N_NOT;
        int line = vm_tok.line;
        int col = vm_tok.col;
        vm_next_token();
        int n = new_node((NodeKind)kind, line, col);
        vm_prog.nodes[n].a = parse_unary();
        return n;
    }
    return parse_primary();
}

static int parse_binary_level(int level)
{
    /* levels, from loosest to tightest */
    static const struct { const char *text; int op; } table[][2] = {
        {{"||", OP_OR}, {NULL, 0}},
        {{"&&", OP_AND}, {NULL, 0}},
        {{"==", OP_EQ}, {"!=", OP_NE}},
        {{"<", OP_LT}, {">", OP_GT}},
        {{"<=", OP_LE}, {">=", OP_GE}},
        {{"+", OP_ADD}, {"-", OP_SUB}},
        {{"*", OP_MUL}, {"/", OP_DIV}},
    };
    const int levels = (int)(sizeof table / sizeof table[0]);
    if (level == levels) {
        return parse_unary();
    }
    int left = parse_binary_level(level + 1);
    for (;;) {
        int op = -1;
        for (int i = 0; i < 2; i++) {
            if (table[level][i].text != NULL && is_punct(table[level][i].text)) {
                op = table[level][i].op;
            }
        }
        if (op < 0 && level == 6 && is_punct("%")) {
            op = OP_MOD;
        }
        if (op < 0) {
            return left;
        }
        int line = vm_tok.line;
        int col = vm_tok.col;
        vm_next_token();
        int n = new_node(N_BIN, line, col);
        vm_prog.nodes[n].op = op;
        vm_prog.nodes[n].a = left;
        vm_prog.nodes[n].b = parse_binary_level(level + 1);
        left = n;
    }
}

static int parse_expr(void)
{
    return parse_binary_level(0);
}

/* Counts the specifiers in a printf format and rejects unknown ones. */
static int check_format(const char *fmt, int line, int col)
{
    int specs = 0;
    for (const char *p = fmt; *p != 0; p++) {
        if (*p != '%') {
            continue;
        }
        p++;
        if (*p == '%') {
            continue;
        }
        if (*p == 'd') {
            specs++;
            continue;
        }
        vm_fail_at(line, col, "especificador de formato não suportado: '%%%c' (a RatVM conhece %%d e %%%%)", *p ? *p : '?');
    }
    return specs;
}

static int parse_statement(void);

static int parse_block(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    expect_punct("{");
    int block = new_node(S_BLOCK, line, col);
    scope_enter();
    int last = -1;
    while (!is_punct("}")) {
        if (vm_tok.kind == TK_EOF) {
            vm_fail_at(vm_tok.line, vm_tok.col, "bloco sem fechamento: falta '}'");
        }
        int s = parse_statement();
        if (last < 0) {
            vm_prog.nodes[block].b = s;
        } else {
            vm_prog.nodes[last].next = s;
        }
        last = s;
    }
    scope_exit();
    vm_next_token();
    return block;
}

static int declare_var(const char *name, int line, int col, bool assigned)
{
    for (int i = var_count - 1; i >= 0 && vars[i].depth == scope_depth; i--) {
        if (strcmp(vars[i].name, name) == 0) {
            vm_fail_at(line, col, "redeclaração de '%s' no mesmo escopo", name);
        }
    }
    if (var_count == VM_MAX_VARS || slot_count == VM_MAX_VARS) {
        vm_fail_at(line, col, "variáveis demais numa função (limite de %d)", VM_MAX_VARS);
    }
    int slot = slot_count++;
    vm_copy_name(vars[var_count].name, name);
    vars[var_count].depth = scope_depth;
    vars[var_count].slot = slot;
    vars[var_count].line = line;
    vars[var_count].col = col;
    vars[var_count].read = false;
    vars[var_count].assigned = assigned;
    var_count++;
    return slot;
}

/* A declaration, without its ';'. The variable is visible only after
 * its initializer, as in C. */
static int parse_decl(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token(); /* 'int' */
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado um nome de variável antes de '%s'", tok_desc());
    }
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    int name_line = vm_tok.line;
    int name_col = vm_tok.col;
    vm_next_token();
    int init = -1;
    if (is_punct("=")) {
        vm_next_token();
        init = parse_expr();
    }
    int slot = declare_var(name, name_line, name_col, init >= 0);
    int n = new_node(S_DECL, line, col);
    vm_prog.nodes[n].slot = slot;
    vm_prog.nodes[n].a = init;
    vm_copy_name(vm_prog.nodes[n].name, name);
    return n;
}

/* An assignment 'name = expr', without its ';'. */
static int parse_assign(void)
{
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperava uma atribuição antes de '%s'", tok_desc());
    }
    int idx = lookup_var(vm_tok.text);
    if (idx < 0) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não foi declarado neste escopo", vm_tok.text);
    }
    int line = vm_tok.line;
    int col = vm_tok.col;
    int slot = vars[idx].slot;
    vm_next_token();
    if (!is_punct("=")) {
        vm_fail_at(line, col, "expressão sem efeito: o resultado de '%s' nunca é usado", vars[idx].name);
    }
    vm_next_token();
    int n = new_node(S_ASSIGN, line, col);
    vm_prog.nodes[n].slot = slot;
    vm_prog.nodes[n].a = parse_expr();
    vars[idx].assigned = true;
    return n;
}

static bool names_function(const char *name)
{
    int f = vm_lookup_func(name);
    return (f >= 0 && visible[f]) || lookup_host_func(name) >= 0;
}

static int parse_printf(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    expect_punct("(");
    if (vm_tok.kind != TK_STR) {
        vm_fail_at(vm_tok.line, vm_tok.col, "printf espera um texto entre aspas como primeiro argumento");
    }
    int n = new_node(S_PRINTF, line, col);
    snprintf(vm_prog.nodes[n].fmt, sizeof vm_prog.nodes[n].fmt, "%s", vm_tok.str);
    int specs = check_format(vm_tok.str, vm_tok.line, vm_tok.col);
    vm_next_token();
    int last = -1;
    int argc = 0;
    while (is_punct(",")) {
        vm_next_token();
        int e = parse_expr();
        if (last < 0) {
            vm_prog.nodes[n].b = e;
        } else {
            vm_prog.nodes[last].next = e;
        }
        last = e;
        argc++;
    }
    if (argc != specs) {
        vm_fail_at(line, col, "printf tem %d especificador(es) %%d e %d argumento(s)", specs, argc);
    }
    vm_prog.nodes[n].argc = argc;
    expect_punct(")");
    expect_punct(";");
    return n;
}

static int parse_if(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    expect_punct("(");
    int n = new_node(S_IF, line, col);
    vm_prog.nodes[n].a = parse_expr();
    expect_punct(")");
    vm_prog.nodes[n].b = parse_statement();
    if (is_word("else")) {
        vm_next_token();
        vm_prog.nodes[n].c = parse_statement();
    }
    return n;
}

static int parse_while(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    expect_punct("(");
    int n = new_node(S_WHILE, line, col);
    vm_prog.nodes[n].a = parse_expr();
    expect_punct(")");
    vm_prog.nodes[n].b = parse_statement();
    return n;
}

static int parse_for(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    expect_punct("(");
    scope_enter();
    int n = new_node(S_FOR, line, col);
    if (is_word("int")) {
        vm_prog.nodes[n].a = parse_decl();
    } else if (!is_punct(";")) {
        vm_prog.nodes[n].a = parse_assign();
    }
    expect_punct(";");
    if (!is_punct(";")) {
        vm_prog.nodes[n].b = parse_expr();
    }
    expect_punct(";");
    if (!is_punct(")")) {
        vm_prog.nodes[n].c = parse_assign();
    }
    expect_punct(")");
    vm_prog.nodes[n].d = parse_statement();
    scope_exit();
    return n;
}

static int parse_return(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    int n = new_node(S_RETURN, line, col);
    if (!is_punct(";")) {
        if (vm_prog.funcs[cur_func].returns_void) {
            vm_fail_at(line, col, "'return' com valor numa função void");
        }
        vm_prog.nodes[n].a = parse_expr();
    }
    expect_punct(";");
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
    if (!is_punct("(")) {
        vm_fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
    }
    int call = parse_call(name, line, col, false);
    expect_punct(";");
    int n = new_node(S_CALL, line, col);
    vm_prog.nodes[n].a = call;
    return n;
}

static int parse_statement(void)
{
    static const struct { const char *word; int (*parse)(void); } by_word[] = {
        {"printf", parse_printf}, {"if", parse_if}, {"while", parse_while},
        {"for", parse_for}, {"return", parse_return},
    };
    if (is_punct("{")) {
        return parse_block();
    }
    for (size_t i = 0; i < sizeof by_word / sizeof by_word[0]; i++) {
        if (is_word(by_word[i].word)) {
            return by_word[i].parse();
        }
    }
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "instrução não reconhecida antes de '%s'", tok_desc());
    }
    int s;
    if (is_word("int")) {
        s = parse_decl();
    } else if (lookup_var(vm_tok.text) < 0 &&
               (names_function(vm_tok.text) || lookup_host_const(vm_tok.text) < 0)) {
        return parse_call_statement();
    } else {
        s = parse_assign();
    }
    expect_punct(";");
    return s;
}

/* "(void)", "()" or "(int a, int b)". */
static int parse_params(char params[][VM_NAME_BYTES], int *lines, int *cols)
{
    expect_punct("(");
    int count = 0;
    if (is_word("void")) {
        vm_next_token();
        expect_punct(")");
        return 0;
    }
    if (is_punct(")")) {
        vm_next_token();
        return 0;
    }
    for (;;) {
        if (!is_word("int")) {
            vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros são 'int nome' (encontrei '%s')", tok_desc());
        }
        vm_next_token();
        if (vm_tok.kind != TK_IDENT) {
            vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome do parâmetro antes de '%s'", tok_desc());
        }
        if (count == VM_MAX_PARAMS) {
            vm_fail_at(vm_tok.line, vm_tok.col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
        }
        vm_copy_name(params[count], vm_tok.text);
        lines[count] = vm_tok.line;
        cols[count] = vm_tok.col;
        count++;
        vm_next_token();
        if (!is_punct(",")) {
            break;
        }
        vm_next_token();
    }
    expect_punct(")");
    return count;
}

/* A prototype or a definition at the top of a file. */
/* "int soma(int a, int b)": what a prototype and a definition share. */
typedef struct {
    char name[VM_NAME_BYTES];
    bool returns_void;
    int line, col;
    char params[VM_MAX_PARAMS][VM_NAME_BYTES];
    int param_lines[VM_MAX_PARAMS];
    int param_cols[VM_MAX_PARAMS];
    int param_count;
} Signature;

static void parse_signature(Signature *sig)
{
    if (!is_word("int") && !is_word("void")) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperava uma função, como 'int main(void) { ... }', antes de '%s'", tok_desc());
    }
    sig->returns_void = is_word("void");
    vm_next_token();
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome da função antes de '%s'", tok_desc());
    }
    vm_copy_name(sig->name, vm_tok.text);
    sig->line = vm_tok.line;
    sig->col = vm_tok.col;
    vm_next_token();
    if (!is_punct("(")) {
        vm_fail_at(sig->line, sig->col, "variáveis globais ainda não existem na RatVM: declare '%s' dentro de uma função", sig->name);
    }
    if (strcmp(sig->name, "main") == 0 && sig->returns_void) {
        vm_fail_at(sig->line, sig->col, "o programa precisa começar com 'int main(void)': main devolve int");
    }
    if (lookup_host_func(sig->name) >= 0) {
        vm_fail_at(sig->line, sig->col, "'%s' já é uma função da API e não pode ser redefinida", sig->name);
    }
    sig->param_count = parse_params(sig->params, sig->param_lines, sig->param_cols);
}

/* Finds the function or adds it, refusing a signature that disagrees
 * with an earlier one. Returns its index. */
static int declare_function(const Signature *sig)
{
    int f = vm_lookup_func(sig->name);
    if (f >= 0) {
        const FuncEntry *e = &vm_prog.funcs[f];
        if (e->returns_void != sig->returns_void || e->param_count != sig->param_count) {
            vm_fail_at(sig->line, sig->col, "tipos conflitantes para '%s' (declarada antes em %s:%d)",
                       sig->name, vm_src.names[e->file], e->line);
        }
        return f;
    }
    if (vm_prog.func_count == VM_MAX_FUNCS) {
        vm_fail_at(sig->line, sig->col, "funções demais (limite de %d)", VM_MAX_FUNCS);
    }
    FuncEntry *e = &vm_prog.funcs[vm_prog.func_count];
    memset(e, 0, sizeof *e);
    vm_copy_name(e->name, sig->name);
    e->returns_void = sig->returns_void;
    e->param_count = sig->param_count;
    e->body = -1;
    e->file = vm_tok.file;
    e->line = sig->line;
    e->col = sig->col;
    return vm_prog.func_count++;
}

static void parse_body(int f, const Signature *sig)
{
    FuncEntry *e = &vm_prog.funcs[f];
    if (e->body >= 0) {
        vm_fail_at(sig->line, sig->col, "múltipla definição de '%s'; a primeira está em %s:%d",
                   sig->name, vm_src.names[e->file], e->line);
    }
    memcpy(e->params, sig->params, sizeof e->params);
    e->file = vm_tok.file;
    e->line = sig->line;
    e->col = sig->col;
    cur_func = f;
    var_count = 0;
    scope_depth = 0;
    slot_count = 0;
    scope_enter();
    for (int i = 0; i < sig->param_count; i++) {
        declare_var(sig->params[i], sig->param_lines[i], sig->param_cols[i], true);
        vars[var_count - 1].read = true; /* an unused parameter is not worth a warning */
    }
    e->body = parse_block();
    scope_exit();
    e->slot_count = slot_count;
}

static void parse_function(void)
{
    Signature sig;
    memset(&sig, 0, sizeof sig);
    parse_signature(&sig);
    int f = declare_function(&sig);
    visible[f] = true;
    if (is_punct(";")) {
        vm_next_token();
    } else {
        parse_body(f, &sig);
    }
}

void vm_parse_unit(int file)
{
    vm_lex_start(file);
    memset(visible, 0, sizeof visible);
    vm_next_token();
    if (vm_tok.kind == TK_EOF) {
        return;
    }
    while (vm_tok.kind != TK_EOF) {
        parse_function();
    }
}

/* Every function that is called must be defined somewhere. */
void vm_link_program(void)
{
    for (int i = 0; i < vm_prog.func_count; i++) {
        if (vm_prog.funcs[i].used && vm_prog.funcs[i].body < 0) {
            vm_fail_in(vm_prog.funcs[i].use_file, vm_prog.funcs[i].use_line, vm_prog.funcs[i].use_col,
                    "referência indefinida para '%s' (declarada, mas nenhum arquivo a define)", vm_prog.funcs[i].name);
        }
    }
}
