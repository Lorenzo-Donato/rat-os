#ifndef RATOS_ARENA_H
#define RATOS_ARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arena/run_types.h"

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

#define ARENA_MAX_W 64
#define ARENA_MAX_H 64
#define ARENA_MAX_UNITS 64
#define ARENA_MAX_BUILDINGS 64
#define ARENA_MAX_POPULATION 24 /* of one colony */
#define ARENA_SHARED 256        /* ints a colony's rats share */
#define ARENA_SHARED_MAX 1024   /* with archives: see archive.c */
#define ARENA_MEMORY 8        /* ints each rat keeps between turns... */
#define ARENA_MEMORY_MAX 24   /* ...and with the best notebook: see gear.c */
#define ARENA_MAX_FINDS 48    /* items lying about */
#define ARENA_MAX_TRAPS 64    /* hidden or known, set by the map or by a colony */
#define ARENA_MAX_EVENTS 256
#define ARENA_MAX_SPAWNS 4
#define ARENA_VISION 3        /* Manhattan distance a rat can see */
#define ARENA_STEPS 6000      /* of the RatVM a rat may take in a turn, on a small map */
#define HEAT_MAX 100          /* a rat that gets here loses a turn */

typedef enum { TILE_UNKNOWN = -1, TILE_FLOOR = 0, TILE_WALL, TILE_CRUMBS, TILE_NEST,
               TILE_BUILDING, TILE_CORRUPT, TILE_RIVAL_NEST /* only in what a colony saw */,
               TILE_GROVE, TILE_HEAP } Tile;
typedef enum { DIR_NORTH, DIR_EAST, DIR_SOUTH, DIR_WEST, DIR_COUNT } Dir;
typedef enum { SIDE_COLONY, SIDE_RIVAL, SIDE_BUGS } Side; /* the first two index Arena.colony */
#define COLONIES 2
typedef enum { ACT_NONE, ACT_MOVE, ACT_GATHER, ACT_DROP, ACT_ATTACK, ACT_BUILD, ACT_REPAIR, ACT_DIG,
               ACT_TRAIN, ACT_SALVAGE, ACT_EQUIP, ACT_HAND, ACT_PRESS /* the mark it stands on */,
               ACT_STAY, ACT_DISARM, ACT_SET_TRAP, ACT_REINFORCE } ActionKind;
typedef enum { OUTCOME_RUNNING, OUTCOME_WON, OUTCOME_LOST_TIME, OUTCOME_LOST_COLONY,
               OUTCOME_LOST_RIVAL, OUTCOME_DRAW } Outcome;

/* What wins a match. */
typedef enum {
    GOAL_STORE,   /* goal bytes in the nest */
    GOAL_REACH,   /* a rat on the marked cell */
    GOAL_DEFEAT,  /* goal bugs beaten */
    GOAL_RIVAL,   /* outdo or knock out the other colony */
    GOAL_FORTIFY, /* replace the enemy tower and brace the new one */
    GOAL_GUARD,   /* wear the bag and guard the corridor */
    GOAL_SUPPLY,  /* deliver supplies and recruit before the next round */
    GOAL_RECOVER, /* deliver on an empty breath before gathering again */
} GoalKind;

/* What can be built and who can be recruited share one numbering, so a
 * program can ask the price of either. */
typedef enum {
    KIND_NONE,
    BUILD_STORE, BUILD_FARM, BUILD_TOWER, BUILD_BARRACKS, BUILD_LAB, BUILD_RADAR, BUILD_FENCE,
    BUILD_INN, BUILD_PIPE, BUILD_CLINIC, BUILD_KITCHEN, BUILD_WORKSHOP, BUILD_ARCHIVE, BUILD_MONUMENT,
    BUILD_END,
    UNIT_WORKER = BUILD_END, UNIT_SCOUT, UNIT_SOLDIER, UNIT_ENGINEER, UNIT_CARRIER, UNIT_MEDIC,
    UNIT_SLINGER, UNIT_MINER,
    KIND_END
} Kind;

