#ifndef RATOS_SIGNS_H
#define RATOS_SIGNS_H

#include "arena/world.h"

/* What the player's colony has shown it can do, in numbers a TODO can be
 * checked against: "more than 3 rats", "the rat has seen 20 cells". Each
 * keeps its highest value, so what was reached stays reached. */
typedef enum {
    SIGN_NONE,
    SIGN_CELLS,      /* different cells its rats have stood on */
    SIGN_GATHERED,   /* bytes picked up */
    SIGN_STORED,     /* bytes in the nest */
    SIGN_BEATEN,     /* bugs and rivals */
    SIGN_STAGES,     /* of a goal told in stages: arena_progress */
    SIGN_RATS,       /* alive at the same time */
    SIGN_SOLDIERS,   /* the same, of that class */
    SIGN_WORKS,      /* finished and standing */
    SIGN_NOTES,      /* places of the board in use */
    SIGN_WOOD,       /* brought to the nest */
    SIGN_PACKED,     /* the largest number on the board: two in one are large */
    SIGNS
} Sign;

/* What shows that a TODO works. */
typedef struct {
    Sign sign;
    int goal;
} SignGoal;

typedef struct {
    int most[SIGNS];
    bool stood[ARENA_MAX_H][ARENA_MAX_W];
} Signs;

/* After each turn. */
void signs_note(Signs *s, const Arena *a);

bool signs_met(const Signs *s, SignGoal g);

#endif
