#include "arena/rules.h"

#include "core/i18n.h"

#include <stdlib.h>

/* What lies hidden on the floor. The map sets some in mirrored pairs
 * from the start, in corridors far from both nests, and more when a
 * round turns; a colony sets its own with scrap. A rat finds one by
 * standing beside it (a scout from two cells away, one more with a lamp)
 * or by stepping on it. A trap of the map catches anybody; a colony's
 * never catch its own rats, and its colony always knows where it is.
 *
 * What each does: SPIKE hurts, GLUE holds, THIEF takes the load (to the
 * colony that set it, if one did), STEAM heats the head, NOISE blinds and
 * deafens for a while, ROT spoils the cells around it, which come back by
 * themselves later. Each goes off twice, then it is spent.
 *
 * route() does not go around them: weighing a path is for the program. */

enum {
    USES = 2,
    SPIKE_DAMAGE = 2,
    GLUE_TURNS = 4,
    STEAM_HEAT = 60,
    NOISE_TURNS = 10,
    ROT_TURNS = 12,
    ROT_WORK = 2,          /* what it takes to clean one of its cells sooner */
    SLIPS = 3,             /* one in so many tries at disarming goes wrong... */
    TRIES = 600,
    THE_MAPS = ARENA_MAX_TRAPS / 2,
};

/* A generator of its own: the maps and the finds of a seed stay what they were. */
static uint32_t draw(Arena *a)
{
    uint32_t x = a->trap_luck;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->trap_luck = x;
    return x >> 8;
}

const char *trap_name(TrapKind kind)
{
    static const StrId names[TRAP_COUNT] = {S_TRAP_NONE, S_TRAP_SPIKE, S_TRAP_GLUE, S_TRAP_THIEF, S_TRAP_STEAM, S_TRAP_NOISE, S_TRAP_ROT};
    return tr(names[kind > TRAP_NONE && kind < TRAP_COUNT ? kind : TRAP_NONE]);
}

int trap_cost(TrapKind kind)
{
    static const int scrap[TRAP_COUNT] = {0, 2, 2, 3, 2, 3, 4};
    return kind > TRAP_NONE && kind < TRAP_COUNT ? scrap[kind] : 0;
}

/* --- where they are ------------------------------------------------------------- */

int arena_trap_at(const Arena *a, int x, int y)
{
    for (int i = 0; i < a->trap_count; i++) {
        if (!a->traps[i].gone && a->traps[i].x == x && a->traps[i].y == y) {
            return i;
        }
    }
    return -1;
}

static bool ours(const Trap *t, Side side)
{
    return t->owner == (int)side + 1;
}

/* Believed there, by what the colony last saw. */
static int believed_at(const Arena *a, Side side, int x, int y)
{
    for (int i = 0; i < a->trap_count; i++) {
        if (a->traps[i].known[side] && a->traps[i].x == x && a->traps[i].y == y) {
            return i;
        }
    }
    return -1;
}

int arena_trap_seen(const Arena *a, Side side, int x, int y)
{
    if (!side_is_colony(side) || !arena_in_bounds(a, x, y)) {
        return 0;
    }
    const int i = believed_at(a, side, x, y);
    return i < 0 ? 0 : ours(&a->traps[i], side) ? -(int)a->traps[i].kind : (int)a->traps[i].kind;
}

static int far_from_home(const Arena *a, const Trap *t, Side side)
{
    return abs(t->x - a->colony[side].nest_x) + abs(t->y - a->colony[side].nest_y);
}

int arena_known_traps(const Arena *a, Side side, int out[ARENA_MAX_TRAPS])
{
    int n = 0;
    for (int i = 0; i < a->trap_count; i++) {
        if (!a->traps[i].known[side]) {
            continue;
        }
        int at = n++;
        for (; at > 0 && far_from_home(a, &a->traps[out[at - 1]], side) > far_from_home(a, &a->traps[i], side); at--) {
            out[at] = out[at - 1];
        }
        out[at] = i;
    }
    return n;
}

int arena_traps_set(const Arena *a, Side side)
{
    int n = 0;
    for (int i = 0; i < a->trap_count; i++) {
        n += !a->traps[i].gone && ours(&a->traps[i], side);
    }
    return n;
}

