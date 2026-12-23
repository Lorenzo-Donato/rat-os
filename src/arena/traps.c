#include <stdlib.h>

#include "arena/rules.h"
#include "arena/traps_parts.h"
#include "core/i18n.h"

/* A generator of its own: the maps and the finds of a seed stay what they were. */
uint32_t trap_draw(Arena *a)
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

bool trap_ours(const Trap *t, Side side)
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
    return i < 0 ? 0 : trap_ours(&a->traps[i], side) ? -(int)a->traps[i].kind : (int)a->traps[i].kind;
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
        n += !a->traps[i].gone && trap_ours(&a->traps[i], side);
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

bool trap_lay(Arena *a, TrapKind kind, int x, int y, int owner)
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
    if (!trap_lay(a, TRAP_GLUE, x, y, 0)) {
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

bool trap_free_cell(const Arena *a, int x, int y)
{
    return a->tile[y][x] == TILE_FLOOR && arena_unit_at(a, x, y) < 0 && arena_find_at(a, x, y) < 0 && arena_trap_at(a, x, y) < 0 &&
           !task_marked(a, x, y);
}

bool traps_biological(Arena *a, TrapKind kind, int x, int y)
{
    if (!arena_in_bounds(a, x, y) || !trap_free_cell(a, x, y) || arena_traps_set(a, SIDE_BUGS) >= arena_traps_max(a)) return false;
    for (int i = 0; i < a->trap_count; i++) {
        const Trap *t = &a->traps[i];
        if (!t->gone && abs(t->x - x) + abs(t->y - y) <= 1) return false;
    }
    if (!trap_lay(a, kind, x, y, SIDE_BUGS + 1)) return false;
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
    const bool room = reached[y][x] && trap_free_cell(a, x, y) && trap_free_cell(a, mx, my) && (mx != x || my != y);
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
        const int x = 1 + (int)(trap_draw(a) % (uint32_t)(a->w - 2));
        const int y = 1 + (int)(trap_draw(a) % (uint32_t)(a->h - 2));
        if (hidden(a, reached, x, y, tries)) {
            const TrapKind kind = (TrapKind)(TRAP_SPIKE + (int)(trap_draw(a) % (TRAP_COUNT - 1)));
            trap_lay(a, kind, x, y, 0);
            trap_lay(a, kind, a->w - 1 - x, a->h - 1 - y, 0);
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

void trap_tell(ArenaLog *log, EventKind kind, const Unit *u, const Trap *t, int value, int line)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = u != NULL ? u->id : -1, .other = (int)t->kind, .x = t->x, .y = t->y,
                                 .value = value, .line = line, .side = u != NULL ? u->side : SIDE_BUGS});
}

void trap_tell_seen(ArenaLog *log, const Trap *t, Side side)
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
int trap_strike(Arena *a, Trap *t, int index, int fx, int fy, ArenaLog *log)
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
        if (!u->alive || at < 0 || (u->x == from_x[i] && u->y == from_y[i]) || trap_ours(&a->traps[at], u->side)) {
            continue;
        }
        Trap *t = &a->traps[at];
        const bool knew = side_is_colony(u->side) && t->known[u->side];
        const int took = trap_strike(a, t, i, from_x[i], from_y[i], log);
        trap_tell(log, EV_SPRUNG, u, t, took, 0);
        spend(a, t, u->side);
        if (!knew && side_is_colony(u->side) && !t->gone) {
            trap_tell_seen(log, t, u->side);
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
