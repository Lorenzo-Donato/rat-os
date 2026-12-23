/* What a program asks about its rat and the map around. */
#include <stdlib.h>

#include "arena/bot_api.h"
#include "arena/bot_api_parts.h"

/* The rat being asked; for the whole colony, someone who stands on the
 * nest and carries nothing. */
const Unit *caller(const BotCtx *c)
{
    static Unit nobody;
    if (c->index >= 0) {
        return &c->arena->units[c->index];
    }
    nobody = (Unit){.side = c->side, .x = c->arena->colony[c->side].nest_x, .y = c->arena->colony[c->side].nest_y};
    return &nobody;
}

const Colony *our_colony(const BotCtx *c)
{
    return &c->arena->colony[c->side];
}

/* --- reading the world ------------------------------------------------------- */

int32_t api_my_id(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->id;
}

int32_t api_my_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->x;
}

int32_t api_my_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->y;
}

int32_t api_my_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->hp;
}

int32_t api_my_cargo(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->cargo;
}

int32_t api_cargo_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->cargo_max;
}

int32_t api_turn(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->turn + 1;  /* the turn being decided */
}

int32_t api_map_width(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->w;
}

int32_t api_map_height(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->h;
}

int32_t api_nest_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return our_colony(ctx)->nest_x;
}

int32_t api_nest_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return our_colony(ctx)->nest_y;
}

int32_t api_stored(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return our_colony(ctx)->stored;
}

int32_t api_goal(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->goal;
}

/* The tile as the colony remembers it. Off the map reads as a wall. */
int32_t api_look(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1])) {
        return TILE_WALL;
    }
    return our_colony(ctx)->seen[args[1]][args[0]];
}

/* Bytes left in a deposit the colony can see now; -1 if it cannot. */
int32_t api_crumbs(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !our_colony(ctx)->visible[args[1]][args[0]]) {
        return -1;
    }
    return a->tile[args[1]][args[0]] == TILE_CRUMBS ? a->amount[args[1]][args[0]] : 0;
}

int32_t api_unit_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !our_colony(ctx)->visible[args[1]][args[0]]) {
        return WHO_UNKNOWN;
    }
    int u = arena_unit_at(a, args[0], args[1]);
    if (u < 0) {
        return WHO_NOBODY;
    }
    return a->units[u].side == ((BotCtx *)ctx)->side ? WHO_ALLY : WHO_ENEMY;
}

/* What this rat may still think this turn, and how hot its head is. */
int32_t api_steps_left(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    int left = bot_budget(c->arena, c->side) - c->report->steps - vm_host_steps();
    return left > 0 ? left : 0;
}

int32_t api_heat(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->heat;
}

/* --- the colony ---------------------------------------------------------------- */

int32_t api_my_kind(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)caller(ctx)->kind;
}

static int grid_distance(const Unit *u, int x, int y)
{
    int dx = x > u->x ? x - u->x : u->x - x;
    int dy = y > u->y ? y - u->y : u->y - y;
    return dx + dy;
}

/* The nearest cell the colony remembers with this on it. Ties go to the
 * one nearer the colony's own corner, so both sides of a mirrored map
 * get mirrored answers. The walls around the map cannot be dug: no use
 * finding them. */
static bool on_edge(const Arena *a, int x, int y)
{
    return x == 0 || y == 0 || x == a->w - 1 || y == a->h - 1;
}

static bool nearest_cell(const BotCtx *c, int what, int *fx, int *fy)
{
    const Arena *a = c->arena;
    const Unit *u = caller(c);
    const Colony *colony = our_colony(c);
    const int step = c->side == SIDE_RIVAL ? -1 : 1;
    const int x_start = step < 0 ? a->w - 1 : 0;
    const int y_start = step < 0 ? a->h - 1 : 0;
    const int x_end = step < 0 ? -1 : a->w;
    const int y_end = step < 0 ? -1 : a->h;
    const bool wall = what == TILE_WALL;
    int best = ARENA_MAX_W + ARENA_MAX_H;
    for (int y = y_start; y != y_end; y += step) {
        int vertical = abs(u->y - y);
        if (vertical >= best || (wall && (y == 0 || y == a->h - 1))) continue;
        for (int x = x_start; x != x_end; x += step) {
            if (colony->seen[y][x] != what || (wall && on_edge(a, x, y))) continue;
            int dist = vertical + abs(u->x - x);
            if (dist == 0 || dist >= best) continue;
            best = dist;
            *fx = x;
            *fy = y;
            if (best == 1) return true;
        }
    }
    return best < ARENA_MAX_W + ARENA_MAX_H;
}

/* This round nothing answers "where is it", except to a scout: see
 * ROUND_JAMMING. Nor, to a rat that a NOISE trap caught, for a while. */
bool deaf(const void *ctx)
{
    return (((const BotCtx *)ctx)->arena->now == ROUND_JAMMING && caller(ctx)->kind != UNIT_SCOUT) || caller(ctx)->jammed > 0;
}

/* nearest_x and nearest_y usually come in pairs. Cache misses too.
 * The VM still charges each call and jamming is checked every time. */
static int nearest_coordinate(BotCtx *c, int what, bool column)
{
    if (deaf(c)) return -1;
    if (!c->nearest.valid || c->nearest.what != what) {
        c->nearest.x = c->nearest.y = -1;
        nearest_cell(c, what, &c->nearest.x, &c->nearest.y);
        c->nearest.what = what;
        c->nearest.valid = true;
    }
    return column ? c->nearest.x : c->nearest.y;
}

int32_t api_nearest_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return nearest_coordinate(ctx, args[0], true);
}

int32_t api_nearest_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return nearest_coordinate(ctx, args[0], false);
}

/* The nearest enemy in sight, or NULL. */
static const Unit *nearest_enemy(const BotCtx *c)
{
    const Unit *best = NULL;
    for (int i = 0; i < c->arena->unit_count; i++) {
        const Unit *u = &c->arena->units[i];
        if (u->alive && u->side != c->side && our_colony(c)->visible[u->y][u->x] &&
            (best == NULL || grid_distance(caller(c), u->x, u->y) < grid_distance(caller(c), best->x, best->y))) {
            best = u;
        }
    }
    return best;
}

int32_t api_enemy_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Unit *u = nearest_enemy(ctx);
    return u != NULL ? u->x : -1;
}

int32_t api_enemy_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Unit *u = nearest_enemy(ctx);
    return u != NULL ? u->y : -1;
}

/* The kind of the building at a cell in sight; negative if a rival's. */
int32_t api_building_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    if (!arena_in_bounds(c->arena, args[0], args[1]) || !our_colony(c)->visible[args[1]][args[0]]) {
        return 0;
    }
    int b = arena_building_at(c->arena, args[0], args[1]);
    if (b < 0) {
        return 0;
    }
    int kind = (int)c->arena->buildings[b].kind;
    return c->arena->buildings[b].side == c->side ? kind : -kind;
}

/* Same visibility rules as building_at. */
int32_t api_integrity(void *ctx, const int32_t *args, int argc)
{
    const BotCtx *c = ctx;
    if (!api_building_at(ctx, args, argc)) return 0;
    int b = arena_building_at(c->arena, args[0], args[1]);
    return arena_integrity(c->arena, &c->arena->buildings[b]);
}

int32_t api_work_left(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    int b = arena_building_at(c->arena, args[0], args[1]);
    return b >= 0 && c->arena->buildings[b].side == c->side ? c->arena->buildings[b].work : 0;
}

int32_t api_count(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_count(c->arena, c->side, (Kind)args[0]);
}

int32_t api_price(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return arena_price(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, (Kind)args[0]);
}
