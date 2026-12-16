#include "vm/vm.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* --- errors ------------------------------------------------------------------ */

static jmp_buf escape;
static VmDiag diag_state;

#if defined(_MSC_VER)
#  define RATOS_NORETURN __declspec(noreturn)
#else
#  define RATOS_NORETURN _Noreturn
#endif

static RATOS_NORETURN void fail_at(int line, int col, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(diag_state.msg, sizeof diag_state.msg, fmt, ap);
    va_end(ap);
    diag_state.line = line;
    diag_state.col = col;
    longjmp(escape, 1);
}

/* --- lexer ------------------------------------------------------------------- */

typedef enum { TK_EOF, TK_IDENT, TK_NUM, TK_STR, TK_PUNCT } TokKind;

typedef struct {
    TokKind kind;
    int line;
    int col;
    char text[32];  /* identifier, number digits or punctuation */
    int32_t num;
    char str[256];  /* decoded string literal */
} Token;

static const char *src;
static size_t lex_pos;
static int lex_line;
static int lex_col;
static Token tok;

static int peek_char(void)
{
    return (unsigned char)src[lex_pos];
}

static int take_char(void)
{
    int c = peek_char();
    if (c == 0) {
        return 0;
    }
    lex_pos++;
    if (c == '\n') {
        lex_line++;
        lex_col = 1;
    } else {
        lex_col++;
    }
    return c;
}

static bool is_alpha(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool is_digit(int c)
{
    return c >= '0' && c <= '9';
}

static void skip_space(void)
{
    for (;;) {
        int c = peek_char();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            take_char();
        } else if (c == '#') {
            /* preprocessor line: accepted and ignored */
            while (peek_char() != '\n' && peek_char() != 0) {
                take_char();
            }
        } else if (c == '/' && src[lex_pos + 1] == '/') {
            while (peek_char() != '\n' && peek_char() != 0) {
                take_char();
            }
        } else if (c == '/' && src[lex_pos + 1] == '*') {
            int line = lex_line;
            int col = lex_col;
            take_char();
            take_char();
            for (;;) {
                if (peek_char() == 0) {
                    fail_at(line, col, "comentário /* sem fechamento");
                }
                if (peek_char() == '*' && src[lex_pos + 1] == '/') {
                    take_char();
                    take_char();
                    break;
                }
                take_char();
            }
        } else {
            return;
        }
    }
}

static void lex_string(void)
{
    take_char(); /* opening quote */
    size_t n = 0;
    for (;;) {
        int c = peek_char();
        if (c == 0 || c == '\n') {
            fail_at(tok.line, tok.col, "string sem fechamento: falta o \" final");
        }
        take_char();
        if (c == '"') {
            break;
        }
        if (c == '\\') {
            int e = take_char();
            switch (e) {
            case 'n': c = '\n'; break;
            case 't': c = '\t'; break;
            case 'r': c = '\r'; break;
            case '\\': c = '\\'; break;
            case '"': c = '"'; break;
            default:
                fail_at(lex_line, lex_col - 1, "sequência de escape desconhecida: \\%c", e ? e : '?');
            }
        }
        if (n + 1 >= sizeof tok.str) {
            fail_at(tok.line, tok.col, "string longa demais (limite de %d bytes)", (int)sizeof tok.str - 1);
        }
        tok.str[n++] = (char)c;
    }
    tok.str[n] = 0;
    tok.kind = TK_STR;
}

