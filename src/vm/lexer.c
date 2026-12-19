#include "vm/lexer.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *src;
    size_t pos;
    int line;
    int col;
    int file;
    int macro;      /* being replaced by its text, or -1 */
} LexFrame;

/* "#define NAME text": the text takes the place of the name. */
typedef struct {
    char name[VM_NAME_BYTES];
    char text[96];
    bool busy;      /* inside its own text: not replaced again */
} Macro;

#define MAX_MACROS (VM_MAX_NAMES / 2)
#define LEX_DEPTH (2 * VM_INCLUDE_DEPTH)

static const char *src;
static size_t lex_pos;
static int lex_line;
static int lex_col;
static int lex_file;
static LexFrame lex_stack[LEX_DEPTH];
static int lex_depth;
static int lex_macro;        /* whose text is being read, or -1 */
static int use_line, use_col; /* where the outermost macro was used */
static Macro macros[MAX_MACROS];
static int macro_count;
static bool seen_once[VM_MAX_FILES]; /* included files with #pragma once */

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
    lex_macro = -1;
    macro_count = 0;
    memset(seen_once, 0, sizeof seen_once);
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

/* Reads from text until it ends, then goes on from here. */
static void push_text(const char *text, int macro)
{
    lex_stack[lex_depth++] = (LexFrame){src, lex_pos, lex_line, lex_col, lex_file, lex_macro};
    src = text;
    lex_pos = 0;
    lex_line = 1;
    lex_col = 1;
    lex_macro = macro;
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
    if (seen_once[found]) {
        return;
    }
    if (lex_depth >= VM_INCLUDE_DEPTH) {
        vm_fail_in(lex_file, line, col, "#include aninhado demais (um arquivo inclui a si mesmo?)");
    }
    vm_src.included[lex_file] |= 1u << found;
    push_text(vm_src.texts[found], -1);
    lex_file = found;
}

static void pop_text(void)
{
    if (lex_macro >= 0) {
        macros[lex_macro].busy = false;
    }
    LexFrame *f = &lex_stack[--lex_depth];
    src = f->src;
    lex_pos = f->pos;
    lex_line = f->line;
    lex_col = f->col;
    lex_file = f->file;
    lex_macro = f->macro;
}

/* --- #define and #ifdef --------------------------------------------------------- */

static int find_macro(const char *name, size_t length)
{
    for (int i = 0; i < macro_count; i++) {
        if (strlen(macros[i].name) == length && strncmp(macros[i].name, name, length) == 0) {
            return i;
        }
    }
    return -1;
}

static const char *skip_blanks(const char *p)
{
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return p;
}

static size_t name_length(const char *p)
{
    size_t n = 0;
    while (is_alpha((unsigned char)p[n]) || (n > 0 && is_digit((unsigned char)p[n]))) {
        n++;
    }
    return n;
}

/* p is what follows the word define. */
static void define(const char *p, int line, int col)
{
    p = skip_blanks(p);
    size_t n = name_length(p);
    if (n == 0 || n >= VM_NAME_BYTES) {
        vm_fail_in(lex_file, line, col, "#define precisa de um nome, como em #define LADO 8");
    }
    if (p[n] == '(') {
        vm_fail_in(lex_file, line, col, "a RatVM não conhece #define com parâmetros: escreva uma função");
    }
    const char *text = skip_blanks(p + n);
    size_t length = 0;
    bool quoted = false;
    while (text[length] != 0 && (quoted || (strncmp(text + length, "//", 2) != 0 && strncmp(text + length, "/*", 2) != 0))) {
        quoted = quoted != (text[length] == '"');
        length++;
    }
    int known = find_macro(p, n);
    if (known < 0 && macro_count == MAX_MACROS) {
        vm_fail_in(lex_file, line, col, "nomes demais neste arquivo (limite de %d)", MAX_MACROS);
    }
    Macro *m = &macros[known >= 0 ? known : macro_count++];
    if (length >= sizeof m->text) {
        vm_fail_in(lex_file, line, col, "#define longo demais (limite de %d bytes)", (int)sizeof m->text - 1);
    }
    snprintf(m->name, sizeof m->name, "%.*s", (int)n, p);
    snprintf(m->text, sizeof m->text, "%.*s", (int)length, text);
    m->busy = false;
}

static void undefine(const char *p)
{
    p = skip_blanks(p);
    int i = find_macro(p, name_length(p));
    if (i >= 0) {
        macros[i].name[0] = 0;
    }
}

