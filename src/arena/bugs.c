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

typedef struct {
    int x, y;
    int reach;      /* a rat nearer than this is worth the detour */
} BugGoal;

/* Bites whatever is next to it: a rat first, then the nest or a work. */
static bool bite(const Arena *a, const Unit *u, Intent *in)
{
    for (int d = 0; d < DIR_COUNT; d++) {
        const int o = arena_unit_at(a, u->x + dir_dx(d), u->y + dir_dy(d));
        if (o >= 0 && a->units[o].side != SIDE_BUGS) {
            in->kind = ACT_ATTACK;
            in->dir = d;
            return true;
        }
    }
    for (int d = 0; d < DIR_COUNT; d++) {
        const int x = u->x + dir_dx(d);
        const int y = u->y + dir_dy(d);
        if (arena_in_bounds(a, x, y) && (a->tile[y][x] == TILE_NEST || a->tile[y][x] == TILE_BUILDING)) {
            in->kind = ACT_ATTACK;
            in->dir = d;
            return true;
        }
    }
    return false;
}

/* Who has a hive patrols around it, or goes where it was called. */
static BugGoal hive_goal(const Arena *a, const Unit *u, const Insect *b)
{
    const Hive *h = &a->field.hive[b->hive];
    const unsigned genes = a->evolution.genes[b->hive];
    BugGoal goal = {a->spawn_x[b->hive], a->spawn_y[b->hive], BUG_SENSE + 1 + h->level};
    goal.reach += (genes & GENE(G_SENSE) ? 1 : 0) + (genes & GENE(G_ECHO) ? 2 : 0) + (b->species == BUG_MOTH ? 2 : 0);
    if (h->rally_until > a->turn) {
        goal.x = h->rally_x;
        goal.y = h->rally_y;
    } else {
        const int d = (a->turn / 8 + u->id) % DIR_COUNT;
        const int range = 3 + h->level + (genes & GENE(G_TRAIL) ? 3 : 0);
        goal.x += range * dir_dx(d);
        goal.y += range * dir_dy(d);
    }
    return goal;
}

static BugGoal bug_goal(const Arena *a, const Unit *u, const Insect *b)
{
    if (a->field.enabled && b->hive >= 0) {
        return hive_goal(a, u, b);
    }
    const Colony *near = &a->colony[nearest_nest(a, u)];
    return (BugGoal){near->nest_x, near->nest_y, BUG_SENSE + 1};
}

/* The nearest rat within reach, unless a lure hides its colony. */
static void smell_rats(const Arena *a, const Unit *u, BugGoal *goal)
{
    for (int k = 0; k < a->unit_count; k++) {
        const Unit *r = &a->units[k];
        const int dist = abs(r->x - u->x) + abs(r->y - u->y);
        if (r->alive && r->side != SIDE_BUGS && a->field.side[r->side].lure_until <= a->turn && dist < goal->reach) {
            *goal = (BugGoal){r->x, r->y, dist};
        }
    }
}

static void walk_or_wander(const Arena *a, const Unit *u, const BugGoal *goal, uint32_t *luck, Intent *in)
{
    int d = step_toward(a, u, goal->x, goal->y);
    if (d < 0) {
        d = (int)(next(luck) % DIR_COUNT);  /* stuck: wander */
        if (!walkable(a, u->x + dir_dx(d), u->y + dir_dy(d))) {
            return;
        }
    }
    in->kind = ACT_MOVE;
    in->dir = d;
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
        if ((a->turn + u->id) % 2 != 0 || bite(a, u, in)) {
            continue;  /* bugs are slow: they act every other turn */
        }
        const Insect *b = &a->field.bug[i];
        BugGoal goal = bug_goal(a, u, b);
        smell_rats(a, u, &goal);
        const bool still = b->species == BUG_SPIDER && goal.reach > 2 && a->turn % 6 >= 2; /* it waits in its web */
        if (!still) {
            walk_or_wander(a, u, &goal, &luck, in);
        }
    }
}
