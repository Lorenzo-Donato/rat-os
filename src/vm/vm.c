#include "vm/vm.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* One program at a time lives in the fixed arrays below: the tree, the
 * function table and the file names. Nothing here grows at run time, so
 * a program can fail but cannot take memory from the game. */

/* --- errors ------------------------------------------------------------------ */

static jmp_buf escape;
static VmDiag diag_state;

#if defined(_MSC_VER)
#  define RATOS_NORETURN __declspec(noreturn)
#else
#  define RATOS_NORETURN _Noreturn
#endif

static char file_names[VM_MAX_FILES][VM_FILE_BYTES];
static const char *file_texts[VM_MAX_FILES];
static int file_count;

static RATOS_NORETURN void vfail_in(int file, int line, int col, const char *fmt, va_list ap)
{
    vsnprintf(diag_state.msg, sizeof diag_state.msg, fmt, ap);
    snprintf(diag_state.file, sizeof diag_state.file, "%s",
             file >= 0 && file < file_count ? file_names[file] : "");
    diag_state.line = line;
    diag_state.col = col;
    longjmp(escape, 1);
}

static RATOS_NORETURN void fail_in(int file, int line, int col, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfail_in(file, line, col, fmt, ap);
}

/* --- lexer ------------------------------------------------------------------- */

typedef enum { TK_EOF, TK_IDENT, TK_NUM, TK_STR, TK_PUNCT } TokKind;

typedef struct {
    TokKind kind;
    int file;
    int line;
    int col;
    char text[32];  /* identifier, number digits or punctuation */
    int32_t num;
    char str[256];  /* decoded string literal */
} Token;

typedef struct {
    const char *src;
    size_t pos;
    int line;
    int col;
    int file;
} LexFrame;

static const char *src;
static size_t lex_pos;
static int lex_line;
static int lex_col;
static int lex_file;
static LexFrame lex_stack[VM_INCLUDE_DEPTH];
static int lex_depth;
static Token tok;

/* Parser errors point at the current token. */
static RATOS_NORETURN void fail_at(int line, int col, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfail_in(tok.file, line, col, fmt, ap);
}

static void lex_start(int file)
{
    src = file_texts[file];
    lex_pos = 0;
    lex_line = 1;
    lex_col = 1;
    lex_file = file;
    lex_depth = 0;
}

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

static bool ends_with(const char *s, const char *suffix)
{
    size_t n = strlen(s);
    size_t m = strlen(suffix);
    return n >= m && strcmp(s + n - m, suffix) == 0;
}

static int find_file(const char *name)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(file_names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

/* '#include "name"': looks next to the including file, then in include/,
 * then at the root of the project. Only project files can be included. */
static void push_include(const char *name, int line, int col)
{
    if (name[0] == 0 || name[0] == '/' || strchr(name, '\\') != NULL || strstr(name, "..") != NULL) {
        fail_in(lex_file, line, col, "#include \"%s\": use um caminho dentro do projeto", name);
    }
    char candidate[VM_FILE_BYTES * 2];
    int found = -1;
    const char *here = file_names[lex_file];
    const char *slash = strrchr(here, '/');
    if (slash != NULL) {
        snprintf(candidate, sizeof candidate, "%.*s/%s", (int)(slash - here), here, name);
        found = find_file(candidate);
    }
    if (found < 0) {
        snprintf(candidate, sizeof candidate, "include/%s", name);
        found = find_file(candidate);
    }
    if (found < 0) {
        found = find_file(name);
    }
    if (found < 0) {
        fail_in(lex_file, line, col, "%s: arquivo não encontrado no projeto", name);
    }
    if (lex_depth == VM_INCLUDE_DEPTH) {
        fail_in(lex_file, line, col, "#include aninhado demais (um arquivo inclui a si mesmo?)");
    }
    LexFrame *f = &lex_stack[lex_depth++];
    f->src = src;
    f->pos = lex_pos;
    f->line = lex_line;
    f->col = lex_col;
    f->file = lex_file;
    src = file_texts[found];
    lex_pos = 0;
    lex_line = 1;
    lex_col = 1;
    lex_file = found;
}

static void pop_include(void)
{
    LexFrame *f = &lex_stack[--lex_depth];
    src = f->src;
    lex_pos = f->pos;
    lex_line = f->line;
    lex_col = f->col;
    lex_file = f->file;
}

/* A line starting with '#'. Only '#include "file"' does something. */
static void preprocessor_line(void)
{
    int line = lex_line;
    int col = lex_col;
    char text[160];
    size_t n = 0;
    while (peek_char() != '\n' && peek_char() != 0) {
        int c = take_char();
        if (n + 1 < sizeof text) {
            text[n++] = (char)c;
        }
    }
    text[n] = 0;
    const char *p = text + 1;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (strncmp(p, "include", 7) != 0) {
        return;
    }
    p += 7;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != '"') {
        return; /* <stdio.h> and friends: the RatVM already knows printf */
    }
    const char *end = strchr(p + 1, '"');
    if (end == NULL) {
        fail_in(lex_file, line, col, "#include sem o \" final");
    }
    char name[VM_FILE_BYTES];
    snprintf(name, sizeof name, "%.*s", (int)(end - p - 1), p + 1);
    push_include(name, line, col);
}