static void next_token(void)
{
    skip_space();
    tok.line = lex_line;
    tok.col = lex_col;
    tok.text[0] = 0;
    tok.str[0] = 0;
    int c = peek_char();
    if (c == 0) {
        tok.kind = TK_EOF;
        return;
    }
    if (is_alpha(c)) {
        size_t n = 0;
        while (is_alpha(peek_char()) || is_digit(peek_char())) {
            if (n + 1 >= sizeof tok.text) {
                fail_at(tok.line, tok.col, "nome longo demais");
            }
            tok.text[n++] = (char)take_char();
        }
        tok.text[n] = 0;
        tok.kind = TK_IDENT;
        return;
    }
    if (is_digit(c)) {
        int64_t v = 0;
        while (is_digit(peek_char())) {
            v = v * 10 + (take_char() - '0');
            if (v > 2147483647LL) {
                fail_at(tok.line, tok.col, "número grande demais para um int de 32 bits");
            }
        }
        snprintf(tok.text, sizeof tok.text, "%lld", (long long)v);
        tok.num = (int32_t)v;
        tok.kind = TK_NUM;
        return;
    }
    if (c == '"') {
        lex_string();
        return;
    }

    static const char *two[] = {"==", "!=", "<=", ">=", "&&", "||"};
    for (size_t i = 0; i < sizeof two / sizeof two[0]; i++) {
        if (src[lex_pos] == two[i][0] && src[lex_pos + 1] == two[i][1]) {
            take_char();
            take_char();
            memcpy(tok.text, two[i], 3);
            tok.kind = TK_PUNCT;
            return;
        }
    }
    if (strchr("(){};,=+-*/%<>!", c) != NULL) {
        take_char();
        tok.text[0] = (char)c;
        tok.text[1] = 0;
        tok.kind = TK_PUNCT;
        return;
    }
    fail_at(tok.line, tok.col, "caractere desconhecido '%c'", c);
}

/* --- parser and tree --------------------------------------------------------- */

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_LT, OP_GT, OP_LE, OP_GE, OP_EQ, OP_NE, OP_AND, OP_OR,
} BinOp;

typedef enum {
    N_NUM, N_VAR, N_BIN, N_NEG, N_NOT,
    S_DECL, S_ASSIGN, S_PRINTF, S_IF, S_WHILE, S_FOR, S_BLOCK, S_RETURN,
} NodeKind;

typedef struct {
    NodeKind kind;
    int line;
    int col;
    int op;             /* N_BIN */
    int32_t value;      /* N_NUM */
    int slot;           /* N_VAR, S_DECL, S_ASSIGN */
    int a, b, c, d;     /* children; -1 when absent */
    int next;           /* next statement, or next printf argument; -1 at the end */
    int argc;           /* S_PRINTF: number of arguments */
    char fmt[256];      /* S_PRINTF: format string */
    char name[VM_NAME_BYTES]; /* S_DECL: variable name */
} Node;

static Node nodes[VM_MAX_NODES];
static int node_count;

typedef struct {
    char name[32];
    int depth;
    int slot;
    int line;
    int col;
    bool read;       /* used in an expression */
    bool assigned;   /* has a value, from its initializer or an assignment */
} VarEntry;

/* Warnings are gathered while compiling and never stop the program. */
static VmDiag warnings[VM_MAX_WARNINGS];
static int warning_count;

