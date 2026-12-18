#ifndef RATOS_CHRONICLE_H
#define RATOS_CHRONICLE_H

#include "arena/feedback.h"
#include "arena/match.h"

/* The story of a battle in numbers: how both colonies stood after every
 * turn and what happened in it. From here the replay draws the curve,
 * jumps to the turns that matter and says where the lead was lost. */

typedef enum {
    MARK_LOSS = 1 << 0,      /* a rat of the player's died */
    MARK_RUIN = 1 << 1,      /* a work of the player's, or its nest, fell */
    MARK_FAULT = 1 << 2,     /* the player's program broke */
    MARK_HEAT = 1 << 3,      /* a rat of the player's overheated */
    MARK_ROUND = 1 << 4,     /* the map turned */
    MARK_BUILT = 1 << 5,     /* a work of the player's was finished */
    MARK_STRIKE = 1 << 6,    /* the rival lost a rat or a work in sight */
} Mark;

typedef struct {
    int score, gathered, produced, lost, wasted, faults; /* so far */
} Standing;

typedef struct {
    Standing side[COLONIES];
    RoundKind round;
    unsigned marks;
    BattleFeedback feedback;
} TurnNote;

typedef struct {
    TurnNote at[MATCH_MAX_TURNS + 1];   /* 0: before the first turn */
    int last;
} Chronicle;

void chronicle_start(Chronicle *c, const Arena *a);
void chronicle_note(Chronicle *c, const Match *m);  /* after a turn */
void chronicle_cut(Chronicle *c, int turn);         /* the match goes on from there */

/* Points ahead of the rival after a turn. */
int chronicle_lead(const Chronicle *c, int turn);

/* The turn when the rival passed and was never caught again; 0 if the
 * player ended ahead, or was never ahead. */
int chronicle_turning(const Chronicle *c);

/* The next turn that matters, forwards (1) or backwards (-1); the same
 * one if there is none. */
int chronicle_moment(const Chronicle *c, int turn, int dir);

/* What most made the difference between two turns. */
typedef enum { WHY_FAULTS, WHY_LOSSES, WHY_PRODUCED, WHY_GATHERED, WHY_WASTED, WHY_EVEN } Why;

typedef struct {
    Why why;
    bool ahead;         /* it was in the player's favour */
    int lead;           /* points won, or lost, in between */
    int mine, theirs;   /* of what the reason counts */
} Reason;

Reason chronicle_reason(const Chronicle *c, int from, int to);

#endif
