#ifndef RATOS_ROUND_WORDS_H
#define RATOS_ROUND_WORDS_H

#include "arena/bot.h"

/* What the round does to the code: the names that do not work now, or
 * cost more than they give, and the ones worth more than usual. The
 * editor lights them, so the map shows in the program. */

/* bot_words(), with HL_DOWN and HL_UP where the round asks for them.
 * Valid until the next call. */
const KnownWord *round_words(const Arena *a, int *count);

typedef struct {
    char word[32];
    char path[WT_PATH_BYTES];
    int line;
    int more;        /* other places where that happens */
} RoundHit;

/* The first place of the project that uses a name out of order this
 * round. False if there is none. */
bool round_hit(const Worktree *wt, const Arena *a, RoundHit *out);

#endif