int arena_traps_max(const Arena *a)
{
    return a->w <= 12 ? 3 : a->w <= 32 ? 6 : 10;
}

/* A slot: a spent trap nobody remembers, or a new one. */
static Trap *new_trap(Arena *a)
{
    for (int i = 0; i < a->trap_count; i++) {
        const Trap *t = &a->traps[i];
        if (t->gone && t->fade == 0 && !t->known[SIDE_COLONY] && !t->known[SIDE_RIVAL]) {
            return &a->traps[i];
        }
    }
    return a->trap_count < ARENA_MAX_TRAPS ? &a->traps[a->trap_count++] : NULL;
}

static bool lay(Arena *a, TrapKind kind, int x, int y, int owner)
{
    Trap *t = new_trap(a);
    if (t == NULL) {
        return false;
    }
    *t = (Trap){.kind = kind, .x = x, .y = y, .owner = owner, .uses = USES};
    a->field.expires[t - a->traps] = 0;
    if (owner > 0 && owner <= COLONIES) {
        t->known[owner - 1] = true;
    }
    return true;
}

/* A scenario's: marked on the player's map. */
bool traps_place(Arena *a, int x, int y)
{
    if (!lay(a, TRAP_GLUE, x, y, 0)) {
        return false;
    }
    Trap *t = &a->traps[arena_trap_at(a, x, y)];
    t->uses = 1000; /* it stays where the lesson put it */
    t->known[SIDE_COLONY] = true;
    return true;
}

/* --- the map's ------------------------------------------------------------------- */

static int ways_out(const Arena *a, int x, int y)
{
    int n = 0;
    for (int d = 0; d < DIR_COUNT; d++) {
        n += a->tile[y + dir_dy(d)][x + dir_dx(d)] == TILE_FLOOR;
    }
    return n;
}

static bool free_cell(const Arena *a, int x, int y)
{
    return a->tile[y][x] == TILE_FLOOR && arena_unit_at(a, x, y) < 0 && arena_find_at(a, x, y) < 0 && arena_trap_at(a, x, y) < 0 &&
           !task_marked(a, x, y);
}

bool traps_biological(Arena *a, TrapKind kind, int x, int y)
{
    if (!arena_in_bounds(a, x, y) || !free_cell(a, x, y) || arena_traps_set(a, SIDE_BUGS) >= arena_traps_max(a)) return false;
    for (int i = 0; i < a->trap_count; i++) {
        const Trap *t = &a->traps[i];
        if (!t->gone && abs(t->x - x) + abs(t->y - y) <= 1) return false;
    }
    if (!lay(a, kind, x, y, SIDE_BUGS + 1)) return false;
    const int at = arena_trap_at(a, x, y);
    a->traps[at].uses = 1;
    a->field.expires[at] = a->turn + 18;
    return true;
}

/* Far from both nests and, for the first tries, in a corridor: where a
 * path has no way around. */
static bool hidden(const Arena *a, bool reached[ARENA_MAX_H][ARENA_MAX_W], int x, int y, int tries)
{
    const int far = a->w / 4 > 3 ? a->w / 4 : 3;
    for (int c = 0; c < COLONIES; c++) {
        if (abs(x - a->colony[c].nest_x) + abs(y - a->colony[c].nest_y) < far) {
            return false;
        }
    }
    const int mx = a->w - 1 - x;
    const int my = a->h - 1 - y;
    const bool room = reached[y][x] && free_cell(a, x, y) && free_cell(a, mx, my) && (mx != x || my != y);
    return room && (ways_out(a, x, y) == 2 || tries > TRIES / 2);
}

static int the_maps(const Arena *a)
{
    int n = 0;
    for (int i = 0; i < a->trap_count; i++) {
        n += !a->traps[i].gone && a->traps[i].owner == 0;
    }
    return n;
}

