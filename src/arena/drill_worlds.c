/* The rooms where the API is practiced. */
#include <stdlib.h>
#include <string.h>

#include "arena/drill_parts.h"
#include "arena/traps_parts.h"

int drill_random(DrillWorld *w, int n)
{
    uint32_t x = w->luck;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    w->luck = x;
    return (int)((x >> 8) % (uint32_t)n);
}

int drill_between(DrillWorld *w, int low, int high)
{
    return low + drill_random(w, high - low + 1);
}

Colony *drill_home(DrillWorld *w)
{
    return &w->arena.colony[w->side];
}

static void settle(Arena *a, Side side, int x, int y)
{
    Colony *c = &a->colony[side];
    c->playing = true;
    c->nest_x = x;
    c->nest_y = y;
    c->nest_hp = NEST_HP;
    a->tile[y][x] = TILE_NEST;
    memset(c->seen, TILE_UNKNOWN, sizeof c->seen);
}

void drill_room(DrillWorld *w, int cols, int rows)
{
    Arena *a = &w->arena;
    memset(a, 0, sizeof *a);
    a->w = cols;
    a->h = rows;
    a->target_x = a->target_y = -1;
    a->next_id = 1;
    a->goal_kind = GOAL_RIVAL;
    a->field.enabled = 3;
    a->max_turns = 200;
    a->bug_every = 1;
    a->seed = a->rng = a->luck = a->find_luck = a->trap_luck = w->luck;
    a->turn = 1 + drill_random(w, 12);
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            a->tile[y][x] = x == 0 || y == 0 || x == cols - 1 || y == rows - 1 ? TILE_WALL : TILE_FLOOR;
        }
    }
    settle(a, SIDE_COLONY, ROOM_NEST_X, ROOM_NEST_Y);
    settle(a, SIDE_RIVAL, cols - 2, 1);
    drill_unit(w, w->side == SIDE_RIVAL ? SIDE_COLONY : SIDE_RIVAL, UNIT_WORKER, cols - 2, 2);
}

Unit *drill_unit(DrillWorld *w, Side side, Kind kind, int x, int y)
{
    const int slot = arena_add_unit(&w->arena, side, kind, x, y);
    return &w->arena.units[slot >= 0 ? slot : 0];
}

/* Floor there and on the four sides, and nobody near. */
static bool roomy(const Arena *a, int x, int y)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (abs(a->units[i].x - x) + abs(a->units[i].y - y) < 3) {
            return false;
        }
    }
    bool free = a->tile[y][x] == TILE_FLOOR;
    for (int d = 0; d < DIR_COUNT; d++) {
        free = free && a->tile[y + dir_dy(d)][x + dir_dx(d)] == TILE_FLOOR;
    }
    return free;
}

Unit *drill_rat(DrillWorld *w, Kind kind)
{
    const Arena *a = &w->arena;
    int x = 0;
    int y = 0;
    for (int tries = 0; tries < 200; tries++) {
        x = drill_between(w, 4, a->w - 4);
        y = drill_between(w, 2, a->h - 3);
        if (roomy(a, x, y)) {
            break;
        }
    }
    return drill_unit(w, w->side, kind, x, y);
}

Unit *drill_rat_by_nest(DrillWorld *w, Kind kind)
{
    const Colony *c = drill_home(w);
    return drill_unit(w, w->side, kind, c->nest_x + 1, c->nest_y);
}

Unit *drill_bug(DrillWorld *w, Species species, int x, int y)
{
    Unit *u = drill_unit(w, SIDE_BUGS, KIND_NONE, x, y);
    w->arena.field.bug[u - w->arena.units].species = species;
    return u;
}

void drill_deposit(DrillWorld *w, Tile tile, int x, int y, int amount)
{
    w->arena.tile[y][x] = (int8_t)tile;
    w->arena.amount[y][x] = (uint8_t)amount;
}

Building *drill_work(DrillWorld *w, Side side, Kind kind, int x, int y)
{
    Arena *a = &w->arena;
    Building *b = &a->buildings[a->building_count++];
    *b = (Building){.kind = kind, .side = side, .x = x, .y = y, .hp = kind_facts(kind)->hp, .level = 1};
    a->tile[y][x] = TILE_BUILDING;
    return b;
}

void drill_trap(DrillWorld *w, TrapKind kind, int x, int y, bool ours)
{
    Arena *a = &w->arena;
    if (trap_lay(a, kind, x, y, ours ? (int)w->side + 1 : 0)) {
        a->traps[arena_trap_at(a, x, y)].known[w->side] = true;
    }
}

void drill_item(DrillWorld *w, Item item, int quality, int x, int y)
{
    Arena *a = &w->arena;
    if (gear_place(a, item, quality, x, y)) {
        a->finds[a->find_count - 1].known[w->side] = true;
    }
}

void drill_rich(DrillWorld *w)
{
    Colony *c = drill_home(w);
    c->stored = 60;
    for (int m = 0; m < GOODS; m++) {
        c->goods[m] = 30;
    }
}

void drill_told(DrillWorld *w, ArenaEvent ev)
{
    arena_emit(&w->last, ev);
}

static uint32_t luck_of(const char *id, int number)
{
    uint32_t h = 2166136261u;
    for (; *id; id++) {
        h = (h ^ (uint8_t)*id) * 16777619u;
    }
    h = (h ^ (uint32_t)(number + 1)) * 2654435761u;
    return h != 0 ? h : 1;
}

/* What the colony knows when the turn begins. */
static void open_eyes(DrillWorld *w)
{
    Arena *a = &w->arena;
    arena_update_vision(a);
    gear_spot(a, NULL);
    traps_spot(a, NULL);
    Colony *c = drill_home(w);
    for (int y = 0; y < a->h && !w->fog; y++) {
        for (int x = 0; x < a->w; x++) {
            const bool theirs = a->tile[y][x] == TILE_NEST && arena_nest_at(a, x, y) != (int)w->side;
            c->seen[y][x] = theirs ? TILE_RIVAL_NEST : a->tile[y][x];
        }
    }
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        u->seen[w->side] = u->side != w->side && c->visible[u->y][u->x];
    }
}

void drill_world(const Drill *d, int number, DrillWorld *out)
{
    memset(out, 0, sizeof *out);
    out->number = number;
    out->luck = luck_of(d->id, number);
    drill_room(out, ROOM_W, ROOM_H);
    d->make(out);
    open_eyes(out);
}
