#ifndef RATOS_LEXER_PARTS_H
#define RATOS_LEXER_PARTS_H

#include "vm/lexer.h"

#include <stdbool.h>
#include <stddef.h>

/* What the files of the lexer share: where it is reading, and the macros. */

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

#define LEX_CONDITIONS 32

typedef struct {
    bool taking;    /* this branch is read */
    bool taken;     /* some branch of this #if was */
    bool seen_else;
    int depth;      /* lex_depth when it began */
    int line, col;
} Condition;

extern int lex_argument_depth;
extern const char *lex_token_start;
extern const char *lex_src;
extern size_t lex_pos;
extern int lex_line;
extern int lex_col;
extern int lex_file;
extern int lex_depth;
extern Macro lex_macros[MAX_MACROS];
extern int lex_macro_count;
extern bool lex_seen_once[VM_MAX_FILES]; /* included files with #pragma once */
extern int lex_condition_depth;
int lex_take(void);
void lex_push(const char *text, int macro);
void lex_pop(void);
int lex_find_macro(const char *name, size_t length);
const char *lex_skip_blanks(const char *p);
size_t lex_name_length(const char *p);
void lex_define(const char *p, int line, int col);
void lex_undefine(const char *p);
void lex_skip_space(bool directives);
void lex_character(void);
bool lex_decimal(void);
void lex_number(void);
void lex_string(void);
const char *lex_substitute(const Macro *m, int line, int col);

static inline int lex_peek(void)
{
    return (unsigned char)lex_src[lex_pos];
}

static inline bool lex_is_alpha(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static inline bool lex_is_digit(int c)
{
    return c >= '0' && c <= '9';
}

#endif