static void scatter(Arena *a, int pairs)
{
    static bool reached[ARENA_MAX_H][ARENA_MAX_W];
    arena_flood(a, reached);
    for (int tries = 0; tries < TRIES && pairs > 0 && the_maps(a) + 2 <= THE_MAPS; tries++) {
        const int x = 1 + (int)(draw(a) % (uint32_t)(a->w - 2));
        const int y = 1 + (int)(draw(a) % (uint32_t)(a->h - 2));
        if (hidden(a, reached, x, y, tries)) {
            const TrapKind kind = (TrapKind)(TRAP_SPIKE + (int)(draw(a) % (TRAP_COUNT - 1)));
            lay(a, kind, x, y, 0);
            lay(a, kind, a->w - 1 - x, a->h - 1 - y, 0);
            pairs--;
        }
    }
}

void traps_begin(Arena *a)
{
    a->trap_luck = (a->seed * 2246822519u) ^ 0x3c6ef372u;
    a->trap_luck = a->trap_luck != 0 ? a->trap_luck : 1;
    scatter(a, a->w <= 12 ? 2 : a->w <= 32 ? 5 : 10);
}

void traps_round(Arena *a)
{
    scatter(a, a->w <= 32 ? 1 : 2);
}

/* --- going off ---------------------------------------------------------------------- */

static void tell(ArenaLog *log, EventKind kind, const Unit *u, const Trap *t, int value, int line)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = u != NULL ? u->id : -1, .other = (int)t->kind, .x = t->x, .y = t->y,
                                 .value = value, .line = line, .side = u != NULL ? u->side : SIDE_BUGS});
}

static void tell_seen(ArenaLog *log, const Trap *t, Side side)
{
    arena_emit(log, (ArenaEvent){.kind = EV_TRAP_SEEN, .unit = -1, .other = (int)t->kind, .x = t->x, .y = t->y, .side = side});
}

/* The cells around it, but the one the rat came from: the way ahead closes. */
static void rot(Arena *a, Trap *t, int fx, int fy)
{
    for (int d = 0; d < DIR_COUNT; d++) {
        const int x = t->x + dir_dx(d);
        const int y = t->y + dir_dy(d);
        if ((x == fx && y == fy) || !arena_in_bounds(a, x, y) || a->tile[y][x] != TILE_FLOOR || arena_unit_at(a, x, y) >= 0 ||
            arena_find_at(a, x, y) >= 0 || arena_trap_at(a, x, y) >= 0) {
            continue;
        }
        a->tile[y][x] = TILE_CORRUPT;
        a->amount[y][x] = ROT_WORK;
        t->rotted |= 1u << d;
    }
    t->fade = ROT_TURNS;
}

/* What it does to whoever set it off; returns what it took. */
static int strike(Arena *a, Trap *t, int index, int fx, int fy, ArenaLog *log)
{
    Unit *u = &a->units[index];
    const bool bug = u->side == SIDE_BUGS;
    if (bug && a->field.enabled) {
        const int species = a->field.bug[index].species;
        if ((species == BUG_SPIDER && t->kind == TRAP_GLUE) ||
            (species == BUG_BEETLE && t->kind == TRAP_SPIKE) ||
            (species == BUG_CORRUPTOR && t->kind == TRAP_ROT)) return 0;
        if (t->kind == TRAP_STEAM && (species == BUG_SPIDER || species == BUG_ANT)) {
            arena_hurt_unit(a, index, 2, log);
            return 2;
        }
        if (t->kind == TRAP_NOISE && species != BUG_MOTH) {
            u->stunned = 2;
            return 2;
        }
    }
    switch (t->kind) {
    case TRAP_SPIKE: arena_hurt_unit(a, index, SPIKE_DAMAGE, log); return SPIKE_DAMAGE;
    case TRAP_GLUE: u->stunned = u->stunned > GLUE_TURNS ? u->stunned : GLUE_TURNS; return GLUE_TURNS;
    case TRAP_STEAM:
        if (bug) {
            arena_hurt_unit(a, index, 1, log);
            return 1;
        }
        u->heat = u->heat + STEAM_HEAT < HEAT_MAX ? u->heat + STEAM_HEAT : HEAT_MAX - 1;
        return STEAM_HEAT;
    case TRAP_NOISE: u->jammed = bug ? 0 : NOISE_TURNS; return bug ? 0 : NOISE_TURNS;
    case TRAP_ROT: rot(a, t, fx, fy); return ROT_TURNS;
    case TRAP_THIEF: {
        const int taken = u->cargo;
        if (taken > 0 && t->owner > 0 && t->owner <= COLONIES) {
            *material_pile(&a->colony[t->owner - 1], u->load) += taken;
        }
        u->cargo = 0;
        return taken;
    }
    default: return 0;
    }
}

