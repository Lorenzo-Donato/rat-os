/* What a unit may do now: the check that runs before a turn and explains
 * a refusal. */
#include "arena/rules.h"
#include "arena/turn.h"

/* --- checking ------------------------------------------------------------------ */

/* What comes out of a tile, MAT_COUNT if nothing does. */
Matter material_in(int tile)
{
    return tile == TILE_CRUMBS ? MAT_BYTES : tile == TILE_GROVE ? MAT_WOOD : tile == TILE_HEAP ? MAT_SCRAP : MAT_COUNT;
}

static ArenaRefusal check_gather(const Arena *a, const Unit *u, int tile)
{
    if (material_in(tile) == MAT_COUNT) {
        return REFUSE_NOT_DEPOSIT;
    }
    if (u->cargo_max == 0 || u->kind == UNIT_CARRIER) {
        return REFUSE_CLASS;
    }
    if (spell_on(a, u->side, SPELL_RUSH)) {
        return REFUSE_SPELL;
    }
    if (u->cargo > 0 && u->load != material_in(tile)) {
        return REFUSE_MIXED;
    }
    return u->cargo >= u->cargo_max ? REFUSE_CARGO_FULL : REFUSE_NONE;
}

/* Its own nest, a finished store, a pipe that leads to one, or an ally
 * with room. */
static ArenaRefusal check_drop(const Arena *a, const Unit *u, int x, int y)
{
    int b = arena_building_at(a, x, y);
    int o = arena_unit_at(a, x, y);
    bool store = b >= 0 && a->buildings[b].side == u->side && a->buildings[b].kind == BUILD_STORE && a->buildings[b].work == 0;
    bool piped = b >= 0 && arena_piped(a, u->side, x, y);
    bool ally = o >= 0 && arena_colony_rules(a) && a->units[o].side == u->side;
    if (arena_nest_at(a, x, y) != (int)u->side && !store && !piped && !ally) {
        return REFUSE_NOT_NEST;
    }
    if (u->cargo == 0) {
        return REFUSE_CARGO_EMPTY;
    }
    if (ally && a->units[o].cargo > 0 && a->units[o].load != u->load) {
        return REFUSE_MIXED;
    }
    return ally && a->units[o].cargo >= a->units[o].cargo_max ? REFUSE_CARGO_FULL : REFUSE_NONE;
}

/* Something an attack may land on: an enemy, or its nest or works. */
static bool turn_hostile(const Arena *a, const Unit *u, int x, int y)
{
    int o = arena_unit_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int nest = arena_nest_at(a, x, y);
    return o >= 0 ? a->units[o].side != u->side
                  : (b >= 0 && a->buildings[b].side != u->side) || (nest < COLONIES && nest != (int)u->side);
}

bool arena_aim(const Arena *a, const Unit *u, int dir, int *x, int *y)
{
    const int reach = side_is_colony(u->side) ? kind_facts(u->kind)->reach : 1;
    for (int r = 1; r <= reach && u->attack > 0; r++) {
        *x = u->x + r * dir_dx(dir);
        *y = u->y + r * dir_dy(dir);
        if (!arena_in_bounds(a, *x, *y)) {
            return false;
        }
        if (turn_hostile(a, u, *x, *y)) {
            return true;
        }
        if (a->tile[*y][*x] != TILE_FLOOR || arena_unit_at(a, *x, *y) >= 0) {
            return false; /* something in the way */
        }
    }
    return false;
}

static ArenaRefusal check_attack(const Arena *a, const Unit *u, int dir, int x, int y)
{
    if (kind_facts(u->kind)->reach > 1 && u->side != SIDE_BUGS && !spell_on(a, u->side, SPELL_SHIELD)) {
        return arena_aim(a, u, dir, &x, &y) ? REFUSE_NONE : REFUSE_NO_TARGET;
    }
    int nest = arena_nest_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int o = arena_unit_at(a, x, y);
    if (u->attack == 0) {
        return REFUSE_CLASS;
    }
    if (spell_on(a, u->side, SPELL_SHIELD)) {
        return REFUSE_SPELL;
    }
    if (u->side == SIDE_BUGS && (nest < COLONIES || b >= 0)) {
        return REFUSE_NONE; /* bugs gnaw at anything */
    }
    if (arena_colony_rules(a) && ((nest < COLONIES && nest != (int)u->side) || (b >= 0 && a->buildings[b].side != u->side))) {
        return REFUSE_NONE;
    }
    if (o < 0) {
        return nest < COLONIES || b >= 0 ? REFUSE_FRIENDLY : REFUSE_NO_TARGET;
    }
    return a->units[o].side == u->side ? REFUSE_FRIENDLY : REFUSE_NONE;
}

ArenaRefusal arena_check(const Arena *a, int index, const Intent *in)
{
    const Unit *u = &a->units[index];
    if (in->kind == ACT_NONE || in->kind == ACT_STAY) {
        return REFUSE_NONE;
    }
    if (in->kind == ACT_PRESS) {
        return u->stunned > 0 ? REFUSE_STUNNED : task_check_press(a, u);
    }
    if (in->dir < 0 || in->dir >= DIR_COUNT) {
        return REFUSE_BAD_DIR;
    }
    int x = u->x + dir_dx(in->dir);
    int y = u->y + dir_dy(in->dir);
    if (!arena_in_bounds(a, x, y)) {
        return REFUSE_EDGE;
    }
    if (u->stunned > 0) {
        return REFUSE_STUNNED;
    }
    if (run_locked(a, u->side, in)) {
        return REFUSE_LOCKED;
    }
    ArenaRefusal tired = effort_check(a, u, in);
    if (tired != REFUSE_NONE) {
        return tired;
    }
    int t = a->tile[y][x];
    switch (in->kind) {
    case ACT_MOVE: return t == TILE_FLOOR ? REFUSE_NONE : t == TILE_WALL ? REFUSE_WALL : REFUSE_INTO_THING;
    case ACT_GATHER: return check_gather(a, u, t);
    case ACT_DROP: return check_drop(a, u, x, y);
    case ACT_ATTACK: return check_attack(a, u, in->dir, x, y);
    case ACT_DISARM:
    case ACT_SET_TRAP: return u->side == SIDE_BUGS ? REFUSE_CLASS : traps_check(a, u, in, x, y);
    default: return works_check(a, index, in, x, y);
    }
}
