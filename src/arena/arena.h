#ifndef RATOS_ARENA_H
#define RATOS_ARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arena/colony.h"
#include "arena/world.h"

/* Rats: Arena, the simulation. Pure rules, no window and no RatVM: the
 * world only changes through arena_resolve, which takes one intent per
 * unit, checks it against the state at the start of the turn and
 * resolves every unit at the same time. Who decided the intents (the
 * player's program, the bugs' instinct, a replay) does not matter here.
 * Randomness comes only from the seeded generator inside the state, so
 * the same seed and the same intents always give the same match.
 *
 * Order of a turn:
 *   1. invalid intents are refused, with the reason;
 *   2. bites (attacks) land together, from the positions before moving;
 *   3. moves: two units that want the same cell, or to swap cells, all
 *      stay; a unit that stays blocks whoever wanted its cell;
 *   4. gathering: a deposit with fewer bytes than gatherers serves them
 *      in an order that rotates every turn, so nobody always wins;
 *   5. delivering to the nest; bugs next to the nest eat stored bytes;
 *   6. deaths, new bugs, what the colony can see, and the outcome.
 *
 * A battle puts two colonies on the same map under the same rules, each
 * with its own nest, stock, fog and program. It adds construction,
 * recruiting, research and upkeep (colony.c) and, if asked for, the
 * consequences of a program's faults (faults.c). It is played in rounds:
 * when one turns, something happens to the map, to both sides alike
 * (rounds.c). Rats standing
 * in a pattern can cast a spell, which always costs something too
 * (spells.c). Thinking is paid for as well (thinking.c), and so is moving
 * about (effort.c); each class of rat has something only it can do
 * (classes.c). Works cost wood, stone and scrap besides bytes
 * (materials.c), a workshop turns them into things rats wear (crafts.c),
 * and more of those lie about the map or fall from the dead (gear.c),
 * a colony may take up a vocation (vocations.c), and there is more than
 * one way to win (victory.c). A run is a battle in which the colony
 * starts with little and the player writes code every round (run.h). */

/* A scenario: a map drawn in characters plus the rules of the match.
 *   '#' wall   '.' floor   '*' deposit (amount bytes)   'N' nest
 *   'r' a worker rat on floor   'b' where bugs come out (floor)
 *   'X' the cell to reach (floor)   'B' a bug there from the start
 *   'M' a bag, 'L' a lamp and 'V' a fan lying on floor
 *   '^' a glue trap on floor, known to the player from the start */
typedef struct {
    const char *id;
    const char *const *rows;
    int deposit_amount;
    GoalKind goal_kind;
    int goal;             /* ignored by GOAL_REACH */
    int max_turns;
    int bug_first_turn;   /* 0: no bugs */
    int bug_every;
    int bug_max;          /* alive at the same time */
    bool rounds;          /* turns the rounds on, as supply fields have them */
    RoundKind first_event; /* CALM: the seed draws them as usual */
} ArenaScenario;

bool arena_load(Arena *a, const ArenaScenario *sc, uint32_t seed);

int dir_dx(int dir);
int dir_dy(int dir);
const Unit *arena_unit_by_id(const Arena *a, int id);
int arena_unit_at(const Arena *a, int x, int y);   /* index of a living unit, or -1 */
bool arena_in_bounds(const Arena *a, int x, int y);

/* What the bugs want to do this turn: deterministic instinct. */
void arena_bug_intents(const Arena *a, Intent intents[ARENA_MAX_UNITS]);

/* Checks one intent against the current state. */
ArenaRefusal arena_check(const Arena *a, int unit_index, const Intent *in);

/* Resolves one turn. intents are indexed like a->units. */
void arena_resolve(Arena *a, const Intent intents[ARENA_MAX_UNITS], ArenaLog *log);

/* Charge earned now and then by a program that thinks little; one that
 * thinks very little also earns a byte: the cycles left over go to work. */
#define THRIFT_SOME 1
#define THRIFT_MUCH 2

/* What a whole colony asks for in a turn, besides its rats' actions. */
typedef struct {
    int recruit;        /* a Kind, 0 for nobody */
    int research;       /* a Tech + 1, 0 for nothing */
    int line;
    int cast;           /* a Spell */
    int thrift;         /* how little its rats thought: 0, THRIFT_SOME or THRIFT_MUCH */
    int craft;          /* an Item */
    int adopt;          /* a Vocation */
    bool sorted;        /* on_craft left the pieces in order... */
    int sort_steps;     /* ...and took this many steps */
    int held;           /* ints of the archive in use */
} ColonyOrder;

/* Everything that decides a turn. The same inputs from the same start
 * always give the same match: that is what a replay is. */
typedef struct {
    Intent intents[ARENA_MAX_UNITS];
    ColonyOrder orders[COLONIES];
    int stumbled;             /* the rival's rewrite did not build: stopped for so many turns */
    uint8_t faults[ARENA_MAX_UNITS]; /* FaultEffect + 1 */
    uint8_t leaks[ARENA_MAX_UNITS];  /* blocks lost this turn */
    uint8_t takes[ARENA_MAX_UNITS];  /* 1: wants what lies under it */
    uint16_t steps[ARENA_MAX_UNITS]; /* each rat's program took */
    uint8_t pick[COLONIES];   /* the card taken before this turn */
} TurnInput;

void arena_resolve_turn(Arena *a, const TurnInput *in, ArenaLog *log);

/* --- battles --- */

typedef enum { TERRAIN_PLAIN, TERRAIN_CAVES, TERRAIN_RUINS, TERRAIN_COUNT } Terrain;

/* What a colony brings from earlier battles. */
typedef struct {
    int bytes;            /* besides those everyone starts with */
    unsigned techs;       /* bit t: it already knows Tech t */
    bool forecast;        /* it is told what the next round brings, even without a radar */
} HeadStart;

/* How often whoever runs the rival's program gets it wrong. */
typedef struct {
    int wrong;            /* in a hundred orders given to its rats */
    int broken;           /* in a hundred rounds: a rewrite that does not build */
    int turns;            /* stopped, then */
    int reaction;         /* turns until its program is told of a new round */
    int lost;             /* in a hundred tasks of a run: it never understands the rule */
    int writing;          /* turns to write the task, when it does */
} RivalSlips;

/* How often the map changes by itself. */
typedef enum { PACE_STILL, PACE_CALM, PACE_NORMAL, PACE_WILD, PACE_COUNT } Pace;

typedef struct {
    int size;             /* 12, 32 or 64 */
    Terrain terrain;
    bool faults;
    bool legacy; /* v1 saves, occupying existing padding */
    uint8_t classic, lesson; /* classic 1 to 4 for older replays and frozen adaptation in former padding */
    Pace pace;
    HeadStart start[COLONIES]; /* all zero: the same for both */
    bool run;             /* pace and faults do not matter then */
    bool six_kinds;       /* a run saved when there were six kinds of task */
    uint32_t luck;        /* another number, other cards and tasks on the same map */
} BattleSetup;

/* A map from a seed: the same for both colonies, seen from opposite
 * corners, with every deposit and nest within reach. */
void arena_generate(Arena *a, const BattleSetup *setup, uint32_t seed);

#endif