/* Whoever saw it happen knows it is there. */
static void spend(Arena *a, Trap *t, Side victim)
{
    t->uses--;
    t->gone = t->uses <= 0;
    for (int c = 0; c < COLONIES; c++) {
        if (a->colony[c].visible[t->y][t->x] || (int)victim == c) {
            t->known[c] = !t->gone;
        }
    }
}

void traps_spring(Arena *a, const int from_x[ARENA_MAX_UNITS], const int from_y[ARENA_MAX_UNITS], ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        const int at = arena_trap_at(a, u->x, u->y);
        if (!u->alive || at < 0 || (u->x == from_x[i] && u->y == from_y[i]) || ours(&a->traps[at], u->side)) {
            continue;
        }
        Trap *t = &a->traps[at];
        const bool knew = side_is_colony(u->side) && t->known[u->side];
        const int took = strike(a, t, i, from_x[i], from_y[i], log);
        tell(log, EV_SPRUNG, u, t, took, 0);
        spend(a, t, u->side);
        if (!knew && side_is_colony(u->side) && !t->gone) {
            tell_seen(log, t, u->side);
        }
    }
}

/* --- disarming and setting ------------------------------------------------------------ */

ArenaRefusal traps_check(const Arena *a, const Unit *u, const Intent *in, int x, int y)
{
    if (in->kind == ACT_DISARM) {
        return arena_trap_at(a, x, y) >= 0 && arena_trap_seen(a, u->side, x, y) != 0 ? REFUSE_NONE : REFUSE_NO_TRAP;
    }
    const TrapKind kind = (TrapKind)in->what;
    if (a->goal_kind != GOAL_RIVAL) {
        return REFUSE_NO_WORKS;
    }
    if (kind <= TRAP_NONE || kind >= TRAP_COUNT) {
        return REFUSE_BAD_KIND;
    }
    if (kind_facts(u->kind)->build == 0) {
        return REFUSE_CLASS;
    }
    if (!free_cell(a, x, y)) {
        return REFUSE_OCCUPIED;
    }
    if (a->field.enabled) {
        const int last = a->field.side[u->side].last_trap;
        if (last > 0 && a->turn - last < 4) return REFUSE_BUSY;
        for (int i = 0; i < a->trap_count; i++) {
            const Trap *t = &a->traps[i];
            if (ours(t, u->side) && !t->gone && abs(t->x - x) + abs(t->y - y) <= 1) return REFUSE_OCCUPIED;
        }
    }
    if (arena_traps_set(a, u->side) >= arena_traps_max(a)) {
        return REFUSE_TRAPS_MAX;
    }
    return arena_stock(a, u->side, MAT_SCRAP) >= trap_cost(kind) ? REFUSE_NONE : REFUSE_POOR;
}

/* An engineer or a miner takes it apart; anybody else, one time in three,
 * sets it off on itself. Either way it is gone, and its scrap is the
 * colony's. */
static void disarm(Arena *a, int index, const Intent *act, int x, int y, ArenaLog *log)
{
    Unit *u = &a->units[index];
    Trap *t = &a->traps[arena_trap_at(a, x, y)];
    const bool sure = u->kind == UNIT_ENGINEER || u->kind == UNIT_MINER || ours(t, u->side);
    const bool slipped = !sure && draw(a) % SLIPS == 0;
    if (slipped) {
        strike(a, t, index, u->x, u->y, log);
    }
    t->uses = 0;
    t->gone = true;
    t->known[SIDE_COLONY] = t->known[SIDE_RIVAL] = false;
    a->colony[u->side].goods[MAT_SCRAP - 1] += 1;
    tell(log, EV_DISARMED, u, t, slipped, act->line);
}

static void refuse(Arena *a, Unit *u, int x, int y, ArenaRefusal why, int line, ArenaLog *log);

