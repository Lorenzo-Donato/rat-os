#ifndef RATOS_ARENA_RULES_H
#define RATOS_ARENA_RULES_H

#include "arena/run.h"

/* What the files that make up the rules share. Only they include it. */

bool ecology_evolve(Arena *a, int site, Gene gene, ArenaLog *log);
uint32_t arena_random(Arena *a);
int arena_add_unit(Arena *a, Side side, Kind kind, int x, int y); /* slot or -1 */
void arena_update_vision(Arena *a);
void arena_emit(ArenaLog *log, ArenaEvent ev);
void arena_hurt_unit(Arena *a, int index, int damage, ArenaLog *log);

static inline bool side_is_colony(Side s)
{
    return s != SIDE_BUGS;
}

static inline Side side_other(Side s)
{
    return s == SIDE_COLONY ? SIDE_RIVAL : SIDE_COLONY;
}

/* An event about a unit. */
static inline ArenaEvent unit_event(const Unit *u, EventKind kind, int value, int line)
{
    return (ArenaEvent){.kind = kind, .unit = u->id, .other = -1, .x = u->x, .y = u->y,
                        .value = value, .line = line, .side = u->side};
}

/* The colony whose nest is at a cell; COLONIES if none. */
int arena_nest_at(const Arena *a, int x, int y);

/* What lands on a unit in a turn, and which colony it can thank. */
typedef struct {
    int damage;
    int by;      /* a Side + 1, 0 for nobody */
} Hit;

/* Independent colonies of insects in free battles. */
void ecology_birth(Arena *a, int slot);
void ecology_tick(Arena *a, ArenaLog *log);
void ecology_loot(Arena *a, int slot, Side side, ArenaLog *log);
bool traps_biological(Arena *a, TrapKind kind, int x, int y);

/* colony.c: what only a battle has. */
ArenaRefusal works_check(const Arena *a, int index, const Intent *in, int x, int y);
typedef struct {
    int actor_hp, target_hp, building, patient, level, work;
} WorkTarget;
void works_prepare(const Arena *a, const Intent *acts, WorkTarget *targets);
void works_resolve(Arena *a, const Intent *acts, const WorkTarget *targets, ArenaLog *log);
void works_shoot(Arena *a, Hit hits[ARENA_MAX_UNITS], ArenaLog *log);
int works_full_hp(const Arena *a, const Building *b);
void works_strike(Arena *a, const Unit *u, int x, int y, int line, ArenaLog *log);
void works_economy(Arena *a, ArenaLog *log);
void works_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log);

/* thinking.c */
void thinking_begin(Arena *a, const TurnInput *in);
void thinking_order(const Arena *a, int *who, int count); /* units by who goes first */
void thinking_heat(Arena *a, ArenaLog *log);

/* materials.c */
int *material_pile(Colony *c, Matter m);
void material_spend(Colony *c, const Price *p);
void material_loot(Arena *a, Side side, int scrap, int x, int y, ArenaLog *log);
Price price_times(Price p, int by, int over); /* rounded up */
void groves_grow(Arena *a);

/* effort.c */
ArenaRefusal effort_check(const Arena *a, const Unit *u, const Intent *in);
void effort_spend(Arena *a, const Intent *acts);
void effort_give(Unit *u, int breath);

/* crafts.c */
void crafts_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log);

/* gear.c */
void gear_begin(Arena *a);
void gear_round(Arena *a);
bool gear_place(Arena *a, Item item, int quality, int x, int y);
void gear_drop(Arena *a, Unit *u, ArenaLog *log);            /* it just died */
void gear_built_over(Arena *a, int x, int y, Side side);
void gear_take(Arena *a, const TurnInput *in, ArenaLog *log);
bool gear_wants(const Arena *a, int i);                      /* the game's answer for a rat with none of its own */
void gear_spot(Arena *a, ArenaLog *log);                     /* after the vision; log may be NULL */
int gear_cargo(const Unit *u);
void gear_fit(const Arena *a, Unit *u);                      /* its limits, after it or its item changed */
ArenaRefusal gear_check_equip(const Arena *a, const Unit *u, Item item, int x, int y);
void gear_equip(Arena *a, Unit *u, Item item, int line, ArenaLog *log);
ArenaRefusal gear_check_hand(const Arena *a, const Unit *u, int x, int y);
void gear_hand(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log);
static inline int worn(const Unit *u, Item item) { return u->item == item ? item_effect(item, u->quality) : 0; }

