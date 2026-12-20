#include "vm/lexer.h"

#include "vm/pp_expr.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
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
    int arity; /* -1 for an object-like macro */
    char params[VM_MAX_PARAMS][VM_NAME_BYTES];
    bool variadic;
    bool busy;      /* inside its own text: not replaced again */
} Macro;

#define MAX_MACROS (VM_MAX_NAMES / 2)
#define LEX_DEPTH (2 * VM_INCLUDE_DEPTH)

enum { EXPANSION_BYTES = 2048, MAX_EXPANSIONS = 65536 };
static int expansion_count;
static char expansion[LEX_DEPTH][EXPANSION_BYTES];
static int argument_depth;
static const char *token_start;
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

/* --- conditionals --------------------------------------------------------------- */

#define CONDITIONS 32

typedef struct {
    bool taking;    /* this branch is read */
    bool taken;     /* some branch of this #if was */
    bool seen_else;
    int depth;      /* lex_depth when it began */
    int line, col;
} Condition;

static Condition conditions[CONDITIONS];
static int condition_depth;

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
    expansion_count = 0;
    argument_depth = 0;
    macro_count = 0;
    condition_depth = 0;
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

static const char *parameters(Macro *m, const char *p, int line, int col)
{
    m->variadic = false;
    m->arity = -1;
    if (*p != '(') return skip_blanks(p);
    m->arity = 0;
    p = skip_blanks(p + 1);
    if (*p == ')') return skip_blanks(p + 1);
    for (;;) {
        if (!strncmp(p, "...", 3) && m->arity < VM_MAX_PARAMS && *skip_blanks(p + 3) == ')') {
            m->variadic = true;
            snprintf(m->params[m->arity++], VM_NAME_BYTES, "__VA_ARGS__");
            return skip_blanks(skip_blanks(p + 3) + 1);
        }
        size_t n = name_length(p);
        if (!n || n >= VM_NAME_BYTES || m->arity == VM_MAX_PARAMS) {
            vm_fail_in(lex_file, line, col, "parâmetro inválido em '%s' (até %d nomes)", m->name, VM_MAX_PARAMS);
        }
        for (int i = 0; i < m->arity; ++i) {
            if (strlen(m->params[i]) == n && !strncmp(m->params[i], p, n)) {
                vm_fail_in(lex_file, line, col, "parâmetro repetido na macro '%s'", m->name);
            }
        }
        snprintf(m->params[m->arity++], VM_NAME_BYTES, "%.*s", (int)n, p);
        p = skip_blanks(p + n);
        if (*p == ')') return skip_blanks(p + 1);
        if (*p != ',') vm_fail_in(lex_file, line, col, "esperado ',' ou ')' na macro '%s'", m->name);
        p = skip_blanks(p + 1);
    }
}

/* Keep literals together so commas, quotes and parameter names inside
 * a string or a character constant never become replacement tokens. */
static size_t piece(const char *p)
{
    if (*p == '"' || *p == '\'') {
        size_t n = 1;
        while (p[n]) {
            if (p[n] == *p) return n + 1;
            if (p[n] == '\\' && p[n + 1]) n++;
            n++;
        }
        return n;
    }
    if (is_digit((unsigned char)*p)) {
        size_t n = 1;
        while (is_digit((unsigned char)p[n]) || is_alpha((unsigned char)p[n])) n++;
        return n;
    }
    return is_alpha((unsigned char)*p) ? name_length(p) : 1;
}

