#ifndef RATOS_ARENA_H
#define RATOS_ARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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
 *   6. deaths, new bugs, what the colony can see, and the outcome. */

#define ARENA_MAX_W 24
#define ARENA_MAX_H 24
#define ARENA_MAX_UNITS 24
#define ARENA_MEMORY 8        /* ints each rat keeps between turns */
#define ARENA_MAX_EVENTS 96
#define ARENA_MAX_SPAWNS 4
#define ARENA_VISION 3        /* Manhattan distance a rat can see */

typedef enum { TILE_UNKNOWN = -1, TILE_FLOOR = 0, TILE_WALL, TILE_CRUMBS, TILE_NEST } Tile;
typedef enum { DIR_NORTH, DIR_EAST, DIR_SOUTH, DIR_WEST, DIR_COUNT } Dir;
typedef enum { SIDE_COLONY, SIDE_BUGS } Side;
typedef enum { ACT_NONE, ACT_MOVE, ACT_GATHER, ACT_DROP, ACT_ATTACK } ActionKind;
typedef enum { OUTCOME_RUNNING, OUTCOME_WON, OUTCOME_LOST_TIME, OUTCOME_LOST_COLONY } Outcome;

/* What wins a match. */
typedef enum {
    GOAL_STORE,   /* goal bytes in the nest */
    GOAL_REACH,   /* a rat on the marked cell */
    GOAL_DEFEAT,  /* goal bugs beaten */
} GoalKind;

typedef struct {
    ActionKind kind;
    int dir;
    int line;   /* source line that asked for it, 0 if none */
} Intent;

typedef struct {
    int id;           /* stable, never reused */
    Side side;
    bool alive;
    int x, y;
    int hp, max_hp;
    int cargo, cargo_max;
    int attack;
    int32_t memory[ARENA_MEMORY]; /* kept by the engine between turns */
    bool seen;        /* bugs: visible to the colony at the end of the last turn */
    /* totals, for the diagnostics */
    int gathered, delivered, invalid, blocked, damage_taken;
} Unit;

/* Everything that happened, with what caused it. The text is written
 * only when shown (arena_event_text), so it follows the language. */
typedef enum {
    EV_MOVED,
    EV_INVALID,          /* value: ArenaRefusal */
    EV_COLLISION,        /* other: a unit that wanted the same cell */
    EV_BLOCKED,          /* other: the unit that stayed in the cell */
    EV_SWAP,             /* other: the unit it tried to swap with */
    EV_GATHERED,
    EV_CONTESTED,        /* deposit ran out before this unit's turn */
    EV_DEPLETED,         /* x, y: the deposit that became floor */
    EV_INVENTORY_FULL,
    EV_DELIVERED,        /* value: bytes */
    EV_BITE,             /* unit bit other for value */
    EV_DIED,
    EV_EATEN,            /* a bug ate value stored bytes */
    EV_SPAWNED,
    EV_ENEMY_SEEN,       /* other: the bug, x, y where */
    EV_SCRIPT_ERROR,     /* set by the planner, not by the rules */
    EV_OUTCOME,          /* value: Outcome */
} EventKind;

typedef enum {
    REFUSE_NONE,
    REFUSE_BAD_DIR,
    REFUSE_WALL,
    REFUSE_EDGE,
    REFUSE_NOT_DEPOSIT,
    REFUSE_CARGO_FULL,
    REFUSE_NOT_NEST,
    REFUSE_CARGO_EMPTY,
    REFUSE_NO_TARGET,
    REFUSE_FRIENDLY,
    REFUSE_INTO_THING,    /* moving into a deposit or the nest */
} ArenaRefusal;

typedef struct {
    EventKind kind;
    int unit;     /* unit id, -1 for the world */
    int other;    /* unit id or -1 */
    int x, y;
    int value;
    int line;     /* source line of the intent, when it came from code */
} ArenaEvent;

typedef struct {
    ArenaEvent events[ARENA_MAX_EVENTS];
    int count;
    int dropped;  /* events that did not fit */
} ArenaLog;

typedef struct {
    int w, h;
    int8_t tile[ARENA_MAX_H][ARENA_MAX_W];
    uint8_t amount[ARENA_MAX_H][ARENA_MAX_W]; /* bytes left in a deposit */
    bool known[ARENA_MAX_H][ARENA_MAX_W];     /* seen by the colony at least once */
    int8_t seen[ARENA_MAX_H][ARENA_MAX_W];    /* the tile as the colony last saw it, or TILE_UNKNOWN */
    bool visible[ARENA_MAX_H][ARENA_MAX_W];   /* seen by the colony right now */
    Unit units[ARENA_MAX_UNITS];
    int unit_count;
    int next_id;
    int nest_x, nest_y;
    int spawn_x[ARENA_MAX_SPAWNS], spawn_y[ARENA_MAX_SPAWNS];
    int spawn_count;
    int bug_first_turn, bug_every, bug_max;
    int turn;          /* turns resolved so far */
    int max_turns;
    GoalKind goal_kind;
    int goal;          /* how many of what goal_kind counts */
    int target_x, target_y; /* GOAL_REACH: the marked cell; -1 without one */
    int defeated;      /* bugs */
    int stored;
    int eaten;
    uint32_t seed;
    uint32_t rng;
    Outcome outcome;
} Arena;

/* A scenario: a map drawn in characters plus the rules of the match.
 *   '#' wall   '.' floor   '*' deposit (amount bytes)   'N' nest
 *   'r' a worker rat on floor   'b' where bugs come out (floor)
 *   'X' the cell to reach (floor)   'B' a bug there from the start */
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

/* A fingerprint of the whole state, to compare runs. */
uint32_t arena_hash(const Arena *a);

/* Why an EV_INVALID was refused. */
void arena_refusal_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size);

/* One line that says what happened and why. */
void arena_event_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size);

int arena_colony_alive(const Arena *a);

/* How much of the goal is done, out of a->goal. */
int arena_progress(const Arena *a);

/* What should pause a semi-automatic run. */
enum {
    STOP_DAMAGE = 1 << 0,    /* a rat was bitten */
    STOP_ENEMY = 1 << 1,     /* a bug came into view */
    STOP_REFUSED = 1 << 2,   /* an action was refused */
    STOP_ERROR = 1 << 3,     /* a program failed */
    STOP_DEPLETED = 1 << 4,  /* a deposit ran dry */
    STOP_DELIVERED = 1 << 5, /* bytes reached the nest */
    STOP_END = 1 << 6,       /* the match ended */
};

/* The STOP_* flags that the events of one turn raise. Only events of
 * the colony count; the bugs' refused moves are their own business. */
unsigned arena_log_triggers(const Arena *a, const ArenaLog *log);

#endif
