#ifndef RATOS_ARENA_COLONY_H
#define RATOS_ARENA_COLONY_H

#include <stddef.h>

#include "arena/world.h"

/* What a colony has and may ask: costs, works, materials, traps, crafts,
 * rounds and spells. */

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

/* The last CLOSING_TURNS of a 12 x 12 battle: there a sector changes hands
 * with one rat, and five in a row are rarely kept. */
#define CLOSING_TURNS 20

static inline bool arena_closing(const Arena *a)
{
    return a->field.enabled >= 5 && a->w == 12 && a->turn > a->max_turns - CLOSING_TURNS;
}

#endif