/* p is what follows the word define. */
static void define(const char *p, int line, int col)
{
    p = skip_blanks(p);
    size_t n = name_length(p);
    if (n == 0 || n >= VM_NAME_BYTES) {
        vm_fail_in(lex_file, line, col, "#define precisa de um nome, como em #define LADO 8");
    }
    int known = find_macro(p, n);
    if (known < 0 && macro_count == MAX_MACROS) {
        vm_fail_in(lex_file, line, col, "nomes demais neste arquivo (limite de %d)", MAX_MACROS);
    }
    Macro *m = &macros[known >= 0 ? known : macro_count++];
    snprintf(m->name, sizeof m->name, "%.*s", (int)n, p);
    const char *text = parameters(m, p + n, line, col);
    size_t length = 0;
    while (*text && strncmp(text, "//", 2)) {
        size_t bytes = piece(text);
        const char *part = text;
        if (!strncmp(text, "/*", 2)) {
            const char *end = strstr(text + 2, "*/");
            if (!end) vm_fail_in(lex_file, line, col, "comentário /* sem fechamento");
            text = end + 2;
            part = " ";
            bytes = 1;
        } else {
            text += bytes;
        }
        if (length + bytes >= sizeof m->text) {
            vm_fail_in(lex_file, line, col, "#define longo demais (limite de %d bytes)", (int)sizeof m->text - 1);
        }
        memcpy(m->text + length, part, bytes);
        length += bytes;
    }
    m->text[length] = 0;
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

static bool read_line(char *out, size_t size)
{
    bool fits = true;
    size_t n = 0;
    while (peek_char() != '\n' && peek_char() != 0) {
        int c = take_char();
        if (c == '\\' && (peek_char() == '\n' ||
                          (peek_char() == '\r' && src[lex_pos + 1] == '\n'))) {
            if (peek_char() == '\r') take_char();
            take_char(); /* preserve physical line numbers */
            continue;
        }
        if (c == '\r') continue;
        if (n + 1 < size) out[n++] = (char)c;
        else fits = false;
    }
    out[n] = 0;
    return fits;
}

static bool starts_with(const char *s, const char *word)
{
    size_t n = strlen(word);
    return strncmp(s, word, n) == 0 && !is_alpha((unsigned char)s[n]) && !is_digit((unsigned char)s[n]);
}

static bool taking(void)
{
    for (int i = 0; i < condition_depth; i++) {
        if (!conditions[i].taking) {
            return false;
        }
    }
    return true;
}

/* The state around the last #if, without it. */
static bool outer_taking(void)
{
    for (int i = 0; i + 1 < condition_depth; i++) {
        if (!conditions[i].taking) {
            return false;
        }
    }
    return true;
}

static void push_condition(bool value, int line, int col)
{
    if (condition_depth == CONDITIONS) {
        vm_fail_in(lex_file, line, col, "#if aninhado demais");
    }
    const bool outer = taking();
    conditions[condition_depth++] = (Condition){outer && value, outer && value, false, lex_depth, line, col};
}

static void put_expanded(char *out, size_t *used, const char *s, size_t n, int line, int col)
{
    if (*used + n >= EXPANSION_BYTES) {
        vm_fail_in(lex_file, line, col, "#if longa demais");
    }
    memcpy(out + *used, s, n);
    *used += n;
    out[*used] = 0;
}

/* The text of an #if line with defined() and the object-like macros
 * replaced; what is still a name becomes 0, as C says. */
static void expand_condition(const char *text, char *out, size_t *used, int depth, int line, int col)
{
    if (depth > 16) {
        vm_fail_in(lex_file, line, col, "#define aninhado demais em #if");
    }
    while (*text != 0) {
        if (text[0] == '/' && text[1] == '*') {
            const char *end = strstr(text + 2, "*/");
            text = end != NULL ? end + 2 : text + strlen(text);
            put_expanded(out, used, " ", 1, line, col);
            continue;
        }
        if (text[0] == '/' && text[1] == '/') {
            return;
        }
        size_t n = name_length(text);
        if (n == 0) {
            if (is_digit((unsigned char)*text)) {
                size_t k = 1;
                while (is_digit((unsigned char)text[k]) || is_alpha((unsigned char)text[k])) {
                    k++;
                }
                put_expanded(out, used, text, k, line, col);
                text += k;
            } else {
                put_expanded(out, used, text, 1, line, col);
                text++;
            }
            continue;
        }
        if (n == 7 && !strncmp(text, "defined", 7)) {
            text = skip_blanks(text + 7);
            const bool paren = *text == '(';
            if (paren) {
                text = skip_blanks(text + 1);
            }
            const size_t m = name_length(text);
            if (m == 0) {
                vm_fail_in(lex_file, line, col, "#if: 'defined' precisa de um nome");
            }
            const bool there = find_macro(text, m) >= 0;
            put_expanded(out, used, there ? "1" : "0", 1, line, col);
            text += m;
            if (paren) {
                text = skip_blanks(text);
                if (*text != ')') {
                    vm_fail_in(lex_file, line, col, "#if: falta o ')' em defined");
                }
                text++;
            }
            continue;
        }
        const int m = find_macro(text, n);
        if (m >= 0 && macros[m].arity < 0 && !macros[m].busy) {
            macros[m].busy = true;
            expand_condition(macros[m].text, out, used, depth + 1, line, col);
            macros[m].busy = false;
            text += n;
            continue;
        }
        put_expanded(out, used, "0", 1, line, col);
        text += n;
    }
}

/* The value of an #if or #elif line. */
static bool if_value(const char *text, int line, int col)
{
    char expr[EXPANSION_BYTES] = "";
    size_t used = 0;
    expand_condition(text, expr, &used, 0, line, col);
    long long value = 0;
    switch (pp_eval(expr, &value)) {
    case PP_OK: return value != 0;
    case PP_DIVIDE: vm_fail_in(lex_file, line, col, "#if: divisão por zero em '%s'", expr);
    case PP_BAD: break;
    }
    vm_fail_in(lex_file, line, col, "#if: expressão inválida em '%s'", expr);
}

/* The file named in '#include "file"'. */
static void include_line(const char *p, int line, int col)
{
    p = skip_blanks(p);
    if (!strncmp(p, "<stdbool.h>", 11)) {
        define("bool _Bool", line, col);
        define("true 1", line, col);
        define("false 0", line, col);
        define("__bool_true_false_are_defined 1", line, col);
        return;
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

/* A line starting with '#'. */
static void preprocessor_line(void)
{
    int line = lex_line;
    int col = lex_col;
    char text[512];
    if (!read_line(text, sizeof text)) {
        vm_fail_in(lex_file, line, col, "diretiva longa demais (limite de %d bytes)", (int)sizeof text - 1);
    }
    const char *p = skip_blanks(text + 1);
    if (starts_with(p, "if")) {
        const bool value = taking() && if_value(p + 2, line, col);
        push_condition(value, line, col);
    } else if (starts_with(p, "ifdef") || starts_with(p, "ifndef")) {
        const bool wanted = p[2] == 'd';
        const char *name = skip_blanks(p + (wanted ? 5 : 6));
        const bool there = find_macro(name, name_length(name)) >= 0;
        push_condition(there == wanted, line, col);
    } else if (starts_with(p, "elif")) {
        Condition *c = condition_depth > 0 ? &conditions[condition_depth - 1] : NULL;
        if (c == NULL) {
            vm_fail_in(lex_file, line, col, "#elif sem #if");
        }
        if (c->seen_else) {
            vm_fail_in(lex_file, line, col, "#elif depois de #else");
        }
        if (!outer_taking() || c->taken) {
            c->taking = false;
        } else {
            const bool value = if_value(p + 4, line, col);
            c->taking = value;
            c->taken = c->taken || value;
        }
    } else if (starts_with(p, "else")) {
        Condition *c = condition_depth > 0 ? &conditions[condition_depth - 1] : NULL;
        if (c == NULL) {
            vm_fail_in(lex_file, line, col, "#else sem #if");
        }
        if (c->seen_else) {
            vm_fail_in(lex_file, line, col, "#else repetido");
        }
        c->seen_else = true;
        c->taking = outer_taking() && !c->taken;
        c->taken = true;
    } else if (starts_with(p, "endif")) {
        if (condition_depth == 0) {
            vm_fail_in(lex_file, line, col, "#endif sem #if");
        }
        condition_depth--;
    } else if (!taking()) {
        /* a skipped group reads nothing else */
    } else if (starts_with(p, "include") || strncmp(p, "include\"", 8) == 0) {
        include_line(p + 7, line, col);
    } else if (starts_with(p, "define")) {
        define(p + 6, line, col);
    } else if (starts_with(p, "undef")) {
        undefine(p + 5);
    } else if (starts_with(p, "pragma") && starts_with(skip_blanks(p + 6), "once")) {
        seen_once[lex_file] = true;
    }
}

/* Reads and drops what a branch not taken holds, up to the #elif, #else or
 * #endif that changes it. Directives in it only count for their nesting. */
static void skip_inactive(void)
{
    while (!taking()) {
        const int c = peek_char();
        if (c == 0) {
            if (lex_depth > 0) {
                if (conditions[condition_depth - 1].depth >= lex_depth) {
                    vm_fail_in(lex_file, conditions[condition_depth - 1].line, conditions[condition_depth - 1].col,
                               "#if sem o #endif");
                }
                pop_text();
                continue;
            }
            vm_fail_in(lex_file, conditions[condition_depth - 1].line, conditions[condition_depth - 1].col,
                       "#if sem o #endif");
        }
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            take_char();
        } else if (c == '/' && src[lex_pos + 1] == '/') {
            while (peek_char() != 0 && peek_char() != '\n') {
                take_char();
            }
        } else if (c == '/' && src[lex_pos + 1] == '*') {
            const int line = lex_line;
            const int col = lex_col;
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
        } else if (c == '#') {
            preprocessor_line();
        } else {
            while (peek_char() != 0 && peek_char() != '\n') {
                take_char();
            }
        }
    }
}

static void skip_space(bool directives)
{
    for (;;) {
        if (!taking()) {
            skip_inactive();
        }
        int c = peek_char();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            take_char();
        } else if (c == 0 && lex_depth > 0) {
            if (condition_depth > 0 && conditions[condition_depth - 1].depth >= lex_depth) {
                vm_fail_in(lex_file, conditions[condition_depth - 1].line, conditions[condition_depth - 1].col,
                           "#if sem o #endif");
            }
            pop_text();
        } else if (c == 0 && condition_depth > 0) {
            vm_fail_in(lex_file, conditions[condition_depth - 1].line, conditions[condition_depth - 1].col,
                       "#if sem o #endif");
        } else if (c == '#' && directives && !argument_depth) {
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

/* The RatVM accepts decimal fractions and scientific notation. Only the
 * delimited numeric token reaches strtod. Keep the C locale of the VM. */
static bool lex_decimal(void)
{
    const char *start = src + lex_pos;
    const char *p = start;
    while (is_digit(*p)) p++;
    if (*p != '.' && *p != 'e' && *p != 'E') return false;
    if (*p == '.') {
        p++;
        while (is_digit(*p)) p++;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') p++;
        while (is_digit(*p)) p++;
    }
    size_t len = (size_t)(p - start);
    if (len >= sizeof vm_tok.text) vm_fail_at(vm_tok.line, vm_tok.col, "número decimal inválido ou fora do intervalo");
    memcpy(vm_tok.text, start, len);
    vm_tok.text[len] = 0;
    vm_tok.single = *p == 'f' || *p == 'F';
    if (vm_tok.single) p++;
    char *end;
    vm_tok.real = vm_tok.single ? (double)strtof(vm_tok.text, &end) : strtod(vm_tok.text, &end);
    if (*end || is_alpha(*p) || *p == '.' || is_digit(*p) || !isfinite(vm_tok.real))
        vm_fail_at(vm_tok.line, vm_tok.col, "número decimal inválido ou fora do intervalo");
    while (src + lex_pos < p) take_char();
    vm_tok.kind = TK_NUM;
    vm_tok.decimal = true;
    vm_tok.num = 0;
    return true;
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
    for (;;) {
        int c = peek_char();
        if (!vm_tok.unsigned_num && (c == 'u' || c == 'U')) vm_tok.unsigned_num = true;
        else if (!vm_tok.long_num && (c == 'l' || c == 'L')) vm_tok.long_num = true;
        else break;
        take_char();
    }
    if (!vm_tok.unsigned_num && v > INT32_MAX) {
        if (base == 10) {
            vm_fail_at(vm_tok.line, vm_tok.col, "número grande demais para um int de 32 bits");
        }
        vm_tok.unsigned_num = true;
    }
    if (is_alpha(peek_char()) || is_digit(peek_char()) || peek_char() == '.') {
        vm_fail_at(vm_tok.line, vm_tok.col, "número inválido, tente 42, 0x2A ou 0.5");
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

static void append_piece(char *out, size_t *used, const char *s, size_t n, int line, int col)
{
    if (n >= EXPANSION_BYTES - *used) {
        vm_fail_at(line, col, "expansão de macro longa demais (limite de %d bytes)", EXPANSION_BYTES - 1);
    }
    memcpy(out + *used, s, n);
    *used += n;
    out[*used] = 0;
}

/* Writes the argument as a C string literal, as # does: one space between
 * tokens, and quotes and backslashes escaped. */
static void quoted(const char *s, char *out, size_t *used, int line, int col)
{
    char text[EXPANSION_BYTES];
    size_t n = 0;
    text[n++] = '"';
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) {
        len--;
    }
    bool space = false, first = true;
    for (size_t i = 0; i < len; i++) {
        if (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r') {
            space = !first;
            continue;
        }
        if (n + 4 >= sizeof text) {
            vm_fail_at(line, col, "expansão de macro longa demais (limite de %d bytes)", EXPANSION_BYTES - 1);
        }
        if (space) {
            text[n++] = ' ';
        }
        space = false;
        first = false;
        if (s[i] == '"' || s[i] == '\\') {
            text[n++] = '\\';
        }
        text[n++] = s[i];
    }
    text[n++] = '"';
    text[n] = 0;
    append_piece(out, used, text, n, line, col);
    append_piece(out, used, " ", 1, line, col);
}

/* One token of a macro body, with what # and ## need. */
typedef struct {
    const char *text;
    size_t len;
    int param;   /* index in the macro's parameters, or -1 */
    bool paste;  /* the right side of ## */
    bool string; /* the operand of # */
} BodyPart;

static bool word_char(char c)
{
    return is_alpha((unsigned char)c) || is_digit((unsigned char)c);
}

/* Read arguments as tokens before disabling the macro, so F(F(x)) works.
 * Preserve original spellings (including suffixes and escapes) and put a
 * space at token boundaries to keep e.g. two '-' tokens separate. */
static const char *substitute(const Macro *m, int line, int col)
{
    if (argument_depth == LEX_DEPTH) vm_fail_at(line, col, "#define aninhado demais em '%s'", m->name);
    argument_depth++;
    char args[EXPANSION_BYTES] = {0};
    size_t used = 0;
    const char *values[VM_MAX_PARAMS] = {args};
    int depth = 0, count = 1;
    int call_depth = lex_depth;
    take_char(); /* opening parenthesis */
    for (;;) {
        vm_next_token();
        if (vm_tok.kind == TK_EOF) vm_fail_at(line, col, "falta ')' na chamada da macro '%s'", m->name);
        /* A comma produced by expanding an argument was not a separator
         * in this call. It can become one on the next scan of the body. */
        if (lex_depth <= call_depth && vm_tok.kind == TK_PUNCT) {
            if (!depth && !strcmp(vm_tok.text, ")")) break;
            if (!depth && !strcmp(vm_tok.text, ",") && (!m->variadic || count < m->arity)) {
                append_piece(args, &used, "", 1, line, col);
                if (count < VM_MAX_PARAMS) values[count] = args + used;
                count++;
                continue;
            }
            depth += !strcmp(vm_tok.text, "(");
            depth -= !strcmp(vm_tok.text, ")");
        }
        /* Lookahead for a function-like name can pop its source frame. */
        if (vm_tok.kind == TK_IDENT) append_piece(args, &used, vm_tok.text, strlen(vm_tok.text), line, col);
        else append_piece(args, &used, token_start, (size_t)(src + lex_pos - token_start), line, col);
        append_piece(args, &used, " ", 1, line, col);
    }
    argument_depth--;
    if (m->arity == 0 && used == 0) count = 0;
    if (count != m->arity) {
        vm_fail_at(line, col, "a macro '%s' espera %d argumento(s), recebeu %d", m->name, m->arity, count);
    }
    if (lex_depth >= LEX_DEPTH) vm_fail_at(line, col, "#define aninhado demais em '%s'", m->name);
    char *out = expansion[lex_depth];
    out[0] = 0;
    used = 0;

    /* The body as tokens first: # and ## work on what is next to them, not
     * on the text as a whole. */
    BodyPart parts[128];
    int n = 0;
    bool paste = false, string = false;
    for (const char *p = m->text; *p && n < (int)(sizeof parts / sizeof parts[0]);) {
        if (p[0] == '#' && p[1] == '#') {
            if (n == 0) {
                vm_fail_at(line, col, "'##' no começo da macro '%s'", m->name);
            }
            paste = true;
            p += 2;
            continue;
        }
        if (p[0] == '#') {
            string = true;
            p++;
            continue;
        }
        const size_t len = piece(p);
        BodyPart part = {p, len, -1, paste, string};
        for (int i = 0; i < count; i++) {
            if (strlen(m->params[i]) == len && !strncmp(m->params[i], p, len)) {
                part.param = i;
            }
        }
        parts[n++] = part;
        paste = string = false;
        p += len;
    }

    for (int i = 0; i < n; i++) {
        const BodyPart *t = &parts[i];
        if (t->string) {
            if (t->param < 0) {
                vm_fail_at(line, col, "'#' precisa de um parâmetro da macro '%s'", m->name);
            }
            quoted(values[t->param], out, &used, line, col);
            continue;
        }
        if (t->param >= 0) {
            append_piece(out, &used, " ", 1, line, col);
            append_piece(out, &used, values[t->param], strlen(values[t->param]), line, col);
        } else {
            append_piece(out, &used, t->text, t->len, line, col); /* spaces are tokens too */
        }
        /* ## glues the last token written to the first token of the next
         * operand, which is not expanded before that. */
        while (i + 1 < n && parts[i + 1].paste) {
            const BodyPart *r = &parts[++i];
            const char *rt = r->param >= 0 ? values[r->param] : r->text;
            const size_t rlen = r->param >= 0 ? strlen(values[r->param]) : r->len;
            size_t from = 0;
            while (from < rlen && (rt[from] == ' ' || rt[from] == '\t')) {
                from++;
            }
            size_t to = from;
            if (to < rlen) {
                if (word_char(rt[to])) {
                    while (to < rlen && word_char(rt[to])) {
                        to++;
                    }
                } else {
                    to++;
                }
            }
            while (used > 0 && (out[used - 1] == ' ' || out[used - 1] == '\t')) {
                used--;
            }
            out[used] = 0;
            append_piece(out, &used, rt + from, to - from, line, col);
            append_piece(out, &used, rt + to, rlen - to, line, col);
            append_piece(out, &used, " ", 1, line, col);
        }
    }
    return out;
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
    int line = vm_tok.line, col = vm_tok.col;
    const char *text = macros[m].text;
    if (macros[m].arity >= 0) {
        /* Look through comments and an alias ending in this name. */
        skip_space(false);
        if (peek_char() != '(') return false;
        text = substitute(&macros[m], line, col);
    }
    if (++expansion_count > MAX_EXPANSIONS) {
        vm_fail_at(line, col, "expansões de macro demais (limite de %d)", MAX_EXPANSIONS);
    }
    use_line = line;
    use_col = col;
    macros[m].busy = true;
    push_text(text, m);
    return true;
}

void vm_next_token(void)
{
restart:
    skip_space(true);
    token_start = src + lex_pos;
    vm_tok.file = lex_file;
    vm_tok.line = lex_macro >= 0 ? use_line : lex_line;
    vm_tok.col = lex_macro >= 0 ? use_col : lex_col;
    vm_tok.text[0] = 0;
    vm_tok.decimal = vm_tok.single = false;
    vm_tok.unsigned_num = vm_tok.long_num = false;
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
        if (enter_macro()) goto restart;
        return;
    }
    if (is_digit(c) || (c == '.' && is_digit(src[lex_pos + 1]))) {
        if (!lex_decimal()) lex_number();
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
