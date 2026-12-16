#ifndef RATOS_SHELL_LINE_H
#define RATOS_SHELL_LINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The line being typed at the prompt, with a cursor and the lines typed
 * before it. Pure logic: the terminal turns keys into these calls. */

#define LINE_BYTES 256
#define LINE_HISTORY 32

typedef struct {
    char text[LINE_BYTES];
    size_t at;                              /* the cursor, in bytes */
    char past[LINE_HISTORY][LINE_BYTES];    /* oldest first */
    int past_count;
    int recalled;                           /* steps back in the past; 0 is the line itself */
    char draft[LINE_BYTES];                 /* what was being typed before looking back */
} LineInput;

void line_insert(LineInput *l, uint32_t cp);
void line_backspace(LineInput *l);
void line_delete(LineInput *l);
void line_move(LineInput *l, int dir);      /* one character */
void line_home(LineInput *l);
void line_end(LineInput *l);
void line_set(LineInput *l, const char *text);

/* 1 goes to an older line, -1 to a newer one; past the newest, the
 * draft comes back. */
void line_recall(LineInput *l, int older);

/* Ends the line: out gets it, the past keeps it unless it is blank or
 * the same as the last one. */
void line_enter(LineInput *l, char out[LINE_BYTES]);

#endif
