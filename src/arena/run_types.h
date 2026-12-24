#ifndef RATOS_RUN_TYPES_H
#define RATOS_RUN_TYPES_H

#include <stdint.h>

/* What a run keeps inside the state of the match. The functions are in
 * run.h.
 *
 * A run is a battle in five rounds. The colony starts with a small
 * language and takes up one module between rounds, out of a few that are
 * drawn: each lets it use words it could not. Every round also has a task
 * on the map, the same for both sides, with a prize. What the task asks
 * for is told to the person, never to the program: mark_value() gives the
 * numbers, and only someone who read the rule knows what to do with them.
 * So nobody writes the program once and watches. */

#define RUN_ROUNDS 5
#define RUN_CARDS 3
#define RUN_OFFERS 3       /* rounds 2, 3 and 4 begin with a choice */

/* In the order in which the game calls them for a rat: what is urgent or
 * rare first, what keeps a rat busy all day last. */
typedef enum {
    MOD_NONE,
    MOD_SPELLS, MOD_MONUMENT, MOD_WALLS, MOD_BARRACKS, MOD_WORKSHOP, MOD_INNS, MOD_LIBRARY, MOD_SCHOOL,
    MOD_TUNNELS, MOD_ATLAS,
    MOD_COUNT
} Module;
#define MODULE_BIT(m) (1u << (m))
#define CARD_BYTES (RUN_CARDS + 1) /* picked instead of a module: a few bytes */

typedef enum {
    TASK_NONE,
    TASK_SEQUENCE,    /* press the marks in an order */
    TASK_SIEVE,       /* press only some of them */
    TASK_VAULT,       /* press them all in the same turn */
    TASK_CLOCK,       /* press them only on certain turns */
    TASK_SUPPLY,      /* take a material to them */
    TASK_RAIN,        /* stay away from some cells */
    TASK_PAIR,        /* press, together, the two that add up to a number */
    TASK_WATCH,       /* keep a rat on each for some turns */
    TASK_MODULE,      /* use the module taken last, on certain turns */
    TASK_KINDS
} TaskKind;

/* Which marks count, by their number. */
typedef enum { WANT_ALL, WANT_EVEN, WANT_ODD, WANT_THREES, WANT_BIG, WANT_LEANING, WANT_COUNT } Want;
/* What comes first. */
typedef enum { FIRST_ANY, FIRST_SMALL, FIRST_LARGE, FIRST_LAST_DIGIT, FIRST_DIGIT_SUM, FIRST_COUNT } First;

#define DECK_NINE (1u << 31) /* above the bits that are drawn */
#define TASK_MARKS 6
#define RAIN_SPARES 6      /* hits a colony may take and still win the prize */

typedef struct {
    TaskKind kind;
    Want want;
    First first;
    int every, rest;       /* of the turn, to press; every 0: any turn */
    int across, down;      /* the rain: (across*x + down*y + turn) % every == rest */
    int goods;             /* a Matter; the sum of a pair, the turns of a watch, the uses of a module */
    int marks;
    int x[TASK_MARKS], y[TASK_MARKS]; /* the player's; the rival's are mirrored */
    int value[TASK_MARKS]; /* the number on it; what a supply asks for */
    int prize;             /* bytes, for the first to solve it; half for the other */
    int begins, ends;      /* turns of the rain */
} Task;

/* How far a colony went in a run. */
typedef struct {
    unsigned modules;      /* MODULE_BITs */
    int offer[RUN_CARDS];  /* Modules to choose from; MOD_NONE where there is no card */
    int seals;             /* tasks solved */
    int lit[TASK_MARKS];   /* marks done; in a supply, what was brought; in a watch, turns in a row; [0]: uses of the module */
    int solved;            /* the turn, 0 if it is not */
    int slips;             /* wrong presses, or hits of the rain, in this round */
    unsigned rounds;       /* bit r: round r's task was solved */
    int took[RUN_ROUNDS];  /* the Module picked when round r began; MOD_NONE: bytes, or no choice */
} RunSide;

#endif
