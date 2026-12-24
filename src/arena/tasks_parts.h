#ifndef RATOS_TASKS_PARTS_H
#define RATOS_TASKS_PARTS_H

#include "arena/arena.h"

/* What the files of the tasks share. */

/* The task of a round. Both colonies get the same one, mirrored; the first
 * to solve it takes the whole prize, the other half of it.
 *
 * Most tasks are marks on the floor with a number on each, and a rat that
 * stands on one calls press(). Which marks count, in what order and when
 * is the rule, and it is written for the person (task_rule): a program
 * only gets the numbers. Pressing wrong puts every mark out and costs a
 * point of health, so trying everything is worse than reading. */

enum {
    MARK_NEAR = 3,          /* from the nest */
    MARK_FAR = 9,           /* steps on foot */
    MARK_APART = 2,
    PLACE_TRIES = 600,
    NUMBER_TRIES = 400,
    RAIN_WARNING = 12,      /* turns to write the code and get away */
    RAIN_LASTS = 14,
    SLIP_HURTS = 1,
    WATCH_TURNS = 6,        /* and one more for each round */
    MODULE_USES = 2,
};

/* Counts this turn's use of the module; true when there were enough. */
bool task_proof(Arena *a, Side side, const Intent *acts, ArenaLog *log);

#endif
