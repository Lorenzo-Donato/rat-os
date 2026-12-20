#ifndef RATOS_HIGHLIGHT_H
#define RATOS_HIGHLIGHT_H

#include "core/buffer.h"

/* What each piece of a line of C is, for the editor's colors, the manual
 * and the conveniences that must leave comments and strings alone. */

typedef enum {
    HL_TEXT,
    HL_KEYWORD,
    HL_COMMENT,
    HL_STRING,
    HL_NUMBER,
    HL_PREPROC,
    HL_API,    /* from here on, names of the game: see KnownWord.tone */
    HL_MOVE,   /* the Arena's operations, with the colors they have on the map */
    HL_CARGO,
    HL_FIGHT,
    HL_DOWN,   /* does not work this round, or costs more than it gives */
    HL_UP,     /* worth more than usual this round */
    HL_GOAL,   /* the function the exercise asks for */
} Highlight;

/* A name the editor knows: a function of the game, a constant... */
typedef struct {
    const char *name;
    const char *usage;  /* "look(x, y)"; for a function the program writes and
                         * the game calls, all of it, with $ where the cursor
                         * goes; NULL if there is nothing to say */
    Highlight tone;     /* HL_API or one of the operations */
} KnownWord;

/* Classifies every byte of one line into out. in_comment carries a block
 * comment from the line above and is updated for the line below. */
void highlight_line(const char *line, unsigned char *out, bool *in_comment, const KnownWord *words, int word_count);

/* The kind of text being written at a position: HL_STRING between the
 * quotes, HL_COMMENT inside a comment. */
Highlight highlight_at(const Buffer *buf, TextPos at);

int highlight_keyword_count(void);
const char *highlight_keyword(int i);

#endif
