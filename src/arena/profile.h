#ifndef RATOS_PROFILE_H
#define RATOS_PROFILE_H

#include "arena/bot.h"

/* Where a colony's program spent its steps in a turn, by function. */

typedef struct {
    const VmFunction *fn;
    int steps;        /* in its own lines, not in the functions it calls */
    int calls;        /* how many times it was called */
    int allocs;       /* heap blocks it asked for */
    int hot_line;     /* the most expensive of them */
    int hot_steps;
} ProfileRow;

/* Adds up the rats of a side, most expensive first. Returns how many
 * rows; total gets the steps of everyone. */
int profile_turn(const BotProgram *bot, const Arena *a, Side side, const BotReport reports[ARENA_MAX_UNITS],
                 ProfileRow out[VM_MAX_FUNCS], int *total);

/* Which rows to show. */
typedef enum { PROFILE_ALL, PROFILE_ALLOCS, PROFILE_HOT } ProfileFilter;

/* Keeps the rows of the filter: all, the ones that allocate, or the ones
 * with at least a tenth of the steps. out gets their indexes in rows, in
 * the same order; returns how many. */
int profile_keep(const ProfileRow *rows, int count, ProfileFilter which, int total, int *out);

#endif