/* What a rat can carry and a nest can keep. */
typedef enum { MAT_BYTES, MAT_WOOD, MAT_STONE, MAT_SCRAP, MAT_COUNT } Matter;
#define GOODS (MAT_COUNT - 1) /* all but bytes */

/* What something costs, or what a nest holds. */
typedef struct {
    int of[MAT_COUNT];
} Price;

/* Worn by a rat, one at a time. Workshops make the first ones; the others
 * are only found. */
typedef enum { ITEM_NONE, ITEM_BAG, ITEM_BLADE, ITEM_ARMOR, ITEM_BOOTS, ITEM_LAMP,
               ITEM_FAN, ITEM_FLASK, ITEM_NOTES, ITEM_COUNT } Item;
#define ITEMS_MADE ITEM_FAN /* those before it */
#define QUALITIES 4 /* 0: plain; 1 to 3: fine, as good as the workshop's level */

/* Taken up once, early on: better at something, worse at something else. */
typedef enum { VOCATION_NONE, VOCATION_FORESTERS, VOCATION_MASONS, VOCATION_TINKERS, VOCATION_SCHOLARS,
               VOCATION_RAIDERS, VOCATION_COUNT } Vocation;

/* How a battle was decided. */
typedef enum { WAY_WORTH, WAY_FORCE, WAY_MONUMENT, WAY_KNOWLEDGE, WAY_ECONOMY, WAY_TERRITORY, WAY_COUNT } Way;

typedef enum { TECH_MAP, TECH_CHEEKS, TECH_TEETH, TECH_CLOCK, TECH_COUNT } Tech;

/* What a round brings. The same happens to both halves of the map. */
typedef enum {
    ROUND_CALM,
    ROUND_CAVE_IN,    /* floor becomes wall */
    ROUND_OPENING,    /* wall becomes floor */
    ROUND_FEAST,      /* new deposits */
    ROUND_DROUGHT,    /* farms give nothing */
    ROUND_BLACKOUT,   /* few steps to think */
    ROUND_JAMMING,    /* nearest and route do not answer */
    ROUND_COLD,       /* upkeep doubles; inns help */
    ROUND_SWARM,      /* bugs come out */
    ROUND_SALE,       /* one kind of building at half price */
    ROUND_KINDS
} RoundKind;

/* Cast by rats standing in a pattern, for a while or at once. Each one
 * helps with something and gets in the way of something else. */
typedef enum {
    SPELL_NONE,
    SPELL_FLOW,       /* three in a line: gathers double, hurts more */
    SPELL_RUSH,       /* three in a diagonal: bites harder, does not gather */
    SPELL_SHIELD,     /* three in a corner: takes less damage, does not attack */
    SPELL_SWEEP,      /* four in a square: cleans everything, and the colony stops */
    SPELL_FORK,       /* a T of four: one more rat, and double upkeep */
    SPELL_COUNT
} Spell;

typedef struct {
    ActionKind kind;
    int dir;
    int line;   /* source line that asked for it, 0 if none */
    int what;   /* ACT_BUILD, ACT_TRAIN: a Kind; ACT_EQUIP: an Item; ACT_SET_TRAP: a TrapKind */
} Intent;

