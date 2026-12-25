#include <stdlib.h>
#include <string.h>

#include "arena/rules.h"

/* xorshift32: small, fast and the same on every platform */
uint32_t arena_random(Arena *a)
{
    uint32_t x = a->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->rng = x;
    return x;
}

int dir_dx(int dir)
{
    return dir == DIR_EAST ? 1 : dir == DIR_WEST ? -1 : 0;
}

int dir_dy(int dir)
{
    return dir == DIR_SOUTH ? 1 : dir == DIR_NORTH ? -1 : 0;
}

bool arena_in_bounds(const Arena *a, int x, int y)
{
    return x >= 0 && y >= 0 && x < a->w && y < a->h;
}

int arena_unit_at(const Arena *a, int x, int y)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && u->x == x && u->y == y) {
            return i;
        }
    }
    return -1;
}

const Unit *arena_unit_by_id(const Arena *a, int id)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].id == id) {
            return &a->units[i];
        }
    }
    return NULL;
}

int arena_population(const Arena *a, Side side)
{
    int n = 0;
    for (int i = 0; i < a->unit_count; i++) {
        n += a->units[i].alive && a->units[i].side == side;
    }
    return n;
}

int arena_colony_alive(const Arena *a)
{
    return arena_population(a, SIDE_COLONY);
}

/* A new unit. A fallen bug's slot is reused; a rat's only when there is
 * no other room (its record stays for the diagnostics). */
static int free_slot(const Arena *a, Side side)
{
    for (int i = 0; i < a->unit_count && side == SIDE_BUGS; i++) {
        if (!a->units[i].alive && a->units[i].side == SIDE_BUGS) {
            return i;
        }
    }
    if (a->unit_count < ARENA_MAX_UNITS) {
        return a->unit_count;
    }
    for (int i = 0; i < a->unit_count; i++) {
        if (!a->units[i].alive) {
            return i;
        }
    }
    return -1;
}

int arena_add_unit(Arena *a, Side side, Kind kind, int x, int y)
{
    static const KindFacts bug = {.hp = 3, .attack = 1};
    int slot = free_slot(a, side);
    if (slot < 0) {
        return -1;
    }
    a->unit_count += slot == a->unit_count;
    const KindFacts *f = side == SIDE_BUGS ? &bug : kind_facts(kind);
    Unit *u = &a->units[slot];
    memset(u, 0, sizeof *u);
    u->id = a->next_id++;
    u->side = side;
    u->kind = kind;
    u->alive = true;
    u->x = x;
    u->y = y;
    u->max_hp = u->hp = f->hp;
    u->cargo_max = f->cargo;
    u->attack = f->attack;
    if (side_is_colony(side)) {
        const bool *tech = a->colony[side].tech;
        u->pilot = a->colony[side].born++ % 2;
        u->cargo_max += tech[TECH_CHEEKS] && f->cargo > 0 ? 2 : 0;
        u->attack += tech[TECH_TEETH] && class_fights(kind) ? 1 : 0;
        u->breath = f->breath;
    }
    if (a->field.enabled) ecology_birth(a, slot);
    return slot;
}

int arena_nest_at(const Arena *a, int x, int y)
{
    int c = 0;
    while (c < COLONIES && !(a->colony[c].playing && a->colony[c].nest_x == x && a->colony[c].nest_y == y)) {
        c++;
    }
    return c;
}

static void look_around(Arena *a, Side side, int cx, int cy, int range)
{
    Colony *c = &a->colony[side];
    for (int dy = -range; dy <= range; dy++) {
        int reach = range - abs(dy);
        for (int x = cx - reach; x <= cx + reach; x++) {
            int y = cy + dy;
            if (!arena_in_bounds(a, x, y)) {
                continue;
            }
            bool rival = a->tile[y][x] == TILE_NEST && arena_nest_at(a, x, y) != (int)side;
            c->visible[y][x] = true;
            c->seen[y][x] = rival ? TILE_RIVAL_NEST : a->tile[y][x];
        }
    }
}

void arena_update_vision(Arena *a)
{
    for (int i = 0; i < COLONIES; i++) {
        Colony *c = &a->colony[i];
        memset(c->visible, 0, sizeof c->visible);
        if (c->playing) { /* a colony always knows its own nest */
            c->seen[c->nest_y][c->nest_x] = TILE_NEST;
        }
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && side_is_colony(u->side)) {
            look_around(a, u->side, u->x, u->y, u->jammed > 0 ? 1 : kind_facts(u->kind)->vision + worn(u, ITEM_LAMP));
        }
    }
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind != KIND_NONE && b->work == 0) {
            look_around(a, b->side, b->x, b->y, kind_facts(b->kind)->vision + (b->kind == BUILD_RADAR ? 2 * (b->level - 1) : 0));
            if (b->kind == BUILD_MONUMENT) { /* nobody misses it */
                look_around(a, side_other(b->side), b->x, b->y, 1);
            }
        }
    }
    for (int i = 0; arena_colony_rules(a) && i < COLONIES; i++) {
        if (!a->colony[i].playing) continue;
        look_around(a, (Side)i, a->colony[i].nest_x, a->colony[i].nest_y, ARENA_VISION);
    }
}