static void skip_space(void)
{
    for (;;) {
        int c = peek_char();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            take_char();
        } else if (c == 0 && lex_depth > 0) {
            pop_include();
        } else if (c == '#') {
            preprocessor_line();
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
                    fail_in(lex_file, line, col, "comentário /* sem fechamento");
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
    tok.file = lex_file;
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
    N_NUM, N_VAR, N_BIN, N_NEG, N_NOT, N_CALL,
    S_DECL, S_ASSIGN, S_PRINTF, S_IF, S_WHILE, S_FOR, S_BLOCK, S_RETURN, S_CALL,
} NodeKind;

typedef struct {
    NodeKind kind;
    int file;
    int line;
    int col;
    int op;             /* N_BIN; N_CALL: 1 for a host function */
    int32_t value;      /* N_NUM; N_CALL: function index */
    int slot;           /* N_VAR, S_DECL, S_ASSIGN */
    int a, b, c, d;     /* children; -1 when absent */
    int next;           /* next statement, or next argument; -1 at the end */
    int argc;           /* S_PRINTF, N_CALL: number of arguments */
    char fmt[256];      /* S_PRINTF: format string */
    char name[VM_NAME_BYTES]; /* S_DECL: variable name */
} Node;

static Node nodes[VM_MAX_NODES];
static int node_count;

typedef struct {
    char name[VM_NAME_BYTES];
    bool returns_void;
    int param_count;
    char params[VM_MAX_PARAMS][VM_NAME_BYTES];
    int body;          /* block node, or -1 while only declared */
    int slot_count;
    int file, line, col;          /* where it was defined (or declared) */
    bool used;
    int use_file, use_line, use_col; /* first call, for "undefined reference" */
} FuncEntry;

static FuncEntry funcs[VM_MAX_FUNCS];
static int func_count;
static bool visible[VM_MAX_FUNCS];   /* declared in the current translation unit */
static int cur_func;
static const VmHost *host;

typedef struct {
    char name[VM_NAME_BYTES];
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
    snprintf(w->file, sizeof w->file, "%s", file_names[tok.file]);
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

static void copy_name(char *dst, const char *src_name)
{
    size_t len = strlen(src_name);
    if (len >= VM_NAME_BYTES) {
        len = VM_NAME_BYTES - 1;
    }
    memcpy(dst, src_name, len);
    dst[len] = 0;
}

static int new_node(NodeKind kind, int line, int col)
{
    if (node_count == VM_MAX_NODES) {
        fail_at(line, col, "programa grande demais para a RatVM (limite de %d construções)", VM_MAX_NODES);
    }
    Node *n = &nodes[node_count];
    memset(n, 0, sizeof *n);
    n->kind = kind;
    n->file = tok.file;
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

static int lookup_func(const char *name)
{
    for (int i = 0; i < func_count; i++) {
        if (strcmp(funcs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int lookup_host_func(const char *name)
{
    if (host == NULL) {
        return -1;
    }
    for (int i = 0; i < host->func_count; i++) {
        if (strcmp(host->funcs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int lookup_host_const(const char *name)
{
    if (host == NULL) {
        return -1;
    }
    for (int i = 0; i < host->const_count; i++) {
        if (strcmp(host->consts[i].name, name) == 0) {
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
        user = lookup_func(name);
        if (user >= 0 && !visible[user]) {
            user = -1;
        }
    }
    int hosted = user < 0 ? lookup_host_func(name) : -1;
    if (user < 0 && hosted < 0) {
        if (lookup_var(name) >= 0) {
            fail_at(line, col, "'%s' é uma variável, não uma função", name);
        }
        fail_at(line, col, "a função '%s' não foi declarada (falta um protótipo ou um #include?)", name);
    }
    int expected = user >= 0 ? funcs[user].param_count : host->funcs[hosted].argc;
    bool is_void = user >= 0 ? funcs[user].returns_void : host->funcs[hosted].returns_void;
    if (want_value && is_void) {
        fail_at(line, col, "'%s' é void e não devolve valor para usar numa expressão", name);
    }
    expect_punct("(");
    int n = new_node(N_CALL, line, col);
    nodes[n].op = hosted >= 0 ? 1 : 0;
    nodes[n].value = hosted >= 0 ? hosted : user;
    int last = -1;
    int argc = 0;
    if (!is_punct(")")) {
        for (;;) {
            int e = parse_expr();
            if (last < 0) {
                nodes[n].b = e;
            } else {
                nodes[last].next = e;
            }
            last = e;
            argc++;
            if (!is_punct(",")) {
                break;
            }
            next_token();
        }
    }
    expect_punct(")");
    if (argc != expected) {
        fail_at(line, col, "'%s' espera %d argumento(s) e recebeu %d", name, expected, argc);
    }
    nodes[n].argc = argc;
    if (user >= 0 && !funcs[user].used) {
        funcs[user].used = true;
        funcs[user].use_file = tok.file;
        funcs[user].use_line = line;
        funcs[user].use_col = col;
    }
    return n;
}

static int parse_primary(void)
{
    if (tok.kind == TK_NUM) {
        int n = new_node(N_NUM, tok.line, tok.col);
        nodes[n].value = tok.num;
        next_token();
        return n;
    }
    if (tok.kind == TK_IDENT) {
        char name[32];
        snprintf(name, sizeof name, "%s", tok.text);
        int line = tok.line;
        int col = tok.col;
        next_token();
        int idx = lookup_var(name);
        if (idx < 0 && is_punct("(")) {
            return parse_call(name, line, col, true);
        }
        if (idx < 0) {
            int k = lookup_host_const(name);
            if (k >= 0) {
                int n = new_node(N_NUM, line, col);
                nodes[n].value = host->consts[k].value;
                return n;
            }
            fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
        }
        if (is_punct("(")) {
            fail_at(line, col, "'%s' é uma variável, não uma função", name);
        }
        if (!vars[idx].assigned) {
            add_warning(line, col, "'%s' pode não ter sido inicializada", vars[idx].name);
            vars[idx].assigned = true; /* warn once per variable */
        }
        vars[idx].read = true;
        int n = new_node(N_VAR, line, col);
        nodes[n].slot = vars[idx].slot;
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
        fail_at(line, col, "especificador de formato não suportado: '%%%c' (a RatVM conhece %%d e %%%%)", *p ? *p : '?');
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

static int declare_var(const char *name, int line, int col, bool assigned)
{
    for (int i = var_count - 1; i >= 0 && vars[i].depth == scope_depth; i--) {
        if (strcmp(vars[i].name, name) == 0) {
            fail_at(line, col, "redeclaração de '%s' no mesmo escopo", name);
        }
    }
    if (var_count == VM_MAX_VARS || slot_count == VM_MAX_VARS) {
        fail_at(line, col, "variáveis demais numa função (limite de %d)", VM_MAX_VARS);
    }
    int slot = slot_count++;
    copy_name(vars[var_count].name, name);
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
    int slot = declare_var(name, name_line, name_col, init >= 0);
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

static bool names_function(const char *name)
{
    int f = lookup_func(name);
    return (f >= 0 && visible[f]) || lookup_host_func(name) >= 0;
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
            if (funcs[cur_func].returns_void) {
                fail_at(line, col, "'return' com valor numa função void");
            }
            nodes[n].a = parse_expr();
        }
        expect_punct(";");
        return n;
    }
    if (tok.kind == TK_IDENT && lookup_var(tok.text) < 0 &&
        (names_function(tok.text) || lookup_host_const(tok.text) < 0)) {
        /* a call used as a statement: 'move(NORTH);' */
        char name[32];
        snprintf(name, sizeof name, "%s", tok.text);
        next_token();
        if (tok.kind == TK_IDENT) {
            fail_at(line, col, "tipo desconhecido '%s': a RatVM conhece só int", name);
        }
        if (!is_punct("(")) {
            fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
        }
        int call = parse_call(name, line, col, false);
        expect_punct(";");
        int n = new_node(S_CALL, line, col);
        nodes[n].a = call;
        return n;
    }
    if (tok.kind == TK_IDENT) {
        int s = parse_assign();
        expect_punct(";");
        return s;
    }
    fail_at(tok.line, tok.col, "instrução não reconhecida antes de '%s'", tok_desc());
}

/* "(void)", "()" or "(int a, int b)". */
static int parse_params(char params[][VM_NAME_BYTES], int *lines, int *cols)
{
    expect_punct("(");
    int count = 0;
    if (is_word("void")) {
        next_token();
        expect_punct(")");
        return 0;
    }
    if (is_punct(")")) {
        next_token();
        return 0;
    }
    for (;;) {
        if (!is_word("int")) {
            fail_at(tok.line, tok.col, "parâmetros são 'int nome' (encontrei '%s')", tok_desc());
        }
        next_token();
        if (tok.kind != TK_IDENT) {
            fail_at(tok.line, tok.col, "esperado o nome do parâmetro antes de '%s'", tok_desc());
        }
        if (count == VM_MAX_PARAMS) {
            fail_at(tok.line, tok.col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
        }
        copy_name(params[count], tok.text);
        lines[count] = tok.line;
        cols[count] = tok.col;
        count++;
        next_token();
        if (!is_punct(",")) {
            break;
        }
        next_token();
    }
    expect_punct(")");
    return count;
}

/* A prototype or a definition at the top of a file. */
static void parse_function(void)
{
    if (!is_word("int") && !is_word("void")) {
        fail_at(tok.line, tok.col, "esperava uma função, como 'int main(void) { ... }', antes de '%s'", tok_desc());
    }
    bool returns_void = is_word("void");
    next_token();
    if (tok.kind != TK_IDENT) {
        fail_at(tok.line, tok.col, "esperado o nome da função antes de '%s'", tok_desc());
    }
    char name[32];
    snprintf(name, sizeof name, "%s", tok.text);
    int line = tok.line;
    int col = tok.col;
    next_token();
    if (!is_punct("(")) {
        fail_at(line, col, "variáveis globais ainda não existem na RatVM: declare '%s' dentro de uma função", name);
    }
    if (strcmp(name, "main") == 0 && returns_void) {
        fail_at(line, col, "o programa precisa começar com 'int main(void)': main devolve int");
    }
    if (lookup_host_func(name) >= 0) {
        fail_at(line, col, "'%s' já é uma função da API e não pode ser redefinida", name);
    }
    char params[VM_MAX_PARAMS][VM_NAME_BYTES];
    int plines[VM_MAX_PARAMS];
    int pcols[VM_MAX_PARAMS];
    int count = parse_params(params, plines, pcols);

    int f = lookup_func(name);
    if (f < 0) {
        if (func_count == VM_MAX_FUNCS) {
            fail_at(line, col, "funções demais (limite de %d)", VM_MAX_FUNCS);
        }
        f = func_count++;
        FuncEntry *e = &funcs[f];
        memset(e, 0, sizeof *e);
        copy_name(e->name, name);
        e->returns_void = returns_void;
        e->param_count = count;
        e->body = -1;
        e->file = tok.file;
        e->line = line;
        e->col = col;
    } else if (funcs[f].returns_void != returns_void || funcs[f].param_count != count) {
        fail_at(line, col, "tipos conflitantes para '%s' (declarada antes em %s:%d)",
                name, file_names[funcs[f].file], funcs[f].line);
    }
    visible[f] = true;

    if (is_punct(";")) {
        next_token();
        return;
    }
    if (funcs[f].body >= 0) {
        fail_at(line, col, "múltipla definição de '%s'; a primeira está em %s:%d",
                name, file_names[funcs[f].file], funcs[f].line);
    }
    FuncEntry *e = &funcs[f];
    for (int i = 0; i < count; i++) {
        copy_name(e->params[i], params[i]);
    }
    e->file = tok.file;
    e->line = line;
    e->col = col;
    cur_func = f;
    var_count = 0;
    scope_depth = 0;
    slot_count = 0;
    scope_enter();
    for (int i = 0; i < count; i++) {
        declare_var(params[i], plines[i], pcols[i], true);
        vars[var_count - 1].read = true; /* an unused parameter is not worth a warning */
    }
    e->body = parse_block();
    scope_exit();
    e->slot_count = slot_count;
}

static void parse_unit(int file)
{
    lex_start(file);
    memset(visible, 0, sizeof visible);
    next_token();
    if (tok.kind == TK_EOF) {
        return;
    }
    while (tok.kind != TK_EOF) {
        parse_function();
    }
}

/* --- interpreter ------------------------------------------------------------- */

static int32_t stack[VM_STACK_SLOTS];
static int stack_top;
static int frame;          /* base of the running function's slots */
static int call_depth;
static int steps;
static int step_limit;
static bool returning;
static int32_t return_value;
static char out_buf[VM_OUTPUT_BYTES];
static size_t out_len;
static const Node *host_call;  /* the call running a host function */

static RATOS_NORETURN void fail_node(const Node *n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfail_in(n->file, n->line, n->col, fmt, ap);
}

void vm_host_fail(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (host_call == NULL) {
        vfail_in(-1, 0, 0, fmt, ap);
    }
    vfail_in(host_call->file, host_call->line, host_call->col, fmt, ap);
}

int vm_host_line(void)
{
    return host_call != NULL ? host_call->line : 0;
}

static int32_t wrap32(int64_t v)
{
    return (int32_t)(uint32_t)(uint64_t)v;
}

static void out_append(const char *s, const Node *at)
{
    size_t n = strlen(s);
    if (out_len + n >= sizeof out_buf) {
        fail_node(at, "a saída passou de %d bytes", (int)sizeof out_buf - 1);
    }
    memcpy(out_buf + out_len, s, n);
    out_len += n;
    out_buf[out_len] = 0;
}

/* The variables alive while the program runs: declared, and their block
 * or function has not ended yet. Blocks and calls restore this count
 * when they finish. Slots are absolute indices into the stack. */
static int live_slots[VM_STACK_SLOTS];
static char live_names[VM_STACK_SLOTS][VM_NAME_BYTES];
static int live_count;

static VmSnapshot trace[VM_TRACE_STEPS];
static int trace_count;
static bool trace_truncated;

static void live_add(int slot, const char *name)
{
    if (live_count < VM_STACK_SLOTS) {
        live_slots[live_count] = slot;
        copy_name(live_names[live_count], name);
        live_count++;
    }
}

/* The innermost VM_TRACE_VARS variables, so a call shows its own. */
static void record_snapshot(int line)
{
    if (trace_count >= VM_TRACE_STEPS) {
        trace_truncated = true;
        return;
    }
    VmSnapshot *snap = &trace[trace_count++];
    snap->line = line;
    snap->var_count = 0;
    int first = live_count > VM_TRACE_VARS ? live_count - VM_TRACE_VARS : 0;
    for (int i = first; i < live_count; i++) {
        copy_name(snap->names[snap->var_count], live_names[i]);
        snap->values[snap->var_count] = stack[live_slots[i]];
        snap->var_count++;
    }
}

static void tick(const Node *n)
{
    record_snapshot(n->line);
    if (++steps > step_limit) {
        fail_node(n, "o programa passou de %d passos sem terminar (loop infinito?)", step_limit);
    }
}

static int32_t eval(int idx);
static void exec(int idx);

static int32_t call_function(int f, const int32_t *args, int argc, const Node *at)
{
    const FuncEntry *fn = &funcs[f];
    if (call_depth >= VM_CALL_DEPTH) {
        fail_node(at, "a pilha de chamadas estourou: mais de %d chamadas aninhadas (recursão sem fim?)", VM_CALL_DEPTH);
    }
    if (stack_top + fn->slot_count > VM_STACK_SLOTS) {
        fail_node(at, "a pilha de chamadas estourou: sem espaço para as variáveis de '%s'", fn->name);
    }
    int saved_frame = frame;
    int saved_live = live_count;
    frame = stack_top;
    stack_top += fn->slot_count;
    memset(&stack[frame], 0, sizeof(int32_t) * (size_t)fn->slot_count);
    for (int i = 0; i < argc; i++) {
        stack[frame + i] = args[i];
        live_add(frame + i, fn->params[i]);
    }
    call_depth++;
    exec(fn->body);
    int32_t result = returning ? return_value : 0;
    returning = false;
    call_depth--;
    stack_top = frame;
    frame = saved_frame;
    live_count = saved_live;
    return result;
}

static int32_t eval_call(const Node *n)
{
    int32_t args[VM_MAX_PARAMS];
    int argc = 0;
    for (int a = n->b; a >= 0 && argc < VM_MAX_PARAMS; a = nodes[a].next) {
        args[argc++] = eval(a);
    }
    tick(n);
    if (n->op == 1) {
        const VmHostFunc *hf = &host->funcs[n->value];
        const Node *saved = host_call;
        host_call = n;
        int32_t r = hf->fn(host->ctx, args, argc);
        host_call = saved;
        return r;
    }
    return call_function(n->value, args, argc, n);
}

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
            fail_node(n, "divisão por zero: o divisor é 0 neste ponto");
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
    case N_VAR: return stack[frame + n->slot];
    case N_NEG: return wrap32(-(int64_t)eval(n->a));
    case N_NOT: return eval(n->a) == 0;
    case N_BIN: return eval_binary(n);
    case N_CALL: return eval_call(n);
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
        stack[frame + n->slot] = n->a >= 0 ? eval(n->a) : 0;
        live_add(frame + n->slot, n->name);
        break;
    case S_ASSIGN:
        stack[frame + n->slot] = eval(n->a);
        break;
    case S_PRINTF:
        exec_printf(n);
        break;
    case S_CALL:
        eval_call(&nodes[n->a]);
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
            if (n->c >= 0 && !returning) {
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

/* --- entry points ------------------------------------------------------------ */

static int program_id;     /* the compiled program, 0 when none */
static int next_program_id = 1;

static void reset_runtime(int limit)
{
    memset(stack, 0, sizeof stack);
    stack_top = 0;
    frame = 0;
    call_depth = 0;
    steps = 0;
    step_limit = limit > 0 ? limit : VM_STEP_LIMIT;
    live_count = 0;
    trace_count = 0;
    trace_truncated = false;
    returning = false;
    return_value = 0;
    out_len = 0;
    out_buf[0] = 0;
    host_call = NULL;
}

static void copy_warnings(VmResult *out)
{
    out->warning_count = warning_count;
    memcpy(out->warnings, warnings, sizeof(VmDiag) * (size_t)warning_count);
}

static void finish(VmResult *out, bool ok)
{
    out->ok = ok;
    out->steps = steps;
    copy_warnings(out);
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

/* Every function that is called must be defined somewhere. */
static void link_program(void)
{
    for (int i = 0; i < func_count; i++) {
        if (funcs[i].used && funcs[i].body < 0) {
            fail_in(funcs[i].use_file, funcs[i].use_line, funcs[i].use_col,
                    "referência indefinida para '%s' (declarada, mas nenhum arquivo a define)", funcs[i].name);
        }
    }
}

static int compile(const VmFile *files, int count, const VmHost *with_host, bool single, VmResult *out)
{
    memset(out, 0, sizeof *out);
    memset(&diag_state, 0, sizeof diag_state);
    program_id = 0;
    node_count = 0;
    func_count = 0;
    warning_count = 0;
    file_count = 0;
    cur_func = 0;
    host = with_host;
    tok.kind = TK_EOF;
    tok.file = 0;
    if (setjmp(escape) != 0) {
        copy_warnings(out);
        out->diag = diag_state;
        return 0;
    }
    if (count > VM_MAX_FILES) {
        fail_in(-1, 0, 0, "arquivos demais no projeto (limite de %d)", VM_MAX_FILES);
    }
    for (int i = 0; i < count; i++) {
        snprintf(file_names[i], sizeof file_names[i], "%s", files[i].name != NULL ? files[i].name : "");
        file_texts[i] = files[i].text != NULL ? files[i].text : "";
    }
    file_count = count;
    for (int i = 0; i < count; i++) {
        if (single || ends_with(file_names[i], ".c")) {
            parse_unit(i);
        }
    }
    link_program();
    copy_warnings(out);
    out->ok = true;
    program_id = next_program_id++;
    return program_id;
}

int vm_compile(const VmFile *files, int count, const VmHost *with_host, VmResult *out)
{
    return compile(files, count, with_host, false, out);
}

bool vm_has_function(int program, const char *name)
{
    if (program == 0 || program != program_id) {
        return false;
    }
    int f = lookup_func(name);
    return f >= 0 && funcs[f].body >= 0;
}

void vm_call(int program, const char *name, const int32_t *args, int argc, int limit, VmResult *out)
{
    memset(out, 0, sizeof *out);
    reset_runtime(limit);
    memset(&diag_state, 0, sizeof diag_state);
    if (setjmp(escape) != 0) {
        finish(out, false);
        return;
    }
    if (program == 0 || program != program_id) {
        fail_in(-1, 0, 0, "o programa foi recompilado ou não compilou");
    }
    int f = lookup_func(name);
    if (f < 0 || funcs[f].body < 0) {
        fail_in(-1, 0, 0, "referência indefinida para '%s'", name);
    }
    if (argc != funcs[f].param_count) {
        fail_in(funcs[f].file, funcs[f].line, funcs[f].col,
                "'%s' precisa receber %d argumento(s), mas o jogo chama com %d", name, funcs[f].param_count, argc);
    }
    Node at;
    memset(&at, 0, sizeof at);
    at.file = funcs[f].file;
    at.line = funcs[f].line;
    at.col = funcs[f].col;
    return_value = call_function(f, args, argc, &at);
    finish(out, true);
}

void vm_run(const char *source, VmResult *out)
{
    VmFile file = {"", source};
    VmResult compiled;
    int program = compile(&file, 1, NULL, true, &compiled);
    if (program == 0) {
        *out = compiled;
        return;
    }
    if (!vm_has_function(program, "main")) {
        memset(out, 0, sizeof *out);
        copy_warnings(out);
        out->diag.line = 1;
        out->diag.col = 1;
        snprintf(out->diag.msg, sizeof out->diag.msg, "o programa precisa começar com 'int main(void)'");
        return;
    }
    vm_call(program, "main", NULL, 0, 0, out);
}

void vm_format_warning(const VmDiag *d, const char *filename, char *out, size_t size)
{
    snprintf(out, size, "%s:%d:%d: aviso: %s", d->file[0] != 0 ? d->file : filename, d->line, d->col, d->msg);
}

void vm_format_diag(const VmDiag *d, const char *filename, char *out, size_t size)
{
    snprintf(out, size, "%s:%d:%d: erro: %s", d->file[0] != 0 ? d->file : filename, d->line, d->col, d->msg);
}