typedef struct {
    int id;           /* stable, never reused */
    Side side;
    Kind kind;
    bool alive;
    int x, y;
    int hp, max_hp;
    int cargo, cargo_max;
    Matter load;    /* what the cargo is */
    int breath;       /* spent by moving and working: see effort.c; 0 outside battles */
    Item item;        /* what it wears */
    int quality;
    int attack;
    int32_t memory[ARENA_MEMORY_MAX]; /* kept by the engine between turns; see arena_memory */
    bool seen[COLONIES]; /* by the other colony, at the end of the last turn */
    int pilot;        /* 0 or 1, by turns: with an ally, which program runs it */
    int stunned;      /* turns it still loses after a fault */
    int thought;      /* steps of its program this turn; 0 outside battles */
    int heat;         /* of thinking hard, up to HEAT_MAX */
    int jammed;       /* turns its senses are still off, after a NOISE trap */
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
    EV_GATHERED,         /* value: the load; other: the Matter */
    EV_CONTESTED,        /* deposit ran out before this unit's turn */
    EV_DEPLETED,         /* x, y: the deposit that became floor */
    EV_INVENTORY_FULL,
    EV_DELIVERED,        /* value: how much; other: the Matter */
    EV_BITE,             /* unit bit other for value */
    EV_DIED,
    EV_EATEN,            /* a bug ate value stored bytes */
    EV_SPAWNED,
    EV_ENEMY_SEEN,       /* other: the bug, x, y where */
    EV_SCRIPT_ERROR,     /* set by the planner, not by the rules */
    EV_OUTCOME,          /* value: Outcome */
    EV_GAVE,             /* other: the ally that took value bytes */
    EV_BUILD_STARTED,    /* other: the Kind; value: its level */
    EV_BUILT,            /* the same */
    EV_REPAIRED,         /* value: how much */
    EV_STRUCK,           /* unit hit a building or nest for value */
    EV_SHOT,             /* a tower hit other for value */
    EV_RUINED,           /* other: the Kind that fell, KIND_NONE for a nest */
    EV_RECRUITED,        /* other: the Kind */
    EV_RESEARCHED,       /* other: the Tech */
    EV_ORDER_REFUSED,    /* other: Kind or Tech; value: ArenaRefusal */
    EV_HUNGRY,           /* value: bytes of upkeep missing */
    EV_FAULT,            /* other: FaultEffect */
    EV_CORRUPTED,        /* x, y: the cell */
    EV_CLEANED,          /* x, y: the cell */
    EV_DUG,              /* x, y: the wall that became floor */
    EV_HEALED,           /* at an inn */
    EV_ROUND,            /* a round turned; value: its RoundKind */
    EV_CAST,             /* value: the Spell */
    EV_STUMBLED,         /* the rival's operator broke the build: value turns lost */
    EV_OVERHEATED,       /* thought too much: loses the next turn */
    EV_TRAINED,          /* other: the Kind it became */
    EV_QUARRIED,         /* value: stone out of a wall */
    EV_SALVAGED,         /* other: the Kind taken apart */
    EV_LOOT,             /* value: scrap from what fell */
    EV_CRAFT_STARTED,    /* other: the Item */
    EV_CRAFTED,          /* other: the Item; value: its quality */
    EV_EQUIPPED,         /* the same */
    EV_ADOPTED,          /* value: the Vocation */
    EV_MONUMENT,         /* it stands; value: turns until it wins */
    EV_FED,              /* at a kitchen: value of breath */
    EV_MARK,             /* a mark was done; value: its number */
    EV_SLIP,             /* pressed wrong; value: TaskSlip; other: the number */
    EV_SOLVED,           /* the round's task; value: the prize */
    EV_TILE,             /* the rain hit a rat */
    EV_FIND,             /* an item came into sight. other: the Item; value: its quality */
    EV_TOOK,             /* the same, off the ground */
    EV_HANDED,           /* to the nest or an ally */
    EV_FELL,             /* from whoever died */
    EV_TRAP_SEEN,        /* a colony learned of a trap. other: the TrapKind */
    EV_SPRUNG,           /* on unit. other: the TrapKind; value: what it took, if anything */
    EV_DISARMED,         /* other: the TrapKind; value: 1 if it went off on the one disarming it */
    EV_SPECIES, EV_MUTATION, EV_COMPONENT, EV_HYBRID, EV_SALVAGED_ITEM, EV_CONTROL, EV_SETTLED,
    EV_TRAP_SET,         /* other: the TrapKind */
    EV_REINFORCED,
} EventKind;