/* Reads one character of the map. Returns false if it means nothing. */
static bool place_tile(Arena *a, const ArenaScenario *sc, int x, int y)
{
    a->tile[y][x] = TILE_FLOOR;
    switch (sc->rows[y][x]) {
    case '#':
        a->tile[y][x] = TILE_WALL;
        return true;
    case '*':
        a->tile[y][x] = TILE_CRUMBS;
        a->amount[y][x] = (uint8_t)sc->deposit_amount;
        return true;
    case 'N':
        a->tile[y][x] = TILE_NEST;
        a->colony[SIDE_COLONY].playing = true;
        a->colony[SIDE_COLONY].nest_x = x;
        a->colony[SIDE_COLONY].nest_y = y;
        return true;
    case 'b':
        if (a->spawn_count < ARENA_MAX_SPAWNS) {
            a->spawn_x[a->spawn_count] = x;
            a->spawn_y[a->spawn_count] = y;
            a->spawn_count++;
        }
        return true;
    case 'X':
        a->target_x = x;
        a->target_y = y;
        return true;
    case 'M': return gear_place(a, ITEM_BAG, 1, x, y);
    case 'L': return gear_place(a, ITEM_LAMP, 1, x, y);
    case 'V': return gear_place(a, ITEM_FAN, 1, x, y);
    case '^': return traps_place(a, x, y);
    case 'r':
    case 'B':
    case '.':
        return true;
    default:
        return false;
    }
}

/* Units are numbered in reading order, rats first, so ids do not depend on
 * anything else. */
static bool place_units(Arena *a, const ArenaScenario *sc, char mark, Side side)
{
    bool engineer = sc->goal_kind == GOAL_FORTIFY || sc->goal_kind == GOAL_GUARD;
    Kind kind = side == SIDE_BUGS ? KIND_NONE : engineer ? UNIT_ENGINEER : UNIT_WORKER;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            if (sc->rows[y][x] == mark && arena_add_unit(a, side, kind, x, y) < 0) {
                return false;
            }
        }
    }
    return true;
}

/* The map as it is drawn, row by row. False if it is no rectangle that
 * fits, has a mark nobody knows, or no nest. */
static bool load_map(Arena *a, const ArenaScenario *sc)
{
    while (a->h <= ARENA_MAX_H && sc->rows[a->h] != NULL) {
        a->h++;
    }
    if (a->h == 0 || a->h > ARENA_MAX_H) {
        return false;
    }
    a->w = (int)strlen(sc->rows[0]);
    if (a->w == 0 || a->w > ARENA_MAX_W) {
        return false;
    }
    for (int y = 0; y < a->h; y++) {
        if ((int)strlen(sc->rows[y]) != a->w) {
            return false;
        }
        for (int x = 0; x < a->w; x++) {
            if (!place_tile(a, sc, x, y)) {
                return false;
            }
        }
    }
    return a->colony[SIDE_COLONY].playing;
}

/* What a goal starts with. False if the map lacks what it needs. */
static bool prepare_goal(Arena *a, GoalKind goal)
{
    Colony *home = &a->colony[SIDE_COLONY];
    if ((goal == GOAL_FORTIFY || goal == GOAL_GUARD) && a->target_x < 0) return false;
    if (goal == GOAL_FORTIFY) {
        a->tile[a->target_y][a->target_x] = TILE_BUILDING;
        a->buildings[a->building_count++] = (Building){.kind = BUILD_TOWER, .level = 1, .hp = 1,
            .side = SIDE_RIVAL, .x = a->target_x, .y = a->target_y};
        home->stored = 15;
        home->goods[MAT_STONE - 1] = 6;
        home->goods[MAT_WOOD - 1] = 3;
    } else if (goal == GOAL_GUARD) {
        home->goods[MAT_SCRAP - 1] = 2;
    } else if (goal == GOAL_RECOVER) {
        if (!a->unit_count || a->units[0].side != SIDE_COLONY) return false;
        a->units[0].breath = 1;
    } else if (goal == GOAL_SUPPLY) {
        home->stored = 3;
    }
    return true;
}

static void copy_limits(Arena *a, const ArenaScenario *sc, uint32_t seed)
{
    a->goal = sc->goal_kind == GOAL_REACH ? 1 : sc->goal;
    a->max_turns = sc->max_turns;
    a->bug_first_turn = sc->bug_first_turn;
    a->bug_every = sc->bug_every > 0 ? sc->bug_every : 1;
    a->bug_max = sc->bug_max;
    a->seed = seed;
    a->rng = seed != 0 ? seed : 0x9E3779B9u;
}

bool arena_load(Arena *a, const ArenaScenario *sc, uint32_t seed)
{
    memset(a, 0, sizeof *a);
    memset(a->colony[SIDE_COLONY].seen, TILE_UNKNOWN, sizeof a->colony[SIDE_COLONY].seen);
    a->target_x = a->target_y = -1;
    a->next_id = 1;
    if (!load_map(a, sc)) {
        return false;
    }
    a->goal_kind = sc->goal_kind;
    if (arena_colony_rules(a)) {
        a->field.enabled = 3;
        a->colony[SIDE_COLONY].nest_hp = NEST_HP;
    }
    if (!place_units(a, sc, 'r', SIDE_COLONY) || !place_units(a, sc, 'B', SIDE_BUGS)) {
        return false;
    }
    copy_limits(a, sc, seed);
    if (!prepare_goal(a, sc->goal_kind)) {
        return false;
    }
    if (sc->rounds || sc->goal_kind == GOAL_SUPPLY) {
        rounds_begin(a, PACE_WILD);
        if (sc->first_event != ROUND_CALM) {
            a->next = sc->first_event; /* a lesson that needs one event in particular */
        }
    }
    a->outcome = OUTCOME_RUNNING;
    arena_update_vision(a);
    gear_spot(a, NULL);
    traps_spot(a, NULL);
    return true;
}
