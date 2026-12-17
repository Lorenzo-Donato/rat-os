#ifndef RATOS_LEDGER_H
#define RATOS_LEDGER_H

#include "arena/match.h"

/* The player's colony in numbers, turn by turn and rat by rat: what came
 * in, what went out, and what each rat did with its turns. Everything is
 * read from the simulation; the lost turns are in waste.h. It can always
 * be made again from the inputs of the match. */

#define LEDGER_RATS 256   /* the first ones born; a match sees far fewer */

/* What a turn of a rat went to. */
typedef enum {
    DID_WALK, DID_HAUL /* gather and drop */, DID_WORK /* build, mend, dig... */, DID_FIGHT,
    DID_REST, DID_NOTHING /* asked for nothing, or it came to nothing */, DID_COUNT
} Did;

typedef struct {
    int id;
    Kind kind;            /* its trade now, or when it fell */
    bool alive;
    int born;             /* the turn */
    int turns;            /* alive */
    int did[DID_COUNT];
    int gathered, delivered, hurt;
} RatTally;

/* After a turn: totals so far, and what there was. The four materials are
 * counted together, as the prices count them. */
typedef struct {
    int stored;
    int goods[GOODS];
    int hauled, produced, spent; /* brought to the nest by rats, made by works, paid */
    int rats, works;
    int steps;
} LedgerTurn;

typedef struct {
    LedgerTurn at[MATCH_MAX_TURNS + 1];  /* 0: before the first turn */
    int last;
    RatTally rats[LEDGER_RATS];          /* in the order they were born */
    int rat_count;
} Ledger;

void ledger_start(Ledger *l, const Arena *a);
void ledger_note(Ledger *l, const Match *m);

/* From the start of the match to where it is, all over again: after a
 * match is taken up from an earlier turn, or from a save. */
void ledger_rebuild(Ledger *l, const Match *m);

/* Between two turns: all that reached the nest, whatever its source. What
 * rats did not haul nor works make came as prizes and spoils; below zero,
 * something was taken away. */
int ledger_income(const Ledger *l, int from, int to);

/* NULL if it is not there. */
const RatTally *ledger_rat(const Ledger *l, int id);

/* Of a hundred turns alive, how many it walked, hauled, worked or fought. */
int ledger_busy(const RatTally *r);

#endif