/* What a fault of the program does to the colony. */
typedef enum { FAULT_STUN, FAULT_CORRUPT, FAULT_DAMAGE, FAULT_DEBT, FAULT_EFFECTS } FaultEffect;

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
    REFUSE_CLASS,         /* this class cannot do it */
    REFUSE_NO_WORKS,      /* nothing is built outside battles */
    REFUSE_POOR,          /* not enough bytes */
    REFUSE_OCCUPIED,      /* no room to build there */
    REFUSE_MAX_LEVEL,
    REFUSE_NOTHING_BROKEN,
    REFUSE_NEEDS_BARRACKS,
    REFUSE_NEEDS_LAB,
    REFUSE_CROWDED,       /* population at its limit */
    REFUSE_NO_ROOM,       /* every cell beside the nest is taken */
    REFUSE_KNOWN,         /* researched already */
    REFUSE_STUNNED,
    REFUSE_BAD_KIND,
    REFUSE_SPELL,         /* the colony's own spell forbids it */
    REFUSE_NO_PATTERN,    /* nobody stands in the spell's pattern */
    REFUSE_NO_CHARGE,
    REFUSE_NO_WALL,       /* nothing to dig there */
    REFUSE_NO_SCHOOL,     /* a trade is learned at the nest, or at a barracks */
    REFUSE_MIXED,         /* it carries something else */
    REFUSE_TIRED,         /* no breath left for it */
    REFUSE_NEEDS_WORKSHOP,
    REFUSE_BUSY,          /* the workshop has a job */
    REFUSE_NO_ITEM,       /* none in the nest */
    REFUSE_LATE,          /* vocations are chosen early, and once */
    REFUSE_ONLY_ONE,      /* monument */
    REFUSE_NOT_YOURS,     /* nothing of one's own to take apart there */
    REFUSE_LOCKED,        /* it comes with a module the colony did not take */
    REFUSE_NO_MARK,       /* no mark to press there */
    REFUSE_BARE,          /* it wears nothing to hand over */
    REFUSE_NOBODY_THERE,  /* nor nest nor ally to hand it to */
    REFUSE_NO_TRAP,       /* none that its colony knows of there */
    REFUSE_TRAPS_MAX,     /* the colony has as many set as it may */
    REFUSE_INTERRUPTED, REFUSE_WOOD, REFUSE_STONE, REFUSE_NEEDS_FULL, REFUSE_REINFORCED,
    REFUSE_COUNT
} ArenaRefusal;

typedef struct {
    EventKind kind;
    int unit;     /* unit id, -1 for the world */
    int other;    /* unit id or -1 */
    int x, y;
    int value;
    int line;     /* source line of the intent, when it came from code */
    Side side;    /* whose doing, or whose loss */
} ArenaEvent;

typedef struct {
    ArenaEvent events[ARENA_MAX_EVENTS];
    int count;
    int dropped;  /* events that did not fit */
} ArenaLog;

typedef struct {
    Kind kind;       /* KIND_NONE: a free slot */
    Side side;
    int x, y;
    int hp;
    int level;       /* 1 to 3 */
    int work;        /* left to do; it works only at 0 */
} Building;

/* Totals for the reports. */
typedef struct {
    int gathered, produced, spent;
    int walked, refused, blocked;
    int lost, beaten;      /* units */
    int steps;             /* of the RatVM */
    int hauled[MAT_COUNT]; /* into the nest */
    int crafted, fine;     /* items, and how many of them fine */
    unsigned mastered;     /* one bit for each Item made fine */
    int faults;
    int overheated;       /* turns lost to thinking too much */
    int casts;            /* spells */
    unsigned repertoire;       /* one bit for each thing done at least once: see arena_repertoire */
} ColonyStats;

/* What a workshop is making. Its pieces come in some order, and a program
 * with on_craft may sort them: see crafts.c. */
typedef struct {
    Item item;             /* ITEM_NONE: idle */
    int work;              /* left to do */
    int level;             /* of the workshop, when it began */
    int quality;
    bool fresh;            /* the program has not been asked to sort yet */
    uint32_t seed;         /* of the pieces */
} Job;

/* Something on the ground. It stays in the list while a colony still
 * believes it is there. */
