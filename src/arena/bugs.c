#include "arena/rules.h"

#include <stdlib.h>
#include <string.h>

enum { BUG_SENSE = 5 }; /* a bug goes for a rat this close, otherwise for a nest */

static uint32_t next(uint32_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 17;
    *x ^= *x << 5;
    return *x;
}

static int nearest_nest(const Arena *a, const Unit *u)
{
    const Colony *c = a->colony;
    int home = abs(c[0].nest_x - u->x) + abs(c[0].nest_y - u->y);
    int rival = abs(c[1].nest_x - u->x) + abs(c[1].nest_y - u->y);
    return c[1].playing && rival < home ? SIDE_RIVAL : SIDE_COLONY;
}

static bool walkable(const Arena *a, int x, int y)
{
    return arena_in_bounds(a, x, y) && a->tile[y][x] == TILE_FLOOR;
}

static int step_toward(const Arena *a, const Unit *u, int tx, int ty)
{
    int dx = tx - u->x;
    int dy = ty - u->y;
    int horizontal = dx > 0 ? DIR_EAST : DIR_WEST;
    int vertical = dy > 0 ? DIR_SOUTH : DIR_NORTH;
    int first = abs(dx) >= abs(dy) ? horizontal : vertical;
    int second = first == horizontal ? vertical : horizontal;
    if ((first == horizontal ? dx : dy) != 0 &&
        walkable(a, u->x + dir_dx(first), u->y + dir_dy(first))) {
        return first;
    }
    if ((second == horizontal ? dx : dy) != 0 &&
        walkable(a, u->x + dir_dx(second), u->y + dir_dy(second))) {
        return second;
    }
    return -1;
}

void arena_bug_intents(const Arena *a, Intent intents[ARENA_MAX_UNITS])
{
    uint32_t luck = a->rng; /* the random detours do not change the state */
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (!u->alive || u->side != SIDE_BUGS) {
            continue;
        }
        Intent *in = &intents[i];
        memset(in, 0, sizeof *in);
        if ((a->turn + u->id) % 2 != 0) {
            continue;  /* bugs are slow: they act every other turn */
        }
        /* bite whatever is next to it: a rat first, then the nest */
        for (int d = 0; d < DIR_COUNT && in->kind == ACT_NONE; d++) {
            int o = arena_unit_at(a, u->x + dir_dx(d), u->y + dir_dy(d));
            if (o >= 0 && a->units[o].side != SIDE_BUGS) {
                in->kind = ACT_ATTACK;
                in->dir = d;
            }
        }
        for (int d = 0; d < DIR_COUNT && in->kind == ACT_NONE; d++) {
            int x = u->x + dir_dx(d);
            int y = u->y + dir_dy(d);
            if (arena_in_bounds(a, x, y) && (a->tile[y][x] == TILE_NEST || a->tile[y][x] == TILE_BUILDING)) {
                in->kind = ACT_ATTACK;
                in->dir = d;
            }
        }
        if (in->kind != ACT_NONE) {
            continue;
        }
        int near = nearest_nest(a, u);
        int tx = a->colony[near].nest_x;
        int ty = a->colony[near].nest_y;
        const Insect *b = &a->field.bug[i];
        int best = BUG_SENSE + 1;
        if (a->field.enabled && b->hive >= 0) {
            const Hive *h = &a->field.hive[b->hive];
            tx = a->spawn_x[b->hive];
            ty = a->spawn_y[b->hive];
            unsigned genes = a->evolution.genes[b->hive];
            best += (genes & GENE(G_SENSE) ? 1 : 0) + (genes & GENE(G_ECHO) ? 2 : 0);
            best += h->level + (b->species == BUG_MOTH ? 2 : 0);
            if (h->rally_until > a->turn) {
                tx = h->rally_x;
                ty = h->rally_y;
            } else {
                int d = (a->turn / 8 + u->id) % DIR_COUNT;
                tx += (3 + h->level + (genes & GENE(G_TRAIL) ? 3 : 0)) * dir_dx(d);
                ty += (3 + h->level + (genes & GENE(G_TRAIL) ? 3 : 0)) * dir_dy(d);
            }
        }
        for (int k = 0; k < a->unit_count; k++) {
            const Unit *r = &a->units[k];
            int dist = abs(r->x - u->x) + abs(r->y - u->y);
            if (r->alive && r->side != SIDE_BUGS && a->field.side[r->side].lure_until > a->turn) continue;
            if (r->alive && r->side != SIDE_BUGS && dist < best) {
                best = dist;
                tx = r->x;
                ty = r->y;
            }
        }
        if (b->species == BUG_SPIDER && best > 2 && a->turn % 6 >= 2) continue;
        int d = step_toward(a, u, tx, ty);
        if (d < 0) {
            d = (int)(next(&luck) % DIR_COUNT);  /* stuck: wander */
            if (!walkable(a, u->x + dir_dx(d), u->y + dir_dy(d))) {
                continue;
            }
        }
        in->kind = ACT_MOVE;
        in->dir = d;
    }
}
