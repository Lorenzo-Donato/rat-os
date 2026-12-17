#ifndef RATOS_REACTIONS_H
#define RATOS_REACTIONS_H

#include "arena/match.h"

/* What the game told the player's program, and what went by because there
 * was no function to tell. It is how a program that runs alone shows how
 * much of the match it can answer. */

typedef struct {
    uint16_t heard, missed;   /* calls */
} Told;

typedef struct {
    Told at[MATCH_MAX_TURNS + 1][CB_COUNT];
    int last;
} Reactions;

void reactions_start(Reactions *r);
void reactions_note(Reactions *r, const Match *m);  /* after a turn */
void reactions_cut(Reactions *r, int turn);         /* the match goes on from there */

/* The notice that an event sends to a side's program, or CB_COUNT. */
Callback notice_of(const Arena *a, const ArenaEvent *ev, Side side);

/* From one turn to another, both included. */
Told reactions_sum(const Reactions *r, Callback cb, int from, int to);

/* The notices: what the game calls only when something happens. Returns
 * how many there are; i from 0. */
int notice_count(void);
Callback notice_at(int i);

/* The one that went by the most without an answer, the colony's before
 * a rat's; false if none did. */
bool reactions_worst(const Reactions *r, int from, int to, Callback *cb, int *times);

#endif