typedef struct {
    Item item;
    int quality;
    int x, y;
    bool gone;
    bool known[COLONIES];
} Find;

/* Hidden where it lies. The map's come in mirrored pairs; a colony's
 * never catch its own rats. See traps.c. */
typedef enum { TRAP_NONE, TRAP_SPIKE, TRAP_GLUE, TRAP_THIEF, TRAP_STEAM, TRAP_NOISE, TRAP_ROT, TRAP_COUNT } TrapKind;

typedef struct {
    TrapKind kind;
    int x, y;
    int owner;       /* a Side + 1; 0 for the map's */
    int uses;        /* left; at 0 it is gone */
    int fade;        /* ROT: turns until the cells it spoiled come back */
    unsigned rotted; /* ROT: one bit for each direction it spoiled */
    bool gone;
    bool known[COLONIES]; /* believed to be there */
} Trap;

typedef struct {
    bool playing;
    int nest_x, nest_y;
    int nest_hp;           /* battles */
    int stored;            /* bytes */
    int goods[GOODS];      /* wood, stone and scrap: see arena_stock */
    int items[ITEM_COUNT][QUALITIES];
    Job job;
    Vocation vocation;
    int held;              /* ints of the archive in use: they cost upkeep */
    uint16_t grabbed[ARENA_SHARED_MAX]; /* ints in the block that begins here; 0 if none does */
    int monument;          /* turn its monument was finished; 0 without one */
    int reaction;          /* turns its operator takes to notice a new round */
    int8_t seen[ARENA_MAX_H][ARENA_MAX_W];  /* the tile as last seen, or TILE_UNKNOWN */
    bool visible[ARENA_MAX_H][ARENA_MAX_W]; /* seen right now */
    bool tech[TECH_COUNT];
    int born;              /* rats so far */
    int debt;              /* 0 to 90: percent of the steps lost to leaks */
    int32_t shared[ARENA_SHARED_MAX]; /* what its rats tell each other */
    int charge;            /* pays for spells */
    Spell spell;           /* in force, for spell_left turns */
    int spell_left;
    int casts[SPELL_COUNT];
    RunSide run;
    ColonyStats stats;
} Colony;

/* Appended to the v1 world. No pointers, no shared random stream. */
typedef enum { BUG_NONE, BUG_SPIDER, BUG_TERMITE, BUG_BEETLE, BUG_ANT, BUG_MOTH, BUG_CORRUPTOR, BUG_COUNT } Species;
typedef struct {
    int biomass, level, pressure, rally_x, rally_y, rally_until, last_spawn;
} Hive;
typedef struct {
    int species, hive, rank, born, last_trap;
} Insect;
typedef struct {
    int components[BUG_COUNT], studied, reinforced, lure_until;
    int last_trap, sectors, holding, prosperous;
    int active, worn, damage, placed, disarmed, caught, reclaims, hybrids, failures;
} FieldStats;
typedef struct {
    int enabled, mutations; /* 0 outside Arena, 1 v2 replay, 2 v3 genetics, 3 structural rules */
    Hive hive[ARENA_MAX_SPAWNS];
    Insect bug[ARENA_MAX_UNITS];
    int expires[ARENA_MAX_TRAPS];
    FieldStats side[COLONIES];
} Frontier;

typedef enum {
    G_FANG, G_VENOM, G_SIEGE, G_SHELL, G_PLATE, G_MOLT,
    G_SENSE, G_ECHO, G_SIGNAL, G_RANGE, G_TRAIL, G_WEB,
    G_BROOD, G_TWINS, G_BUD, GENE_COUNT
} Gene;
#define GENE(g) (1u << (g))
enum { HYBRID_ORDER = 100, RECYCLE_ORDER = 200 };
const char *species_name(Species species);
const char *component_name(Species species);

