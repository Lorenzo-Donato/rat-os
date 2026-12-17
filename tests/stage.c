#include "stage.h"

#include <string.h>

Arena world;
ArenaLog events;
TurnInput input;

const ArenaEvent *stage_told(EventKind kind)
{
    for (int i = 0; i < events.count; i++) {
        if (events.events[i].kind == kind) {
            return &events.events[i];
        }
    }
    return NULL;
}

bool stage_refused(ArenaRefusal why)
{
    const ArenaEvent *ev = stage_told(EV_INVALID);
    return ev != NULL && ev->value == (int)why;
}

void stage_turn(void)
{
    arena_resolve_turn(&world, &input, &events);
    memset(&input, 0, sizeof input);
}

/* Nothing but floor and the nests, with one rat of each side: the first
 * at (6,3), the other at (6,8). */
Unit *stage_open(Kind kind)
{
    arena_generate(&world, &(BattleSetup){.size = 12}, 5);
    for (int y = 1; y < world.h - 1; y++) {
        for (int x = 1; x < world.w - 1; x++) {
            world.tile[y][x] = world.tile[y][x] == TILE_NEST ? TILE_NEST : TILE_FLOOR;
            world.amount[y][x] = 0;
        }
    }
    world.bug_max = 0;
    world.crumbs = 0;
    world.find_count = 0;
    bool placed[COLONIES] = {false, false};
    for (int i = 0; i < world.unit_count; i++) {
        Unit *u = &world.units[i];
        u->alive = side_is_colony(u->side) && !placed[u->side];
        if (u->alive) {
            placed[u->side] = true;
            u->x = 6;
            u->y = u->side == SIDE_COLONY ? 3 : 8;
        }
    }
    memset(&input, 0, sizeof input);
    Unit *u = &world.units[0];
    u->kind = kind;
    u->cargo_max = kind_facts(kind)->cargo;
    u->attack = kind_facts(kind)->attack;
    u->hp = u->max_hp = kind_facts(kind)->hp;
    return u;
}

/* The rival's one, as an index. */
int stage_other(void)
{
    for (int i = 0; i < world.unit_count; i++) {
        if (world.units[i].alive && world.units[i].side == SIDE_RIVAL) {
            return i;
        }
    }
    return -1;
}

/* One more rat for a side. */
Unit *stage_join(Side side, Kind kind, int x, int y)
{
    for (int i = 0; i < world.unit_count; i++) {
        Unit *u = &world.units[i];
        if (!u->alive && u->side == side) {
            u->alive = true;
            u->kind = kind;
            u->x = x;
            u->y = y;
            u->hp = u->max_hp = kind_facts(kind)->hp;
            u->attack = kind_facts(kind)->attack;
            return u;
        }
    }
    return NULL;
}

Building *stage_raise(Side side, Kind kind, int x, int y)
{
    Building *b = &world.buildings[world.building_count++];
    *b = (Building){.kind = kind, .side = side, .x = x, .y = y, .hp = kind_facts(kind)->hp, .level = 1};
    world.tile[y][x] = TILE_BUILDING;
    return b;
}