static void set(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    const TrapKind kind = (TrapKind)act->what;
    if (!lay(a, kind, x, y, (int)u->side + 1)) {
        refuse(a, u, x, y, REFUSE_TRAPS_MAX, act->line, log);
        return;
    }
    FieldStats *f = &a->field.side[u->side];
    f->last_trap = a->turn;
    if (kind == TRAP_GLUE && f->reinforced > 0) {
        a->traps[arena_trap_at(a, x, y)].uses++;
        f->reinforced--;
    }
    material_spend(&a->colony[u->side], &(Price){{0, 0, 0, trap_cost(kind)}});
    tell(log, EV_TRAP_SET, u, &a->traps[arena_trap_at(a, x, y)], 0, act->line);
}

static void refuse(Arena *a, Unit *u, int x, int y, ArenaRefusal why, int line, ArenaLog *log)
{
    u->invalid++;
    a->colony[u->side].stats.refused++;
    arena_emit(log, (ArenaEvent){.kind = EV_INVALID, .unit = u->id, .other = -1, .x = x, .y = y, .value = (int)why, .line = line, .side = u->side});
}

/* After the moves: a cell may have filled, or the trap gone off already. */
void traps_act(Arena *a, const Intent *acts, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!u->alive || (acts[i].kind != ACT_DISARM && acts[i].kind != ACT_SET_TRAP)) {
            continue;
        }
        const int x = u->x + dir_dx(acts[i].dir);
        const int y = u->y + dir_dy(acts[i].dir);
        const ArenaRefusal why = traps_check(a, u, &acts[i], x, y);
        if (why != REFUSE_NONE) {
            refuse(a, u, x, y, why, acts[i].line, log);
        } else if (acts[i].kind == ACT_DISARM) {
            disarm(a, i, &acts[i], x, y, log);
        } else {
            set(a, u, &acts[i], x, y, log);
        }
    }
}

/* --- time and sight ------------------------------------------------------------------- */

/* The senses come back, and so do the cells a ROT spoiled. */
void traps_tick(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        a->units[i].jammed -= a->units[i].jammed > 0;
    }
    for (int i = 0; i < a->trap_count; i++) {
        Trap *t = &a->traps[i];
        if (a->field.expires[i] > 0 && a->turn >= a->field.expires[i]) t->gone = true;
        if (t->fade == 0 || --t->fade > 0) {
            continue;
        }
        for (int d = 0; d < DIR_COUNT; d++) {
            const int x = t->x + dir_dx(d);
            const int y = t->y + dir_dy(d);
            if ((t->rotted & (1u << d)) != 0 && a->tile[y][x] == TILE_CORRUPT) {
                a->tile[y][x] = TILE_FLOOR;
                a->amount[y][x] = 0;
                arena_emit(log, (ArenaEvent){.kind = EV_CLEANED, .unit = -1, .other = -1, .x = x, .y = y, .side = SIDE_BUGS});
            }
        }
        t->rotted = 0;
    }
}

int trap_sense(const Unit *u)
{
    if (u->jammed > 0) {
        return 0;
    }
    return (u->kind == UNIT_SCOUT ? 2 : 1) + (u->item == ITEM_LAMP ? 1 : 0);
}

static bool sensed(const Arena *a, Side side, int x, int y)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && u->side == side && abs(u->x - x) + abs(u->y - y) <= trap_sense(u)) {
            return true;
        }
    }
    return false;
}

/* Who comes near enough learns what is there, and that a spent one is
 * gone; until then a colony goes by what it knew. */
void traps_spot(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->trap_count; i++) {
        Trap *t = &a->traps[i];
        t->gone = t->gone || a->tile[t->y][t->x] != TILE_FLOOR;
        for (int c = 0; c < COLONIES; c++) {
            if (!t->gone && ours(t, (Side)c)) {
                t->known[c] = true;
                continue;
            }
            if (!a->colony[c].playing || !sensed(a, (Side)c, t->x, t->y)) {
                continue;
            }
            if (!t->gone && !t->known[c] && log != NULL) {
                tell_seen(log, t, (Side)c);
            }
            t->known[c] = !t->gone;
        }
    }
}