static void add_warning(int line, int col, const char *fmt, ...)
{
    if (warning_count >= VM_MAX_WARNINGS) {
        return;
    }
    VmDiag *w = &warnings[warning_count++];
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
static int main_block;

static int new_node(NodeKind kind, int line, int col)
{
    if (node_count == VM_MAX_NODES) {
        fail_at(line, col, "programa grande demais para a RatVM (limite de %d construções)", VM_MAX_NODES);
    }
    Node *n = &nodes[node_count];
    memset(n, 0, sizeof *n);
    n->kind = kind;
    n->line = line;
    n->col = col;
    n->a = n->b = n->c = n->d = -1;
    n->next = -1;
    return node_count++;
}

static bool is_punct(const char *s)
{
    return tok.kind == TK_PUNCT && strcmp(tok.text, s) == 0;
}

static bool is_word(const char *s)
{
    return tok.kind == TK_IDENT && strcmp(tok.text, s) == 0;
}

static const char *tok_desc(void)
{
    static char buf[48];
    switch (tok.kind) {
    case TK_EOF:
        return "fim do arquivo";
    case TK_STR:
        return "string";
    default:
        snprintf(buf, sizeof buf, "%s", tok.text);
        return buf;
    }
}

static void expect_punct(const char *s)
{
    if (!is_punct(s)) {
        fail_at(tok.line, tok.col, "esperado '%s' antes de '%s'", s, tok_desc());
    }
    next_token();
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

static int parse_primary(void)
{
    if (tok.kind == TK_NUM) {
        int n = new_node(N_NUM, tok.line, tok.col);
        nodes[n].value = tok.num;
        next_token();
        return n;
    }
    if (tok.kind == TK_IDENT) {
        int idx = lookup_var(tok.text);
        if (idx < 0) {
            fail_at(tok.line, tok.col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", tok.text, tok.text);
        }
        if (!vars[idx].assigned) {
            add_warning(tok.line, tok.col, "'%s' pode não ter sido inicializada", vars[idx].name);
            vars[idx].assigned = true; /* warn once per variable */
        }
        vars[idx].read = true;
        int n = new_node(N_VAR, tok.line, tok.col);
        nodes[n].slot = vars[idx].slot;
        next_token();
        return n;
    }
    if (is_punct("(")) {
        next_token();
        int e = parse_expr();
        expect_punct(")");
        return e;
    }
    fail_at(tok.line, tok.col, "esperava uma expressão antes de '%s'", tok_desc());
}

static int parse_unary(void)
{
    if (is_punct("-") || is_punct("!")) {
        int kind = is_punct("-") ? N_NEG : N_NOT;
        int line = tok.line;
        int col = tok.col;
        next_token();
        int n = new_node((NodeKind)kind, line, col);
        nodes[n].a = parse_unary();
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
        int line = tok.line;
        int col = tok.col;
        next_token();
        int n = new_node(N_BIN, line, col);
        nodes[n].op = op;
        nodes[n].a = left;
        nodes[n].b = parse_binary_level(level + 1);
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
        fail_at(line, col, "especificador de formato não suportado: '%%%c' (a RatVM v0 conhece %%d e %%%%)", *p ? *p : '?');
    }
    return specs;
}

static int parse_statement(void);

static int parse_block(void)
{
    int line = tok.line;
    int col = tok.col;
    expect_punct("{");
    int block = new_node(S_BLOCK, line, col);
    scope_enter();
    int last = -1;
    while (!is_punct("}")) {
        if (tok.kind == TK_EOF) {
            fail_at(tok.line, tok.col, "bloco sem fechamento: falta '}'");
        }
        int s = parse_statement();
        if (last < 0) {
            nodes[block].b = s;
        } else {
            nodes[last].next = s;
        }
        last = s;
    }
    scope_exit();
    next_token();
    return block;
}

static void copy_name(char *dst, const char *src_name)
{
    size_t len = strlen(src_name);
    if (len >= VM_NAME_BYTES) {
        len = VM_NAME_BYTES - 1;
    }
    memcpy(dst, src_name, len);
    dst[len] = 0;
}

/* A declaration, without its ';'. The variable is visible only after
 * its initializer, as in C. */
static int parse_decl(void)
{
    int line = tok.line;
    int col = tok.col;
    next_token(); /* 'int' */
    if (tok.kind != TK_IDENT) {
        fail_at(tok.line, tok.col, "esperado um nome de variável antes de '%s'", tok_desc());
    }
    char name[32];
    snprintf(name, sizeof name, "%s", tok.text);
    int name_line = tok.line;
    int name_col = tok.col;
    next_token();
    int init = -1;
    if (is_punct("=")) {
        next_token();
        init = parse_expr();
    }
    for (int i = var_count - 1; i >= 0 && vars[i].depth == scope_depth; i--) {
        if (strcmp(vars[i].name, name) == 0) {
            fail_at(name_line, name_col, "redeclaração de '%s' no mesmo escopo", name);
        }
    }
    if (var_count == VM_MAX_VARS) {
        fail_at(name_line, name_col, "variáveis demais (limite de %d)", VM_MAX_VARS);
    }
    int slot = slot_count++;
    snprintf(vars[var_count].name, sizeof vars[var_count].name, "%s", name);
    vars[var_count].depth = scope_depth;
    vars[var_count].slot = slot;
    vars[var_count].line = name_line;
    vars[var_count].col = name_col;
    vars[var_count].read = false;
    vars[var_count].assigned = init >= 0;
    var_count++;
    int n = new_node(S_DECL, line, col);
    nodes[n].slot = slot;
    nodes[n].a = init;
    copy_name(nodes[n].name, name);
    return n;
}

/* An assignment 'name = expr', without its ';'. */
static int parse_assign(void)
{
    if (tok.kind != TK_IDENT) {
        fail_at(tok.line, tok.col, "esperava uma atribuição antes de '%s'", tok_desc());
    }
    int idx = lookup_var(tok.text);
    if (idx < 0) {
        fail_at(tok.line, tok.col, "'%s' não foi declarado neste escopo", tok.text);
    }
    int line = tok.line;
    int col = tok.col;
    int slot = vars[idx].slot;
    next_token();
    if (!is_punct("=")) {
        fail_at(line, col, "expressão sem efeito: o resultado de '%s' nunca é usado", vars[idx].name);
    }
    next_token();
    int n = new_node(S_ASSIGN, line, col);
    nodes[n].slot = slot;
    nodes[n].a = parse_expr();
    vars[idx].assigned = true;
    return n;
}

static int parse_statement(void)
{
    int line = tok.line;
    int col = tok.col;

    if (is_punct("{")) {
        return parse_block();
    }
    if (is_word("int")) {
        int d = parse_decl();
        expect_punct(";");
        return d;
    }
    if (is_word("printf")) {
        next_token();
        expect_punct("(");
        if (tok.kind != TK_STR) {
            fail_at(tok.line, tok.col, "printf espera um texto entre aspas como primeiro argumento");
        }
        int n = new_node(S_PRINTF, line, col);
        snprintf(nodes[n].fmt, sizeof nodes[n].fmt, "%s", tok.str);
        int specs = check_format(tok.str, tok.line, tok.col);
        next_token();
        int last = -1;
        int argc = 0;
        while (is_punct(",")) {
            next_token();
            int e = parse_expr();
            if (last < 0) {
                nodes[n].b = e;
            } else {
                nodes[last].next = e;
            }
            last = e;
            argc++;
        }
        if (argc != specs) {
            fail_at(line, col, "printf tem %d especificador(es) %%d e %d argumento(s)", specs, argc);
        }
        nodes[n].argc = argc;
        expect_punct(")");
        expect_punct(";");
        return n;
    }
    if (is_word("if")) {
        next_token();
        expect_punct("(");
        int n = new_node(S_IF, line, col);
        nodes[n].a = parse_expr();
        expect_punct(")");
        nodes[n].b = parse_statement();
        if (is_word("else")) {
            next_token();
            nodes[n].c = parse_statement();
        }
        return n;
    }
    if (is_word("while")) {
        next_token();
        expect_punct("(");
        int n = new_node(S_WHILE, line, col);
        nodes[n].a = parse_expr();
        expect_punct(")");
        nodes[n].b = parse_statement();
        return n;
    }
    if (is_word("for")) {
        next_token();
        expect_punct("(");
        scope_enter();
        int n = new_node(S_FOR, line, col);
        if (is_word("int")) {
            nodes[n].a = parse_decl();
        } else if (!is_punct(";")) {
            nodes[n].a = parse_assign();
        }
        expect_punct(";");
        if (!is_punct(";")) {
            nodes[n].b = parse_expr();
        }
        expect_punct(";");
        if (!is_punct(")")) {
            nodes[n].c = parse_assign();
        }
        expect_punct(")");
        nodes[n].d = parse_statement();
        scope_exit();
        return n;
    }
    if (is_word("return")) {
        next_token();
        int n = new_node(S_RETURN, line, col);
        if (!is_punct(";")) {
            nodes[n].a = parse_expr();
        }
        expect_punct(";");
        return n;
    }
    if (tok.kind == TK_IDENT) {
        int s = parse_assign();
        expect_punct(";");
        return s;
    }
    fail_at(tok.line, tok.col, "instrução não reconhecida antes de '%s'", tok_desc());
}

static void parse_program(void)
{
    if (!is_word("int")) {
        fail_at(tok.line, tok.col, "o programa precisa começar com 'int main(void)'");
    }
    next_token();
    if (!is_word("main")) {
        fail_at(tok.line, tok.col, "esperado 'main' depois de 'int'");
    }
    next_token();
    expect_punct("(");
    if (is_word("void")) {
        next_token();
    }
    expect_punct(")");
    main_block = parse_block();
    if (tok.kind != TK_EOF) {
        fail_at(tok.line, tok.col, "código depois do fim de main: '%s'", tok_desc());
    }
}

/* --- interpreter ------------------------------------------------------------- */

static int32_t slots[VM_MAX_VARS];
static int steps;
static bool returning;
static int32_t return_value;
static char out_buf[VM_OUTPUT_BYTES];
static size_t out_len;

static int32_t wrap32(int64_t v)
{
    return (int32_t)(uint32_t)(uint64_t)v;
}

static void out_append(const char *s, const Node *at)
{
    size_t n = strlen(s);
    if (out_len + n >= sizeof out_buf) {
        fail_at(at->line, at->col, "a saída passou de %d bytes", (int)sizeof out_buf - 1);
    }
    memcpy(out_buf + out_len, s, n);
    out_len += n;
    out_buf[out_len] = 0;
}

/* The variables alive while the program runs: declared, and their block
 * has not ended yet. Blocks restore this count when they finish. */
static int live_slots[VM_MAX_VARS];
static char live_names[VM_MAX_VARS][VM_NAME_BYTES];
static int live_count;

static VmSnapshot trace[VM_TRACE_STEPS];
static int trace_count;
static bool trace_truncated;

static void record_snapshot(int line)
{
    if (trace_count >= VM_TRACE_STEPS) {
        trace_truncated = true;
        return;
    }
    VmSnapshot *snap = &trace[trace_count++];
    snap->line = line;
    snap->var_count = 0;
    for (int i = 0; i < live_count && i < VM_TRACE_VARS; i++) {
        copy_name(snap->names[i], live_names[i]);
        snap->values[i] = slots[live_slots[i]];
        snap->var_count++;
    }
}

static void tick(const Node *n)
{
    record_snapshot(n->line);
    if (++steps > VM_STEP_LIMIT) {
        fail_at(n->line, n->col, "o programa passou de %d passos sem terminar (loop infinito?)", VM_STEP_LIMIT);
    }
}

static int32_t eval(int idx);
static void exec(int idx);

static int32_t eval_binary(const Node *n)
{
    if (n->op == OP_AND) {
        return eval(n->a) != 0 && eval(n->b) != 0;
    }
    if (n->op == OP_OR) {
        return eval(n->a) != 0 || eval(n->b) != 0;
    }
    int64_t x = eval(n->a);
    int64_t y = eval(n->b);
    switch ((BinOp)n->op) {
    case OP_ADD: return wrap32(x + y);
    case OP_SUB: return wrap32(x - y);
    case OP_MUL: return wrap32(x * y);
    case OP_DIV:
    case OP_MOD:
        if (y == 0) {
            fail_at(n->line, n->col, "divisão por zero: o divisor é 0 neste ponto");
        }
        return wrap32(n->op == OP_DIV ? x / y : x % y);
    case OP_LT: return x < y;
    case OP_GT: return x > y;
    case OP_LE: return x <= y;
    case OP_GE: return x >= y;
    case OP_EQ: return x == y;
    case OP_NE: return x != y;
    default: return 0;
    }
}

static int32_t eval(int idx)
{
    const Node *n = &nodes[idx];
    switch (n->kind) {
    case N_NUM: return n->value;
    case N_VAR: return slots[n->slot];
    case N_NEG: return wrap32(-(int64_t)eval(n->a));
    case N_NOT: return eval(n->a) == 0;
    case N_BIN: return eval_binary(n);
    default: return 0;
    }
}

static void exec_printf(const Node *n)
{
    int arg = n->b;
    for (const char *p = n->fmt; *p != 0; p++) {
        if (*p != '%') {
            char one[2] = {*p, 0};
            out_append(one, n);
            continue;
        }
        p++;
        if (*p == '%') {
            out_append("%", n);
            continue;
        }
        /* 'd': the parser guaranteed one argument per specifier */
        char num[16];
        snprintf(num, sizeof num, "%d", (int)eval(arg));
        out_append(num, n);
        arg = nodes[arg].next;
    }
}

static void exec(int idx)
{
    if (idx < 0 || returning) {
        return;
    }
    const Node *n = &nodes[idx];
    tick(n);
    switch (n->kind) {
    case S_DECL:
        slots[n->slot] = n->a >= 0 ? eval(n->a) : 0;
        if (live_count < VM_MAX_VARS) {
            live_slots[live_count] = n->slot;
            copy_name(live_names[live_count], n->name);
            live_count++;
        }
        break;
    case S_ASSIGN:
        slots[n->slot] = eval(n->a);
        break;
    case S_PRINTF:
        exec_printf(n);
        break;
    case S_IF:
        if (eval(n->a) != 0) {
            exec(n->b);
        } else if (n->c >= 0) {
            exec(n->c);
        }
        break;
    case S_WHILE:
        while (!returning && eval(n->a) != 0) {
            exec(n->b);
        }
        break;
    case S_FOR:
        if (n->a >= 0) {
            exec(n->a);
        }
        while (!returning && (n->b < 0 || eval(n->b) != 0)) {
            exec(n->d);
            if (n->c >= 0) {
                exec(n->c);
            }
        }
        break;
    case S_BLOCK: {
        int alive = live_count;
        for (int s = n->b; s >= 0 && !returning; s = nodes[s].next) {
            exec(s);
        }
        live_count = alive;
        break;
    }
    case S_RETURN:
        return_value = n->a >= 0 ? eval(n->a) : 0;
        returning = true;
        break;
    default:
        break;
    }
}

/* --- entry point ------------------------------------------------------------- */

static void reset_state(void)
{
    node_count = 0;
    var_count = 0;
    scope_depth = 0;
    slot_count = 0;
    main_block = -1;
    memset(slots, 0, sizeof slots);
    steps = 0;
    live_count = 0;
    warning_count = 0;
    trace_count = 0;
    trace_truncated = false;
    returning = false;
    return_value = 0;
    out_len = 0;
    out_buf[0] = 0;
    lex_pos = 0;
    lex_line = 1;
    lex_col = 1;
    tok.kind = TK_EOF;
}

static void finish(VmResult *out, bool ok)
{
    out->ok = ok;
    out->steps = steps;
    out->warning_count = warning_count;
    memcpy(out->warnings, warnings, sizeof(VmDiag) * (size_t)warning_count);
    out->trace_count = trace_count;
    out->trace_truncated = trace_truncated;
    memcpy(out->trace, trace, sizeof(VmSnapshot) * (size_t)trace_count);
    snprintf(out->output, sizeof out->output, "%s", out_buf);
    if (ok) {
        out->exit_code = return_value;
    } else {
        out->diag = diag_state;
    }
}

void vm_run(const char *source, VmResult *out)
{
    memset(out, 0, sizeof *out);
    reset_state();
    src = source;
    if (setjmp(escape) != 0) {
        finish(out, false);
        return;
    }
    next_token();
    parse_program();
    exec(main_block);
    finish(out, true);
}

void vm_format_warning(const VmDiag *d, const char *filename, char *out, size_t size)
{
    snprintf(out, size, "%s:%d:%d: aviso: %s", filename, d->line, d->col, d->msg);
}

void vm_format_diag(const VmDiag *d, const char *filename, char *out, size_t size)
{
    snprintf(out, size, "%s:%d:%d: erro: %s", filename, d->line, d->col, d->msg);
}