static void read_line(char *out, size_t size)
{
    size_t n = 0;
    while (peek_char() != '\n' && peek_char() != 0) {
        int c = take_char();
        if (n + 1 < size && c != '\r') {
            out[n++] = (char)c;
        }
    }
    out[n] = 0;
}

static bool starts_with(const char *s, const char *word)
{
    size_t n = strlen(word);
    return strncmp(s, word, n) == 0 && !is_alpha((unsigned char)s[n]) && !is_digit((unsigned char)s[n]);
}

/* Skips the side of an #ifdef that does not count, up to its #endif, or
 * to its #else if there is one to read. */
static void skip_group(bool stop_at_else, int line, int col)
{
    int inner = 0;
    while (peek_char() != 0) {
        char text[160];
        read_line(text, sizeof text);
        const char *p = skip_blanks(text);
        if (*p == '#') {
            p = skip_blanks(p + 1);
            if (strncmp(p, "if", 2) == 0) {
                inner++;
            } else if (starts_with(p, "endif") && inner-- == 0) {
                return;
            } else if (starts_with(p, "else") && inner == 0 && stop_at_else) {
                return;
            }
        }
        take_char();
    }
    vm_fail_in(lex_file, line, col, "#ifdef ou #ifndef sem o #endif");
}

/* The file named in '#include "file"'. */
static void include_line(const char *p, int line, int col)
{
    p = skip_blanks(p);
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

/* A line starting with '#'. */
static void preprocessor_line(void)
{
    int line = lex_line;
    int col = lex_col;
    char text[160];
    read_line(text, sizeof text);
    const char *p = skip_blanks(text + 1);
    if (starts_with(p, "include") || strncmp(p, "include\"", 8) == 0) {
        include_line(p + 7, line, col);
    } else if (starts_with(p, "define")) {
        define(p + 6, line, col);
    } else if (starts_with(p, "undef")) {
        undefine(p + 5);
    } else if (starts_with(p, "ifdef") || starts_with(p, "ifndef")) {
        bool wanted = p[2] == 'd';
        const char *name = skip_blanks(p + (wanted ? 5 : 6));
        if ((find_macro(name, name_length(name)) >= 0) != wanted) {
            skip_group(true, line, col);
        }
    } else if (starts_with(p, "else")) {
        skip_group(false, line, col);
    } else if (starts_with(p, "if") || starts_with(p, "elif")) {
        vm_fail_in(lex_file, line, col, "a RatVM conhece #ifdef e #ifndef, não #if");
    } else if (starts_with(p, "pragma") && starts_with(skip_blanks(p + 6), "once")) {
        seen_once[lex_file] = true;
    }
}

static void skip_space(void)
{
    for (;;) {
        int c = peek_char();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            take_char();
        } else if (c == 0 && lex_depth > 0) {
            pop_text();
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

/* After a backslash. \0 only makes sense as a character: a text ends at it. */
static int take_escape(bool character)
{
    int e = take_char();
    switch (e) {
    case 'n': return '\n';
    case 't': return '\t';
    case 'r': return '\r';
    case '\\': return '\\';
    case '"': return '"';
    case '\'': return '\'';
    default: break;
    }
    if (e != '0' || !character) {
        vm_fail_at(lex_line, lex_col - 1, "sequência de escape desconhecida: \\%c", e ? e : '?');
    }
    return 0;
}

static void lex_character(void)
{
    take_char(); /* opening quote */
    int c = take_char();
    if (c == 0 || c == '\n' || c == '\'') {
        vm_fail_at(vm_tok.line, vm_tok.col, "caractere sem fechamento: escreva como 'a'");
    }
    if (c >= 0x80) {
        vm_fail_at(vm_tok.line, vm_tok.col, "um char guarda um byte, e esta letra usa mais de um");
    }
    c = c == '\\' ? take_escape(true) : c;
    if (take_char() != '\'') {
        vm_fail_at(vm_tok.line, vm_tok.col, "entre aspas simples cabe um caractere; um texto usa aspas duplas");
    }
    snprintf(vm_tok.text, sizeof vm_tok.text, "'%c'", c >= ' ' ? c : '?');
    vm_tok.num = c;
    vm_tok.kind = TK_NUM;
}

static int hex_digit(int c)
{
    return is_digit(c) ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

static void lex_number(void)
{
    int64_t v = 0;
    int base = peek_char() == '0' ? 8 : 10;
    if (peek_char() == '0' && (src[lex_pos + 1] == 'x' || src[lex_pos + 1] == 'X') &&
        hex_digit((unsigned char)src[lex_pos + 2]) >= 0) {
        base = 16;
        take_char();
        take_char();
    }
    while (base == 16 ? hex_digit(peek_char()) >= 0 : is_digit(peek_char())) {
        int digit = hex_digit(take_char());
        if (digit >= base) {
            vm_fail_at(vm_tok.line, vm_tok.col, "um número iniciado por 0 é octal: use dígitos de 0 a 7");
        }
        v = v * base + digit;
        if (v > UINT32_MAX) {
            vm_fail_at(vm_tok.line, vm_tok.col, "número grande demais para um int de 32 bits");
        }
    }
    if (peek_char() == 'u' || peek_char() == 'U') {
        take_char();
        vm_tok.unsigned_num = true;
    } else if (v > INT32_MAX) {
        if (base == 10) {
            vm_fail_at(vm_tok.line, vm_tok.col, "número grande demais para um int de 32 bits");
        }
        vm_tok.unsigned_num = true;
    }
    if (is_alpha(peek_char()) || is_digit(peek_char()) || peek_char() == '.') {
        vm_fail_at(vm_tok.line, vm_tok.col, "a RatVM só conhece números inteiros, como 42 ou 0x2A");
    }
    snprintf(vm_tok.text, sizeof vm_tok.text, "%lld", (long long)v);
    vm_tok.num = (int32_t)v;
    vm_tok.kind = TK_NUM;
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
            c = take_escape(false);
        }
        if (n + 1 >= sizeof vm_tok.str) {
            vm_fail_at(vm_tok.line, vm_tok.col, "string longa demais (limite de %d bytes)", (int)sizeof vm_tok.str - 1);
        }
        vm_tok.str[n++] = (char)c;
    }
    vm_tok.str[n] = 0;
    vm_tok.kind = TK_STR;
}

/* The name just read may stand for a text. */
static bool enter_macro(void)
{
    int m = find_macro(vm_tok.text, strlen(vm_tok.text));
    if (m < 0 || macros[m].busy) {
        return false;
    }
    if (lex_depth == LEX_DEPTH) {
        vm_fail_at(vm_tok.line, vm_tok.col, "#define aninhado demais em '%s'", macros[m].name);
    }
    use_line = vm_tok.line;
    use_col = vm_tok.col;
    macros[m].busy = true;
    push_text(macros[m].text, m);
    return true;
}

void vm_next_token(void)
{
    skip_space();
    vm_tok.file = lex_file;
    vm_tok.line = lex_macro >= 0 ? use_line : lex_line;
    vm_tok.col = lex_macro >= 0 ? use_col : lex_col;
    vm_tok.text[0] = 0;
    vm_tok.unsigned_num = false;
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
        if (enter_macro()) {
            vm_next_token();
        }
        return;
    }
    if (is_digit(c)) {
        lex_number();
        return;
    }
    if (c == '\'') {
        lex_character();
        return;
    }
    if (c == '"') {
        lex_string();
        return;
    }

    if ((c == '<' || c == '>') && src[lex_pos + 1] == c && src[lex_pos + 2] == '=') {
        memcpy(vm_tok.text, src + lex_pos, 3);
        vm_tok.text[3] = 0;
        take_char();
        take_char();
        take_char();
        vm_tok.kind = TK_PUNCT;
        return;
    }
    static const char *two[] = {"==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%=",
                                "->", "<<", ">>", "&=", "|=", "^="};
    for (size_t i = 0; i < sizeof two / sizeof two[0]; i++) {
        if (src[lex_pos] == two[i][0] && src[lex_pos + 1] == two[i][1]) {
            take_char();
            take_char();
            memcpy(vm_tok.text, two[i], 3);
            vm_tok.kind = TK_PUNCT;
            return;
        }
    }
    if (strchr("(){}[];,=+-*/%<>!&?:.|^~", c) != NULL) {
        take_char();
        vm_tok.text[0] = (char)c;
        vm_tok.text[1] = 0;
        vm_tok.kind = TK_PUNCT;
        return;
    }
    vm_fail_at(vm_tok.line, vm_tok.col, "caractere desconhecido '%c'", c);
}