typedef struct {
    int w, h;
    int8_t tile[ARENA_MAX_H][ARENA_MAX_W];
    uint8_t amount[ARENA_MAX_H][ARENA_MAX_W]; /* bytes left in a deposit; what is left to clean */
    Colony colony[COLONIES];                  /* indexed by Side */
    Building buildings[ARENA_MAX_BUILDINGS];
    int building_count;                       /* slots in use so far */
    bool faults;                              /* a program's faults hurt the colony */
    Unit units[ARENA_MAX_UNITS];
    int unit_count;
    int next_id;
    int spawn_x[ARENA_MAX_SPAWNS], spawn_y[ARENA_MAX_SPAWNS];
    int spawn_count;
    int bug_first_turn, bug_every, bug_max;
    int turn;          /* turns resolved so far */
    int max_turns;
    GoalKind goal_kind;
    int goal;          /* how many of what goal_kind counts */
    int target_x, target_y; /* marked cell or workshop target, -1 if absent */
    Find finds[ARENA_MAX_FINDS];
    int find_count;
    uint32_t find_luck;
    Trap traps[ARENA_MAX_TRAPS];
    int trap_count;
    uint32_t trap_luck;
    int defeated;      /* bugs */
    int eaten;
    bool forecast[COLONIES];
    int round;         /* rounds gone by, from 0 */
    int round_every;   /* turns in each; 0: the map stays as it is */
    RoundKind before, now, next;
    Kind on_sale;      /* ROUND_SALE: of this kind */
    int crumbs;        /* deposits the map started with */
    uint32_t seed;
    uint32_t rng;
    bool run;          /* the battle is a run: see run.h */
    uint32_t luck;     /* draws its cards and tasks */
    uint32_t deck;     /* which tasks come, from the start */
    Task task;         /* of this round */
    Outcome outcome;
    Way way;           /* how it was decided; battles */
    Frontier field;
    /* Appended in v3. Two traits per lineage: a root and one of two leaves. */
    struct Evolution {
        unsigned genes[ARENA_MAX_SPAWNS];
        int lesson;
    } evolution;
} Arena;

static inline bool arena_colony_rules(const Arena *a)
{
    return a->goal_kind == GOAL_RIVAL || a->goal_kind == GOAL_FORTIFY ||
           a->goal_kind == GOAL_GUARD || a->goal_kind == GOAL_SUPPLY ||
           a->goal_kind == GOAL_RECOVER;
}

int ecology_survivor(const Arena *a);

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
    uint8_t classic, lesson; /* classic 1/2/3 for older replays and frozen adaptation in former padding */
    Pace pace;
    HeadStart start[COLONIES]; /* all zero: the same for both */
    bool run;             /* pace and faults do not matter then */
    uint32_t luck;        /* another number, other cards and tasks on the same map */
} BattleSetup;

/* A map from a seed: the same for both colonies, seen from opposite
 * corners, with every deposit and nest within reach. */
void arena_generate(Arena *a, const BattleSetup *setup, uint32_t seed);

/* The facts of a kind of unit or building. Zero where it does not apply. */
typedef struct {
    int cost;             /* all that goes into it, counted together */
    int goods[GOODS];     /* of which wood, stone and scrap; the rest is bytes */
    int hp, vision, cargo, attack;
    int build, mend;      /* work done in a turn */
    int dig;              /* the same, on a wall */
    int breath;           /* moves and works before it must rest */
    int strength;         /* weight it carries without tiring twice as fast */
    int reach;            /* cells its attack goes */
} KindFacts;
const KindFacts *kind_facts(Kind kind);
static inline bool kind_is_building(Kind k) { return k > KIND_NONE && k < BUILD_END; }
static inline bool kind_is_unit(Kind k) { return k >= UNIT_WORKER && k < KIND_END; }
#define BUILD_LEVELS 3
#define NEST_HP 40
int tech_cost(Tech t);
int arena_research_cost(const Arena *a, Side side, Tech t);
const char *kind_name(Kind kind);    /* in the player's language; KIND_NONE is the nest */
char kind_letter(Kind kind);         /* on the map: rats are small letters, works are capitals */
const char *class_trait(Kind kind);  /* what only that class of rat does, in a few words */
const char *tech_name(Tech t);
/* True on the rival's side of the diagonal between the nests. */
static inline bool arena_rival_half(const Arena *a, int x, int y) { return x + y > a->w - 1; }
int arena_building_at(const Arena *a, int x, int y);       /* index or -1 */
int arena_count(const Arena *a, Side side, Kind kind);     /* alive or finished */
int arena_population(const Arena *a, Side side);
/* Percent of nominal health. Above 100 is temporary reinforcement. */
int arena_integrity(const Arena *a, const Building *b);
int arena_population_max(const Arena *a, Side side);
int arena_upkeep(const Arena *a, Side side);               /* bytes each time it is due */
/* What one more costs the side now: each building of a kind makes the next
 * of the same dearer, so a colony of one idea grows slowly. */
