/* The lexer: #include, #if and the other lines for the preprocessor, and
 * the space between tokens. */
#include <stdio.h>
#include <string.h>

#include "vm/lexer_parts.h"
#include "vm/pp_expr.h"

static Condition lex_conditions[LEX_CONDITIONS];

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
    if (lex_seen_once[found]) {
        return;
    }
    if (lex_depth >= VM_INCLUDE_DEPTH) {
        vm_fail_in(lex_file, line, col, "#include aninhado demais (um arquivo inclui a si mesmo?)");
    }
    vm_src.included[lex_file] |= 1u << found;
    lex_push(vm_src.texts[found], -1);
    lex_file = found;
}

static bool read_line(char *out, size_t size)
{
    bool fits = true;
    size_t n = 0;
    while (lex_peek() != '\n' && lex_peek() != 0) {
        int c = lex_take();
        if (c == '\\' && (lex_peek() == '\n' ||
                          (lex_peek() == '\r' && lex_src[lex_pos + 1] == '\n'))) {
            if (lex_peek() == '\r') lex_take();
            lex_take(); /* preserve physical line numbers */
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
    return strncmp(s, word, n) == 0 && !lex_is_alpha((unsigned char)s[n]) && !lex_is_digit((unsigned char)s[n]);
}

static bool lex_taking(void)
{
    for (int i = 0; i < lex_condition_depth; i++) {
        if (!lex_conditions[i].taking) {
            return false;
        }
    }
    return true;
}

/* The state around the last #if, without it. */
static bool outer_taking(void)
{
    for (int i = 0; i + 1 < lex_condition_depth; i++) {
        if (!lex_conditions[i].taking) {
            return false;
        }
    }
    return true;
}

static void push_condition(bool value, int line, int col)
{
    if (lex_condition_depth == LEX_CONDITIONS) {
        vm_fail_in(lex_file, line, col, "#if aninhado demais");
    }
    const bool outer = lex_taking();
    lex_conditions[lex_condition_depth++] = (Condition){outer && value, outer && value, false, lex_depth, line, col};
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
        size_t n = lex_name_length(text);
        if (n == 0) {
            if (lex_is_digit((unsigned char)*text)) {
                size_t k = 1;
                while (lex_is_digit((unsigned char)text[k]) || lex_is_alpha((unsigned char)text[k])) {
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
            text = lex_skip_blanks(text + 7);
            const bool paren = *text == '(';
            if (paren) {
                text = lex_skip_blanks(text + 1);
            }
            const size_t m = lex_name_length(text);
            if (m == 0) {
                vm_fail_in(lex_file, line, col, "#if: 'defined' precisa de um nome");
            }
            const bool there = lex_find_macro(text, m) >= 0;
            put_expanded(out, used, there ? "1" : "0", 1, line, col);
            text += m;
            if (paren) {
                text = lex_skip_blanks(text);
                if (*text != ')') {
                    vm_fail_in(lex_file, line, col, "#if: falta o ')' em defined");
                }
                text++;
            }
            continue;
        }
        const int m = lex_find_macro(text, n);
        if (m >= 0 && lex_macros[m].arity < 0 && !lex_macros[m].busy) {
            lex_macros[m].busy = true;
            expand_condition(lex_macros[m].text, out, used, depth + 1, line, col);
            lex_macros[m].busy = false;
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

/* The headers C17 promises even without a system: they only define names. */
static bool freestanding_header(const char *p)
{
    static const char *const names[] = {"<stdint.h>", "<stdbool.h>", "<stddef.h>", "<stdarg.h>", "<stdalign.h>",
                                        "<stdnoreturn.h>", "<limits.h>", "<float.h>", "<iso646.h>"};
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (strncmp(p, names[i], strlen(names[i])) == 0) {
            return true;
        }
    }
    return false;
}

/* The file named in '#include "file"'. */
static void include_line(const char *p, int line, int col)
{
    p = lex_skip_blanks(p);
    vm_src.hosted[lex_file] += *p == '<' && !freestanding_header(p);
    if (!strncmp(p, "<stdbool.h>", 11)) {
        lex_define("bool _Bool", line, col);
        lex_define("true 1", line, col);
        lex_define("false 0", line, col);
        lex_define("__bool_true_false_are_defined 1", line, col);
        return;
    }
    if (!strncmp(p, "<threads.h>", 11)) { /* a thread and a mutex are named by a number */
        lex_define("thrd_t int", line, col);
        lex_define("mtx_t int", line, col);
        lex_define("thrd_success 0", line, col);
        lex_define("thrd_error 2", line, col);
        lex_define("mtx_plain 0", line, col);
        return;
    }
    if (!strncmp(p, "<stdarg.h>", 10)) { /* a va_list too: see varargs.h */
        lex_define("va_list int", line, col);
        return;
    }
    if (!strncmp(p, "<stdint.h>", 10)) {
        static const char *const names[] = {"int8_t signed char", "uint8_t unsigned char", "int16_t short", "uint16_t unsigned short",
                                            "int32_t int", "uint32_t unsigned int", "UINT8_MAX 255", "UINT16_MAX 65535",
                                            "INT32_MAX 2147483647", "UINT32_MAX 4294967295U"};
        for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
            lex_define(names[i], line, col);
        }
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
    const char *p = lex_skip_blanks(text + 1);
    if (starts_with(p, "if")) {
        const bool value = lex_taking() && if_value(p + 2, line, col);
        push_condition(value, line, col);
    } else if (starts_with(p, "ifdef") || starts_with(p, "ifndef")) {
        const bool wanted = p[2] == 'd';
        const char *name = lex_skip_blanks(p + (wanted ? 5 : 6));
        const bool there = lex_find_macro(name, lex_name_length(name)) >= 0;
        push_condition(there == wanted, line, col);
    } else if (starts_with(p, "elif")) {
        Condition *c = lex_condition_depth > 0 ? &lex_conditions[lex_condition_depth - 1] : NULL;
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
        Condition *c = lex_condition_depth > 0 ? &lex_conditions[lex_condition_depth - 1] : NULL;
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
        if (lex_condition_depth == 0) {
            vm_fail_in(lex_file, line, col, "#endif sem #if");
        }
        lex_condition_depth--;
    } else if (!lex_taking()) {
        /* a skipped group reads nothing else */
    } else if (starts_with(p, "include") || strncmp(p, "include\"", 8) == 0) {
        include_line(p + 7, line, col);
    } else if (starts_with(p, "define")) {
        lex_define(p + 6, line, col);
    } else if (starts_with(p, "undef")) {
        lex_undefine(p + 5);
    } else if (starts_with(p, "pragma") && starts_with(lex_skip_blanks(p + 6), "once")) {
        lex_seen_once[lex_file] = true;
    }
}

/* Reads and drops what a branch not taken holds, up to the #elif, #else or
 * #endif that changes it. Directives in it only count for their nesting. */
static void skip_inactive(void)
{
    while (!lex_taking()) {
        const int c = lex_peek();
        if (c == 0) {
            if (lex_depth > 0) {
                if (lex_conditions[lex_condition_depth - 1].depth >= lex_depth) {
                    vm_fail_in(lex_file, lex_conditions[lex_condition_depth - 1].line, lex_conditions[lex_condition_depth - 1].col,
                               "#if sem o #endif");
                }
                lex_pop();
                continue;
            }
            vm_fail_in(lex_file, lex_conditions[lex_condition_depth - 1].line, lex_conditions[lex_condition_depth - 1].col,
                       "#if sem o #endif");
        }
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            lex_take();
        } else if (c == '/' && lex_src[lex_pos + 1] == '/') {
            while (lex_peek() != 0 && lex_peek() != '\n') {
                lex_take();
            }
        } else if (c == '/' && lex_src[lex_pos + 1] == '*') {
            const int line = lex_line;
            const int col = lex_col;
            lex_take();
            lex_take();
            for (;;) {
                if (lex_peek() == 0) {
                    vm_fail_in(lex_file, line, col, "comentário /* sem fechamento");
                }
                if (lex_peek() == '*' && lex_src[lex_pos + 1] == '/') {
                    lex_take();
                    lex_take();
                    break;
                }
                lex_take();
            }
        } else if (c == '#') {
            preprocessor_line();
        } else {
            while (lex_peek() != 0 && lex_peek() != '\n') {
                lex_take();
            }
        }
    }
}

void lex_skip_space(bool directives)
{
    for (;;) {
        if (!lex_taking()) {
            skip_inactive();
        }
        int c = lex_peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            lex_take();
        } else if (c == 0 && lex_depth > 0) {
            if (lex_condition_depth > 0 && lex_conditions[lex_condition_depth - 1].depth >= lex_depth) {
                vm_fail_in(lex_file, lex_conditions[lex_condition_depth - 1].line, lex_conditions[lex_condition_depth - 1].col,
                           "#if sem o #endif");
            }
            lex_pop();
        } else if (c == 0 && lex_condition_depth > 0) {
            vm_fail_in(lex_file, lex_conditions[lex_condition_depth - 1].line, lex_conditions[lex_condition_depth - 1].col,
                       "#if sem o #endif");
        } else if (c == '#' && directives && !lex_argument_depth) {
            preprocessor_line();
        } else if (c == '/' && lex_src[lex_pos + 1] == '/') {
            while (lex_peek() != '\n' && lex_peek() != 0) {
                lex_take();
            }
        } else if (c == '/' && lex_src[lex_pos + 1] == '*') {
            int line = lex_line;
            int col = lex_col;
            lex_take();
            lex_take();
            for (;;) {
                if (lex_peek() == 0) {
                    vm_fail_in(lex_file, line, col, "comentário /* sem fechamento");
                }
                if (lex_peek() == '*' && lex_src[lex_pos + 1] == '/') {
                    lex_take();
                    lex_take();
                    break;
                }
                lex_take();
            }
        } else {
            return;
        }
    }
}