/* traps.c */
void traps_begin(Arena *a);
void traps_round(Arena *a);
bool traps_place(Arena *a, int x, int y);                    /* a scenario's '^' */
void traps_spring(Arena *a, const int from_x[ARENA_MAX_UNITS], const int from_y[ARENA_MAX_UNITS], ArenaLog *log);
ArenaRefusal traps_check(const Arena *a, const Unit *u, const Intent *in, int x, int y);
void traps_act(Arena *a, const Intent *acts, ArenaLog *log);
void traps_tick(Arena *a, ArenaLog *log);
void traps_spot(Arena *a, ArenaLog *log);                    /* after the vision; log may be NULL */
int trap_sense(const Unit *u);                               /* how near it finds one */

/* vocations.c */
void vocations_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log);
static inline bool follows(const Arena *a, Side side, Vocation v) { return side_is_colony(side) && a->colony[side].vocation == v; }
Price vocation_price(const Arena *a, Side side, Kind kind, Price p);

/* victory.c */
Outcome victory_judge(Arena *a, ArenaLog *log);

/* classes.c */
int class_shelter(const Arena *a, int index, int damage); /* what gets past a soldier */
bool class_noticed(const Unit *u, int distance);          /* by a tower */
Price class_work_price(Kind who, Price price);
static inline bool class_fights(Kind k) { return k == UNIT_SOLDIER || k == UNIT_SLINGER; } /* out of a barracks */
ArenaRefusal class_check_train(const Arena *a, const Unit *u, Kind kind, int x, int y);
void class_train(Arena *a, Unit *u, Kind kind, int line, ArenaLog *log);

bool works_free_beside(const Arena *a, int x, int y, int *fx, int *fy);
void works_refusal(Arena *a, Side side, int what, ArenaRefusal why, int line, ArenaLog *log);

/* mapgen.c: cells reachable on foot from the player's nest, and how many. */
int arena_flood(const Arena *a, bool reached[ARENA_MAX_H][ARENA_MAX_W]);

/* rounds.c */
void rounds_begin(Arena *a, Pace pace);
void rounds_advance(Arena *a, ArenaLog *log);

/* spells.c */
void spells_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log);
void spells_pass(Arena *a);      /* one turn less of each, and the idle steps saved */
bool spell_on(const Arena *a, Side side, Spell s);
int spell_attack(const Arena *a, const Unit *u);
int spell_damage(const Arena *a, Side side, int damage); /* what gets through to a side */
void repertoire_add(Arena *a, Side side, int what);      /* a bit, see spells.c */
void charge_add(Arena *a, Side side, int amount);
enum { REPERTOIRE_BUILD = 0, REPERTOIRE_SPELL = BUILD_END, REPERTOIRE_ITEM = (int)BUILD_END + (int)SPELL_COUNT };

/* run.c, modules.c, tasks.c */
#define RUN_LENGTH(w) ((w) <= 12 ? 40 : (w) <= 32 ? 50 : 70) /* turns in a round */
void run_begin(Arena *a, uint32_t luck, bool six_kinds);
uint32_t run_same_luck(uint32_t luck, uint32_t seed, uint32_t other); /* what draws on map other what luck draws on seed */
void run_round(Arena *a);                                 /* the round just turned */
void run_screen(Arena *a, ColonyOrder orders[COLONIES], ArenaLog *log); /* what is locked */
bool run_locked(const Arena *a, Side side, const Intent *in);
uint32_t run_random(Arena *a);
void task_draw(Arena *a);
bool task_marked(const Arena *a, int x, int y);           /* a mark of either side */
ArenaRefusal task_check_press(const Arena *a, const Unit *u);
void task_resolve(Arena *a, const Intent *acts, ArenaLog *log);

/* faults.c */
void faults_apply(Arena *a, const TurnInput *in, ArenaLog *log);
void faults_spread(Arena *a, ArenaLog *log);
#define CORRUPT_WORK 6   /* to clean a cell */

#endif