Price arena_cost(const Arena *a, Side side, Kind kind);
int arena_price(const Arena *a, Side side, Kind kind);     /* the bytes of that */
int arena_train_price(Kind kind);                          /* of a worker's new trade */
int arena_steps(const Arena *a, Side side);                /* a rat's share of thinking, whole */
/* A pipe at (x, y) joined to the side's nest or to a store by others. */
bool arena_piped(const Arena *a, Side side, int x, int y);
int arena_deliver_toll(const Arena *a, int x, int y);      /* bytes a pipe keeps of each load */
#define UPKEEP_EVERY 20
#define TOWER_RANGE 3
/* The price of everything standing, plus one for every IDLE_BYTES in the
 * nest: who leads a battle. Investing is worth more than hoarding. */
#define IDLE_BYTES 2
int arena_score(const Arena *a, Side side);
/* The first step of a shortest way over cells the colony knows, to stand
 * beside (or on) a cell. -1 if there is none. */
int arena_route(const Arena *a, Side side, int x, int y, int tx, int ty);
/* The same for no farther than TOWARD_STEPS, and without going around
 * whoever stands in the way. */
int arena_toward(const Arena *a, Side side, int x, int y, int tx, int ty);
#define TOWARD_STEPS 20    /* what any rat of a run finds without an atlas */

/* --- materials, effort, crafts --- */

int arena_stock(const Arena *a, Side side, Matter m);
bool arena_affords(const Arena *a, Side side, const Price *p);
const char *material_name(Matter m);
int arena_weight(const Unit *u);                           /* of what it carries */
int arena_breath_max(const Unit *u);
/* The cell an attack in a direction would hit now. False if none. */
bool arena_aim(const Arena *a, const Unit *u, int dir, int *x, int *y);

Price item_cost(Item item);
Price arena_item_cost(const Arena *a, Side side, Item item);
int item_effect(Item item, int quality);                   /* how much it gives */
const char *item_name(Item item);
void item_label(Item item, int quality, char *out, size_t size); /* "lamp *2", with how fine it is */
static inline bool item_made(Item item) { return item > ITEM_NONE && item < ITEMS_MADE; }
/* A rat's use for an item, as the game sees it: 0 is none at all. */
int gear_suits(Kind kind, Item item, int quality);
int arena_best_item(const Arena *a, Side side, Item item); /* the best quality in the nest, or -1 */
int arena_memory(const Unit *u);                           /* ints it keeps between turns */
int arena_find_at(const Arena *a, int x, int y);           /* what really lies there: index or -1 */
/* What a colony believes to be on the ground, nearest to its nest first. */
int arena_known_finds(const Arena *a, Side side, int out[ARENA_MAX_FINDS]);

/* --- traps --- */
const char *trap_name(TrapKind kind);
int trap_cost(TrapKind kind);                              /* in scrap */
int arena_trap_at(const Arena *a, int x, int y);           /* an armed one, really there: index or -1 */
/* What a colony believes is set, nearest to its nest first. */
int arena_known_traps(const Arena *a, Side side, int out[ARENA_MAX_TRAPS]);
/* As a colony sees a cell: the kind it believes is set there, negative
 * if it is its own, 0 if none. */
