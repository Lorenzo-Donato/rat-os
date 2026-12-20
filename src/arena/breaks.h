#ifndef RATOS_BREAKS_H
#define RATOS_BREAKS_H

#include "arena/bot.h"

/* Breakpoints: lines that stop the match at the end of the turn in which
 * a rat runs them. A turn is decided whole, so the match stops between
 * turns, and the step by step of F3 opens at the line. */

#define BREAKS_MAX 16
#define BREAKS_WATCH_MAX 4

/* A region of memory watched between turns: positions of a rat's memory
 * or of the shared board. */
typedef struct {
    bool shared;
    int from, to;
} MemWatch;

typedef struct {
    struct {
        char path[WT_PATH_BYTES];
        int line;
    } at[BREAKS_MAX];
    int count;
    MemWatch watch[BREAKS_WATCH_MAX];
    int watch_count;
} Breaks;

typedef struct {
    int which;        /* index in Breaks */
    int unit;         /* index of the rat */
    int step;         /* of its trail; -1 if the trail is shorter */
    const char *vars; /* the variables then; "" if not known */
} BreakHit;

/* Puts or takes one away. False if there is no room. */
bool breaks_toggle(Breaks *b, const char *path, int line);

/* Watches a region of the rat's memory or of the board, or stops watching
 * it if the same one is there. False if there is no room. */
bool breaks_watch(Breaks *b, bool shared, int from, int to);
void breaks_unwatch(Breaks *b);

/* Lines were added (by > 0) or removed below a line: what is under them
 * moves along. */
void breaks_shift(Breaks *b, const char *path, int line, int by);

/* The lines marked in a file. Returns how many. */
int breaks_in(const Breaks *b, const char *path, int out[BREAKS_MAX]);

/* Search the stored trace, excluding from. Use -1 to start before it.
 * Repeated visits to a loop body are distinct stops. */
int breaks_trace(const VmResult *vm, const int *lines, int count, int from, bool backward);

/* The first rat of the colony that ran a marked line in the last turn. */
bool breaks_hit(const Breaks *b, const BotProgram *bot, const Arena *a, const BotReport reports[ARENA_MAX_UNITS], BreakHit *out);

#endif
