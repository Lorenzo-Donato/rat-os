#ifndef RATOS_CODE_TEXT_H
#define RATOS_CODE_TEXT_H

#include <stddef.h>

/* C the game hands over or shows is the same in both languages; only what
 * its comments say is written twice, side by side, and the player's
 * language picks one when the text is made. With the marks inside a
 * comment, the text as it is still compiles. */
#define TWO(pt, en) "\1" pt "\2" en "\3"

typedef struct {
    char *out;
    size_t size, used;
} CodeText;

/* Text goes into out, with as much as fits. */
CodeText code_text(char *out, size_t size);
void code_put(CodeText *t, const char *text);
void code_put_n(CodeText *t, const char *text, size_t n); /* as it is, no TWO in it */

#endif