int arena_trap_seen(const Arena *a, Side side, int x, int y);
int arena_traps_set(const Arena *a, Side side);            /* armed, of its own */
int arena_traps_max(const Arena *a);                       /* of its own at once */
/* The pieces of the job at hand, as they came. Returns how many. */
#define CRAFT_PIECES_MAX 48
typedef enum { PILE_MIXED, PILE_NEARLY, PILE_REVERSED, PILE_FEW, PILE_COUNT } Pile;
int craft_pieces(const Job *j, int32_t pieces[CRAFT_PIECES_MAX]);
Pile craft_pile(const Job *j);
const char *pile_name(Pile p);

const char *vocation_name(Vocation v);
const char *vocation_trait(Vocation v);                    /* what it gives and what it takes */
#define VOCATION_UNTIL 15                                  /* turns to choose one */

/* Ints the colony's board has now, archives counted. */
int archive_size(const Arena *a, Side side);
/* A block of n ints of the archive: its first index, or -1. Like malloc,
 * it goes to the first hole where it fits. */
int archive_grab(Arena *a, Side side, int n);
bool archive_release(Arena *a, Side side, int at);
bool archive_holds(const Arena *a, Side side, int i);      /* in a block somebody grabbed */

#define MONUMENT_HOLDS 30                                  /* turns it must stand */
#define MASTERY_FINE 3                                     /* sorts of fine item for a win by knowledge */
int arena_mastered(const Arena *a, Side side);             /* how many of them it has made */
int arena_monument_left(const Arena *a, Side side);        /* turns until it wins; -1 without one */
const char *way_name(Way w);

/* --- rounds and spells --- */

/* The next round's kind, if the side may know it: -1 if not. */
int arena_forecast(const Arena *a, Side side);
/* The round as the side's operator knows it: see Colony.reaction. */
RoundKind arena_told(const Arena *a, Side side);
int arena_round_left(const Arena *a);                      /* turns until it changes; 0 without rounds */
const char *round_name(RoundKind k);
const char *round_advice(RoundKind k);                     /* what it changes, and what to look at */

/* What an EV_ORDER_REFUSED was about: kinds, then everything else. */
enum { ORDER_TECH = KIND_END, ORDER_SPELL = ORDER_TECH + TECH_COUNT, ORDER_ITEM = ORDER_SPELL + SPELL_COUNT,
       ORDER_VOCATION = ORDER_ITEM + ITEM_COUNT, ORDER_END = ORDER_VOCATION + VOCATION_COUNT };

#define CHARGE_MAX 20
int spell_price(const Arena *a, Side side, Spell s);       /* goes up each time it is cast */
int spell_length(Spell s);                                 /* in turns; 0: it happens at once */
/* True if rats of the side stand in the spell's pattern now. */
bool arena_formed(const Arena *a, Side side, Spell s);
const char *spell_name(Spell s);

/* How many different things a colony has done: buildings finished
 * and spells. Each new one gives a charge. */
int arena_repertoire(const ColonyStats *s);
#define REPERTOIRE_MOST (BUILD_END - 1 + SPELL_COUNT - 1 + ITEMS_MADE - 1)

/* A fingerprint of the whole state, to compare runs. */
uint32_t arena_hash(const Arena *a);

/* Why an EV_INVALID was refused. */
void arena_refusal_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size);

/* One line that says what happened and why. */
void arena_event_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size);

int arena_colony_alive(const Arena *a); /* the player's rats */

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
    STOP_ROUND = 1 << 7,     /* the map changed: a new round */
    STOP_SLIP = 1 << 8,      /* a task was done wrong */
    STOP_SOLVED = 1 << 9,    /* a task was solved */
};

/* The STOP_* flags that the events of one turn raise. Only events of
 * the colony count; the bugs' refused moves are their own business. */
unsigned arena_log_triggers(const Arena *a, const ArenaLog *log);

static inline int arena_control_turns(const Arena *a)
{
    return a->field.enabled >= 4 ? 6 : 8;
}

#endif
