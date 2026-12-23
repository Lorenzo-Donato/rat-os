/* The lexer: macros, and the text that takes the place of their names. */
#include <stdio.h>
#include <string.h>

#include "vm/lexer.h"
#include "vm/lexer_parts.h"

static char expansion[LEX_DEPTH][EXPANSION_BYTES];

/* --- #define and #ifdef --------------------------------------------------------- */

int lex_find_macro(const char *name, size_t length)
{
    for (int i = 0; i < lex_macro_count; i++) {
        if (strlen(lex_macros[i].name) == length && strncmp(lex_macros[i].name, name, length) == 0) {
            return i;
        }
    }
    return -1;
}

const char *lex_skip_blanks(const char *p)
{
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return p;
}

size_t lex_name_length(const char *p)
{
    size_t n = 0;
    while (lex_is_alpha((unsigned char)p[n]) || (n > 0 && lex_is_digit((unsigned char)p[n]))) {
        n++;
    }
    return n;
}

static const char *parameters(Macro *m, const char *p, int line, int col)
{
    m->variadic = false;
    m->arity = -1;
    if (*p != '(') return lex_skip_blanks(p);
    m->arity = 0;
    p = lex_skip_blanks(p + 1);
    if (*p == ')') return lex_skip_blanks(p + 1);
    for (;;) {
        if (!strncmp(p, "...", 3) && m->arity < VM_MAX_PARAMS && *lex_skip_blanks(p + 3) == ')') {
            m->variadic = true;
            snprintf(m->params[m->arity++], VM_NAME_BYTES, "__VA_ARGS__");
            return lex_skip_blanks(lex_skip_blanks(p + 3) + 1);
        }
        size_t n = lex_name_length(p);
        if (!n || n >= VM_NAME_BYTES || m->arity == VM_MAX_PARAMS) {
            vm_fail_in(lex_file, line, col, "parâmetro inválido em '%s' (até %d nomes)", m->name, VM_MAX_PARAMS);
        }
        for (int i = 0; i < m->arity; ++i) {
            if (strlen(m->params[i]) == n && !strncmp(m->params[i], p, n)) {
                vm_fail_in(lex_file, line, col, "parâmetro repetido na macro '%s'", m->name);
            }
        }
        snprintf(m->params[m->arity++], VM_NAME_BYTES, "%.*s", (int)n, p);
        p = lex_skip_blanks(p + n);
        if (*p == ')') return lex_skip_blanks(p + 1);
        if (*p != ',') vm_fail_in(lex_file, line, col, "esperado ',' ou ')' na macro '%s'", m->name);
        p = lex_skip_blanks(p + 1);
    }
}

/* Keep literals together so commas, quotes and parameter names inside
 * a string or a character constant never become replacement tokens. */
static size_t lex_piece(const char *p)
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
    if (lex_is_digit((unsigned char)*p)) {
        size_t n = 1;
        while (lex_is_digit((unsigned char)p[n]) || lex_is_alpha((unsigned char)p[n])) n++;
        return n;
    }
    return lex_is_alpha((unsigned char)*p) ? lex_name_length(p) : 1;
}

