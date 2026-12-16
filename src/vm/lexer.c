#include "vm/lexer.h"

#include <stdio.h>
#include <string.h>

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

Token vm_tok;

/* Parser errors point at the current token. */
RATOS_NORETURN void vm_fail_at(int line, int col, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_vfail_in(vm_tok.file, line, col, fmt, ap);
}

void vm_lex_start(int file)
{
    src = vm_src.texts[file];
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

/* '#include "name"': looks next to the including file, then in include/,
 * then at the root of the project. Only project files can be included. */
static void push_include(const char *name, int line, int col)
{
    if (name[0] == 0 || name[0] == '/' || strchr(name, '\\') != NULL || strstr(name, "..") != NULL) {
        vm_fail_in(lex_file, line, col, "#include \"%s\": use um caminho dentro do projeto", name);
    }
    char candidate[VM_FILE_BYTES * 2];
    int found = -1;
    const char *here = vm_src.names[lex_file];
    const char *slash = strrchr(here, '/');
    if (slash != NULL) {
        snprintf(candidate, sizeof candidate, "%.*s/%s", (int)(slash - here), here, name);
        found = vm_find_file(candidate);
    }
    if (found < 0) {
        snprintf(candidate, sizeof candidate, "include/%s", name);
        found = vm_find_file(candidate);
    }
    if (found < 0) {
        found = vm_find_file(name);
    }
    if (found < 0) {
        vm_fail_in(lex_file, line, col, "%s: arquivo não encontrado no projeto", name);
    }
    if (lex_depth == VM_INCLUDE_DEPTH) {
        vm_fail_in(lex_file, line, col, "#include aninhado demais (um arquivo inclui a si mesmo?)");
    }
    vm_src.included[lex_file] |= 1u << found;
    LexFrame *f = &lex_stack[lex_depth++];
    f->src = src;
    f->pos = lex_pos;
    f->line = lex_line;
    f->col = lex_col;
    f->file = lex_file;
    src = vm_src.texts[found];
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
        vm_fail_in(lex_file, line, col, "#include sem o \" final");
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
                    vm_fail_in(lex_file, line, col, "comentário /* sem fechamento");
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
            vm_fail_at(vm_tok.line, vm_tok.col, "string sem fechamento: falta o \" final");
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
                vm_fail_at(lex_line, lex_col - 1, "sequência de escape desconhecida: \\%c", e ? e : '?');
            }
        }
        if (n + 1 >= sizeof vm_tok.str) {
            vm_fail_at(vm_tok.line, vm_tok.col, "string longa demais (limite de %d bytes)", (int)sizeof vm_tok.str - 1);
        }
        vm_tok.str[n++] = (char)c;
    }
    vm_tok.str[n] = 0;
    vm_tok.kind = TK_STR;
}

void vm_next_token(void)
{
    skip_space();
    vm_tok.file = lex_file;
    vm_tok.line = lex_line;
    vm_tok.col = lex_col;
    vm_tok.text[0] = 0;
    vm_tok.str[0] = 0;
    int c = peek_char();
    if (c == 0) {
        vm_tok.kind = TK_EOF;
        return;
    }
    if (is_alpha(c)) {
        size_t n = 0;
        while (is_alpha(peek_char()) || is_digit(peek_char())) {
            if (n + 1 >= sizeof vm_tok.text) {
                vm_fail_at(vm_tok.line, vm_tok.col, "nome longo demais");
            }
            vm_tok.text[n++] = (char)take_char();
        }
        vm_tok.text[n] = 0;
        vm_tok.kind = TK_IDENT;
        return;
    }
    if (is_digit(c)) {
        int64_t v = 0;
        while (is_digit(peek_char())) {
            v = v * 10 + (take_char() - '0');
            if (v > 2147483647LL) {
                vm_fail_at(vm_tok.line, vm_tok.col, "número grande demais para um int de 32 bits");
            }
        }
        snprintf(vm_tok.text, sizeof vm_tok.text, "%lld", (long long)v);
        vm_tok.num = (int32_t)v;
        vm_tok.kind = TK_NUM;
        return;
    }
    if (c == '"') {
        lex_string();
        return;
    }

    static const char *two[] = {"==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%="};
    for (size_t i = 0; i < sizeof two / sizeof two[0]; i++) {
        if (src[lex_pos] == two[i][0] && src[lex_pos + 1] == two[i][1]) {
            take_char();
            take_char();
            memcpy(vm_tok.text, two[i], 3);
            vm_tok.kind = TK_PUNCT;
            return;
        }
    }
    if (strchr("(){}[];,=+-*/%<>!&?:", c) != NULL) {
        take_char();
        vm_tok.text[0] = (char)c;
        vm_tok.text[1] = 0;
        vm_tok.kind = TK_PUNCT;
        return;
    }
    vm_fail_at(vm_tok.line, vm_tok.col, "caractere desconhecido '%c'", c);
}
