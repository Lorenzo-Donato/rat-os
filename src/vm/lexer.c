#include "vm/lexer.h"

#include <string.h>

#include "vm/lexer_parts.h"

typedef struct {
    const char *src;
    size_t pos;
    int line;
    int col;
    int file;
    int macro;      /* being replaced by its text, or -1 */
} LexFrame;

static int expansion_count;

int lex_argument_depth;
const char *lex_token_start;
const char *lex_src;
size_t lex_pos;
int lex_line;
int lex_col;
int lex_file;
static LexFrame lex_stack[LEX_DEPTH];
int lex_depth;
static int lex_macro;        /* whose text is being read, or -1 */
static int lex_use_line, lex_use_col; /* where the outermost macro was used */
Macro lex_macros[MAX_MACROS];
int lex_macro_count;
bool lex_seen_once[VM_MAX_FILES]; /* included files with #pragma once */

int lex_condition_depth;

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
    lex_src = vm_src.texts[file];
    lex_pos = 0;
    lex_line = 1;
    lex_col = 1;
    lex_file = file;
    lex_depth = 0;
    lex_macro = -1;
    expansion_count = 0;
    lex_argument_depth = 0;
    lex_macro_count = 0;
    lex_condition_depth = 0;
    memset(lex_seen_once, 0, sizeof lex_seen_once);
}

int lex_take(void)
{
    int c = lex_peek();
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

/* Reads from text until it ends, then goes on from here. */
void lex_push(const char *text, int macro)
{
    lex_stack[lex_depth++] = (LexFrame){lex_src, lex_pos, lex_line, lex_col, lex_file, lex_macro};
    lex_src = text;
    lex_pos = 0;
    lex_line = 1;
    lex_col = 1;
    lex_macro = macro;
}

void lex_pop(void)
{
    if (lex_macro >= 0) {
        lex_macros[lex_macro].busy = false;
    }
    LexFrame *f = &lex_stack[--lex_depth];
    lex_src = f->src;
    lex_pos = f->pos;
    lex_line = f->line;
    lex_col = f->col;
    lex_file = f->file;
    lex_macro = f->macro;
}

/* The name just read may stand for a text. */
static bool enter_macro(void)
{
    int m = lex_find_macro(vm_tok.text, strlen(vm_tok.text));
    if (m < 0 || lex_macros[m].busy) {
        return false;
    }
    if (lex_depth == LEX_DEPTH) {
        vm_fail_at(vm_tok.line, vm_tok.col, "#define aninhado demais em '%s'", lex_macros[m].name);
    }
    int line = vm_tok.line, col = vm_tok.col;
    const char *text = lex_macros[m].text;
    if (lex_macros[m].arity >= 0) {
        /* Look through comments and an alias ending in this name. */
        lex_skip_space(false);
        if (lex_peek() != '(') return false;
        text = lex_substitute(&lex_macros[m], line, col);
    }
    if (++expansion_count > MAX_EXPANSIONS) {
        vm_fail_at(line, col, "expansões de macro demais (limite de %d)", MAX_EXPANSIONS);
    }
    lex_use_line = line;
    lex_use_col = col;
    lex_macros[m].busy = true;
    lex_push(text, m);
    return true;
}

bool vm_before_colon(void)
{
    lex_skip_space(false);
    return lex_peek() == ':';
}

void vm_next_token(void)
{
restart:
    lex_skip_space(true);
    lex_token_start = lex_src + lex_pos;
    vm_tok.file = lex_file;
    vm_tok.line = lex_macro >= 0 ? lex_use_line : lex_line;
    vm_tok.col = lex_macro >= 0 ? lex_use_col : lex_col;
    vm_tok.text[0] = 0;
    vm_tok.decimal = vm_tok.single = false;
    vm_tok.unsigned_num = vm_tok.long_num = false;
    vm_tok.str[0] = 0;
    vm_tok.str_length = 0;
    int c = lex_peek();
    if (c == 0) {
        vm_tok.kind = TK_EOF;
        return;
    }
    if (lex_is_alpha(c)) {
        size_t n = 0;
        while (lex_is_alpha(lex_peek()) || lex_is_digit(lex_peek())) {
            if (n + 1 >= sizeof vm_tok.text) {
                vm_fail_at(vm_tok.line, vm_tok.col, "nome longo demais");
            }
            vm_tok.text[n++] = (char)lex_take();
        }
        vm_tok.text[n] = 0;
        vm_tok.kind = TK_IDENT;
        if (enter_macro()) goto restart;
        return;
    }
    if (lex_is_digit(c) || (c == '.' && lex_is_digit(lex_src[lex_pos + 1]))) {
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

    if ((c == '<' || c == '>') && lex_src[lex_pos + 1] == c && lex_src[lex_pos + 2] == '=') {
        memcpy(vm_tok.text, lex_src + lex_pos, 3);
        vm_tok.text[3] = 0;
        lex_take();
        lex_take();
        lex_take();
        vm_tok.kind = TK_PUNCT;
        return;
    }
    static const char *two[] = {"==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%=",
                                "->", "<<", ">>", "&=", "|=", "^="};
    for (size_t i = 0; i < sizeof two / sizeof two[0]; i++) {
        if (lex_src[lex_pos] == two[i][0] && lex_src[lex_pos + 1] == two[i][1]) {
            lex_take();
            lex_take();
            memcpy(vm_tok.text, two[i], 3);
            vm_tok.kind = TK_PUNCT;
            return;
        }
    }
    if (strchr("(){}[];,=+-*/%<>!&?:.|^~", c) != NULL) {
        lex_take();
        vm_tok.text[0] = (char)c;
        vm_tok.text[1] = 0;
        vm_tok.kind = TK_PUNCT;
        return;
    }
    vm_fail_at(vm_tok.line, vm_tok.col, "caractere desconhecido '%c'", c);
}