/* p is what follows the word define. */
void lex_define(const char *p, int line, int col)
{
    p = lex_skip_blanks(p);
    size_t n = lex_name_length(p);
    if (n == 0 || n >= VM_NAME_BYTES) {
        vm_fail_in(lex_file, line, col, "#define precisa de um nome, como em #define LADO 8");
    }
    int known = lex_find_macro(p, n);
    if (known < 0 && lex_macro_count == MAX_MACROS) {
        vm_fail_in(lex_file, line, col, "nomes demais neste arquivo (limite de %d)", MAX_MACROS);
    }
    Macro *m = &lex_macros[known >= 0 ? known : lex_macro_count++];
    snprintf(m->name, sizeof m->name, "%.*s", (int)n, p);
    const char *text = parameters(m, p + n, line, col);
    size_t length = 0;
    while (*text && strncmp(text, "//", 2)) {
        size_t bytes = lex_piece(text);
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

void lex_undefine(const char *p)
{
    p = lex_skip_blanks(p);
    int i = lex_find_macro(p, lex_name_length(p));
    if (i >= 0) {
        lex_macros[i].name[0] = 0;
    }
}

static void lex_append(char *out, size_t *used, const char *s, size_t n, int line, int col)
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
    lex_append(out, used, text, n, line, col);
    lex_append(out, used, " ", 1, line, col);
}

/* One token of a macro body, with what # and ## need. */
typedef struct {
    const char *text;
    size_t len;
    int param;   /* index in the macro's parameters, or -1 */
    bool paste;  /* the right side of ## */
    bool string; /* the operand of # */
} BodyPart;

static inline bool lex_is_word(char c)
{
    return lex_is_alpha((unsigned char)c) || lex_is_digit((unsigned char)c);
}

/* The call being replaced: its arguments, and where to point an error. */
typedef struct {
    const Macro *macro;
    int line, col;
    char args[EXPANSION_BYTES];
    const char *values[VM_MAX_PARAMS];
    int count;
} MacroCall;

/* Read arguments as tokens before disabling the macro, so F(F(x)) works.
 * Preserve original spellings (including suffixes and escapes) and put a
 * space at token boundaries to keep e.g. two '-' tokens separate. */
static void read_arguments(MacroCall *call)
{
    const Macro *m = call->macro;
    const int line = call->line, col = call->col;
    if (lex_argument_depth == LEX_DEPTH) vm_fail_at(line, col, "#define aninhado demais em '%s'", m->name);
    lex_argument_depth++;
    char *args = call->args;
    size_t used = 0;
    call->values[0] = args;
    int depth = 0, count = 1;
    int call_depth = lex_depth;
    lex_take(); /* opening parenthesis */
    for (;;) {
        vm_next_token();
        if (vm_tok.kind == TK_EOF) vm_fail_at(line, col, "falta ')' na chamada da macro '%s'", m->name);
        /* A comma produced by expanding an argument was not a separator
         * in this call. It can become one on the next scan of the body. */
        if (lex_depth <= call_depth && vm_tok.kind == TK_PUNCT) {
            if (!depth && !strcmp(vm_tok.text, ")")) break;
            if (!depth && !strcmp(vm_tok.text, ",") && (!m->variadic || count < m->arity)) {
                lex_append(args, &used, "", 1, line, col);
                if (count < VM_MAX_PARAMS) call->values[count] = args + used;
                count++;
                continue;
            }
            depth += !strcmp(vm_tok.text, "(");
            depth -= !strcmp(vm_tok.text, ")");
        }
        /* Lookahead for a function-like name can pop its source frame. */
        if (vm_tok.kind == TK_IDENT) lex_append(args, &used, vm_tok.text, strlen(vm_tok.text), line, col);
        else lex_append(args, &used, lex_token_start, (size_t)(lex_src + lex_pos - lex_token_start), line, col);
        lex_append(args, &used, " ", 1, line, col);
    }
    lex_argument_depth--;
    if (m->arity == 0 && used == 0) count = 0;
    if (count != m->arity) {
        vm_fail_at(line, col, "a macro '%s' espera %d argumento(s), recebeu %d", m->name, m->arity, count);
    }
    call->count = count;
}

/* The body as tokens first: # and ## work on what is next to them, not
 * on the text as a whole. Returns how many there are. */
static int split_body(const MacroCall *call, BodyPart *parts, int size)
{
    const Macro *m = call->macro;
    int n = 0;
    bool paste = false, string = false;
    for (const char *p = m->text; *p && n < size;) {
        if (p[0] == '#' && p[1] == '#') {
            if (n == 0) {
                vm_fail_at(call->line, call->col, "'##' no começo da macro '%s'", m->name);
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
        const size_t len = lex_piece(p);
        BodyPart part = {p, len, -1, paste, string};
        for (int i = 0; i < call->count; i++) {
            if (strlen(m->params[i]) == len && !strncmp(m->params[i], p, len)) {
                part.param = i;
            }
        }
        parts[n++] = part;
        paste = string = false;
        p += len;
    }
    return n;
}

/* ## glues the last token written to the first token of the next operand,
 * which is not expanded before that. */
static void glue(const MacroCall *call, const BodyPart *r, char *out, size_t *used)
{
    const char *rt = r->param >= 0 ? call->values[r->param] : r->text;
    const size_t rlen = r->param >= 0 ? strlen(call->values[r->param]) : r->len;
    size_t from = 0;
    while (from < rlen && (rt[from] == ' ' || rt[from] == '\t')) {
        from++;
    }
    size_t to = from;
    if (to < rlen) {
        if (lex_is_word(rt[to])) {
            while (to < rlen && lex_is_word(rt[to])) {
                to++;
            }
        } else {
            to++;
        }
    }
    while (*used > 0 && (out[*used - 1] == ' ' || out[*used - 1] == '\t')) {
        (*used)--;
    }
    out[*used] = 0;
    lex_append(out, used, rt + from, to - from, call->line, call->col);
    lex_append(out, used, rt + to, rlen - to, call->line, call->col);
    lex_append(out, used, " ", 1, call->line, call->col);
}

/* The text of the macro just named, with its arguments in place. */
const char *lex_substitute(const Macro *m, int line, int col)
{
    MacroCall call = {.macro = m, .line = line, .col = col};
    read_arguments(&call);
    if (lex_depth >= LEX_DEPTH) vm_fail_at(line, col, "#define aninhado demais em '%s'", m->name);
    char *out = expansion[lex_depth];
    out[0] = 0;
    size_t used = 0;

    BodyPart parts[128];
    const int n = split_body(&call, parts, (int)(sizeof parts / sizeof parts[0]));
    for (int i = 0; i < n; i++) {
        const BodyPart *t = &parts[i];
        if (t->string) {
            if (t->param < 0) {
                vm_fail_at(line, col, "'#' precisa de um parâmetro da macro '%s'", m->name);
            }
            quoted(call.values[t->param], out, &used, line, col);
            continue;
        }
        if (t->param >= 0) {
            lex_append(out, &used, " ", 1, line, col);
            lex_append(out, &used, call.values[t->param], strlen(call.values[t->param]), line, col);
        } else {
            lex_append(out, &used, t->text, t->len, line, col); /* spaces are tokens too */
        }
        while (i + 1 < n && parts[i + 1].paste) {
            glue(&call, &parts[++i], out, &used);
        }
    }
    return out;
}
