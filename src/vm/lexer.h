#ifndef RATOS_VM_LEXER_H
#define RATOS_VM_LEXER_H

#include "vm/source.h"

/* Internal to the RatVM: turns a file, and the headers it includes, into
 * tokens. vm_tok is the current one; the parser looks one token ahead. */

typedef enum { TK_EOF, TK_IDENT, TK_NUM, TK_STR, TK_PUNCT } TokKind;

typedef struct {
    TokKind kind;
    int file;
    int line;
    int col;
    char text[32];  /* identifier, number digits or punctuation */
    bool unsigned_num, long_num;
    bool decimal, single;
    double real;
    int32_t num;    /* of a number or a character */
    char str[256];  /* decoded string literal, which may have a \0 inside */
    int str_length; /* without the \0 at its end */
} Token;

extern Token vm_tok;

void vm_lex_start(int file);
void vm_next_token(void);
bool vm_before_colon(void); /* a ':' follows the current token */

/* An error in the file of the current token. */
RATOS_NORETURN void vm_fail_at(int line, int col, const char *fmt, ...);

#endif
