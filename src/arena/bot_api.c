#include "arena/bot_api.h"
#include "arena/run.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The rat being asked; for the whole colony, someone who stands on the
 * nest and carries nothing. */
static const Unit *me(const BotCtx *c)
{
    static Unit nobody;
    if (c->index >= 0) {
        return &c->arena->units[c->index];
    }
    nobody = (Unit){.side = c->side, .x = c->arena->colony[c->side].nest_x, .y = c->arena->colony[c->side].nest_y};
    return &nobody;
}

static const Colony *ours(const BotCtx *c)
{
    return &c->arena->colony[c->side];
}

/* --- reading the world ------------------------------------------------------- */

static int32_t api_my_id(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->id;
}

static int32_t api_my_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->x;
}

static int32_t api_my_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->y;
}

static int32_t api_my_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->hp;
}

static int32_t api_my_cargo(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->cargo;
}

static int32_t api_cargo_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->cargo_max;
}

static int32_t api_turn(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->turn + 1;  /* the turn being decided */
}

static int32_t api_map_width(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->w;
}

static int32_t api_map_height(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->h;
}

static int32_t api_nest_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->nest_x;
}

static int32_t api_nest_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->nest_y;
}

static int32_t api_stored(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->stored;
}

static int32_t api_goal(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->goal;
}

/* The tile as the colony remembers it. Off the map reads as a wall. */
static int32_t api_look(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1])) {
        return TILE_WALL;
    }
    return ours(ctx)->seen[args[1]][args[0]];
}

/* Bytes left in a deposit the colony can see now; -1 if it cannot. */
static int32_t api_crumbs(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !ours(ctx)->visible[args[1]][args[0]]) {
        return -1;
    }
    return a->tile[args[1]][args[0]] == TILE_CRUMBS ? a->amount[args[1]][args[0]] : 0;
}

enum { WHO_UNKNOWN = -1, WHO_NOBODY = 0, WHO_ALLY = 1, WHO_ENEMY = 2 };

static int32_t api_unit_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !ours(ctx)->visible[args[1]][args[0]]) {
        return WHO_UNKNOWN;
    }
    int u = arena_unit_at(a, args[0], args[1]);
    if (u < 0) {
        return WHO_NOBODY;
    }
    return a->units[u].side == ((BotCtx *)ctx)->side ? WHO_ALLY : WHO_ENEMY;
}

/* What this rat may still think this turn, and how hot its head is. */
static int32_t api_steps_left(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    int left = bot_budget(c->arena, c->side) - c->report->steps - vm_host_steps();
    return left > 0 ? left : 0;
}

static int32_t api_heat(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->heat;
}

/* --- the colony ---------------------------------------------------------------- */

static int32_t api_my_kind(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)me(ctx)->kind;
}

static int distance(const Unit *u, int x, int y)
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
    const Unit *u = me(c);
    const Colony *colony = ours(c);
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
static bool deaf(const void *ctx)
{
    return (((const BotCtx *)ctx)->arena->now == ROUND_JAMMING && me(ctx)->kind != UNIT_SCOUT) || me(ctx)->jammed > 0;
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

static int32_t api_nearest_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return nearest_coordinate(ctx, args[0], true);
}

static int32_t api_nearest_y(void *ctx, const int32_t *args, int argc)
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
        if (u->alive && u->side != c->side && ours(c)->visible[u->y][u->x] &&
            (best == NULL || distance(me(c), u->x, u->y) < distance(me(c), best->x, best->y))) {
            best = u;
        }
    }
    return best;
}

static int32_t api_enemy_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Unit *u = nearest_enemy(ctx);
    return u != NULL ? u->x : -1;
}

static int32_t api_enemy_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Unit *u = nearest_enemy(ctx);
    return u != NULL ? u->y : -1;
}

/* The kind of the building at a cell in sight; negative if a rival's. */
static int32_t api_building_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    if (!arena_in_bounds(c->arena, args[0], args[1]) || !ours(c)->visible[args[1]][args[0]]) {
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
static int32_t api_integrity(void *ctx, const int32_t *args, int argc)
{
    const BotCtx *c = ctx;
    if (!api_building_at(ctx, args, argc)) return 0;
    int b = arena_building_at(c->arena, args[0], args[1]);
    return arena_integrity(c->arena, &c->arena->buildings[b]);
}

static int32_t api_work_left(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    int b = arena_building_at(c->arena, args[0], args[1]);
    return b >= 0 && c->arena->buildings[b].side == c->side ? c->arena->buildings[b].work : 0;
}

static int32_t api_count(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_count(c->arena, c->side, (Kind)args[0]);
}

static int32_t api_price(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return arena_price(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, (Kind)args[0]);
}

/* --- materials and crafts ----------------------------------------------------- */

static int32_t api_stock(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_stock(c->arena, c->side, (Matter)args[0]);
}

/* price() tells the bytes; this, any material. */
static int32_t api_cost(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Price cost = arena_cost(c->arena, c->side, (Kind)args[0]);
    return args[1] >= 0 && args[1] < MAT_COUNT ? cost.of[args[1]] : 0;
}

static int32_t api_affordable(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Price p = arena_cost(c->arena, c->side, (Kind)args[0]);
    return arena_affords(c->arena, c->side, &p);
}

/* What is left to gather at a cell in sight; -1 out of sight. */
static int32_t api_left_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !ours(ctx)->visible[args[1]][args[0]]) {
        return -1;
    }
    int t = a->tile[args[1]][args[0]];
    return t == TILE_CRUMBS || t == TILE_GROVE || t == TILE_HEAP ? a->amount[args[1]][args[0]] : 0;
}

static int32_t api_my_load(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)me(ctx)->load;
}

static int32_t api_breath(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->breath;
}

static int32_t api_breath_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_breath_max(me(ctx));
}

static int32_t api_my_item(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)me(ctx)->item;
}

static int32_t api_my_grade(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->quality;
}

static int32_t api_grade(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_best_item(c->arena, c->side, (Item)args[0]);
}

static int32_t api_gives(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return item_effect((Item)args[0], args[1]);
}

/* --- what lies on the ground --- */

static int32_t api_finds(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    int known[ARENA_MAX_FINDS];
    return arena_known_finds(c->arena, c->side, known);
}

static const Find *find_of(const BotCtx *c, int32_t i, const char *fn)
{
    int known[ARENA_MAX_FINDS];
    const int n = arena_known_finds(c->arena, c->side, known);
    const bool there = i >= 0 && i < n;
    if (!there) {
        vm_host_fail("%s(%d): finds() diz quantos objetos a colônia conhece, e o primeiro é o 0", fn, i);
    }
    return &c->arena->finds[there ? known[i] : 0];
}

static int32_t api_find_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return find_of(ctx, args[0], "find_x")->x;
}

static int32_t api_find_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return find_of(ctx, args[0], "find_y")->y;
}

static int32_t api_find_item(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return (int32_t)find_of(ctx, args[0], "find_item")->item;
}

static int32_t api_find_grade(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return find_of(ctx, args[0], "find_grade")->quality;
}

/* --- what lies hidden --- */

static int32_t api_traps(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    int known[ARENA_MAX_TRAPS];
    return arena_known_traps(c->arena, c->side, known);
}

static const Trap *trap_of(const BotCtx *c, int32_t i, const char *fn)
{
    int known[ARENA_MAX_TRAPS];
    const int n = arena_known_traps(c->arena, c->side, known);
    const bool there = i >= 0 && i < n;
    if (!there) {
        vm_host_fail("%s(%d): traps() diz quantas armadilhas a colônia conhece, e a primeira é a 0", fn, i);
    }
    return &c->arena->traps[there ? known[i] : 0];
}

static int32_t api_trap_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return trap_of(ctx, args[0], "trap_x")->x;
}

static int32_t api_trap_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return trap_of(ctx, args[0], "trap_y")->y;
}

/* Negative if it is the colony's own. */
static int32_t api_trap_kind(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Trap *t = trap_of(c, args[0], "trap_kind");
    return arena_trap_seen(c->arena, c->side, t->x, t->y);
}

static int32_t api_trap_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_trap_seen(c->arena, c->side, args[0], args[1]);
}

static int32_t api_trap_cost(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return trap_cost((TrapKind)args[0]);
}

static int32_t api_jammed(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->jammed;
}

/* The direction in which an attack would land now, or -1. */
static int32_t api_aim(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    int x;
    int y;
    for (int d = 0; c->index >= 0 && d < DIR_COUNT; d++) {
        if (arena_aim(c->arena, me(c), d, &x, &y) && ours(c)->visible[y][x]) {
            return d;
        }
    }
    return -1;
}

/* Where the program asked the colony for something. */
static void note_order(const BotCtx *c)
{
    c->order->line = vm_host_line();
    *c->ordered_in = vm_host_file();
}

static int32_t api_craft(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->craft == 0) {
        o->craft = args[0] > 0 && args[0] < ITEM_COUNT ? args[0] : ITEM_COUNT;
        note_order(ctx);
    }
    return 0;
}

static int32_t api_crafting(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)ours(ctx)->job.item;
}

static int32_t api_items(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    int n = 0;
    for (int q = 0; q < QUALITIES && args[0] > ITEM_NONE && args[0] < ITEM_COUNT; q++) {
        n += ours(ctx)->items[args[0]][q];
    }
    return n;
}

static int32_t api_adopt(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->adopt == 0) {
        o->adopt = args[0];
        note_order(ctx);
    }
    return 0;
}

static int32_t api_vocation(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)ours(ctx)->vocation;
}

static Side foes(const BotCtx *c)
{
    return c->side == SIDE_COLONY ? SIDE_RIVAL : SIDE_COLONY;
}

static int32_t api_monument_left(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_monument_left(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side);
}

static int32_t api_rival_monument(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_monument_left(((BotCtx *)ctx)->arena, foes(ctx));
}

/* Where the rival's stands: everyone sees it. */
static const Building *their_monument(const BotCtx *c)
{
    for (int i = 0; i < c->arena->building_count; i++) {
        const Building *b = &c->arena->buildings[i];
        if (b->kind == BUILD_MONUMENT && b->side == foes(c) && b->work == 0) {
            return b;
        }
    }
    return NULL;
}

static int32_t api_monument_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Building *b = their_monument(ctx);
    return b != NULL ? b->x : -1;
}

static int32_t api_monument_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Building *b = their_monument(ctx);
    return b != NULL ? b->y : -1;
}

static int32_t api_population(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return arena_population(c->arena, c->side);
}

static int32_t api_population_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return arena_population_max(c->arena, c->side);
}

static int32_t api_nest_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->nest_hp;
}

static int32_t api_debt(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->debt;
}

static int32_t api_knows(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return args[0] >= 0 && args[0] < TECH_COUNT && ours(ctx)->tech[args[0]];
}

/* Only with cartography researched. */
static int32_t api_route(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Unit *u = me(c);
    return ours(c)->tech[TECH_MAP] && !deaf(c) ? arena_route(c->arena, c->side, u->x, u->y, args[0], args[1]) : -1;
}

/* Past the part that is everyone's, only what grab() gave. */
static void check_shared(const BotCtx *c, int32_t slot, const char *fn)
{
    if (slot < 0 || slot >= ARENA_SHARED_MAX) {
        vm_host_fail("%s(%d): o mural da colônia tem %d posições, de 0 a %d", fn, slot, ARENA_SHARED, ARENA_SHARED - 1);
    }
    if (slot >= ARENA_SHARED && !archive_holds(c->arena, c->side, slot)) {
        vm_host_fail("%s(%d): esse pedaço do arquivo não foi pedido com grab(), ou já foi devolvido", fn, slot);
    }
}

static int32_t api_shared(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_shared(ctx, args[0], "shared");
    return ours(ctx)->shared[args[0]];
}

static int32_t api_grab(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    return c->arena->goal_kind == GOAL_RIVAL ? archive_grab(c->arena, c->side, args[0]) : -1;
}

static int32_t api_release(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    if (!archive_release(c->arena, c->side, args[0])) {
        vm_host_fail("release(%d): nenhum pedaço do arquivo começa aí", args[0]);
    }
    return 0;
}

static int32_t api_share(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_shared(ctx, args[0], "share");
    BotCtx *c = ctx;
    c->arena->colony[c->side].shared[args[0]] = args[1];
    return 0;
}

/* The first order of each sort in a turn is the one that counts. */
static int32_t api_recruit(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->recruit == 0) {
        o->recruit = args[0];
        note_order(ctx);
    }
    return 0;
}

static int32_t api_research(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->research == 0) {
        o->research = args[0] + 1;
        note_order(ctx);
    }
    return 0;
}

/* --- rounds and spells ------------------------------------------------- */

static int32_t api_event(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)arena_told(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side);
}

static int32_t api_next_event(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_forecast(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side);
}

static int32_t api_round_left(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_round_left(((BotCtx *)ctx)->arena);
}

static int32_t api_charge(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->charge;
}

static int32_t api_spell(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)ours(ctx)->spell;
}

static int32_t api_rival_spell(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return (int32_t)c->arena->colony[c->side == SIDE_COLONY ? SIDE_RIVAL : SIDE_COLONY].spell;
}

static int32_t api_spell_price(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return spell_price(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, (Spell)args[0]);
}

static int32_t api_formed(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return arena_formed(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, (Spell)args[0]);
}

static int32_t api_cast(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->cast == 0) {
        o->cast = args[0];
        note_order(ctx);
    }
    return 0;
}

static int32_t api_piped(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return arena_piped(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, args[0], args[1]);
}

/* --- acting ------------------------------------------------------------------ */

static bool named_after(const VmSnapshot *m, int i)
{
    for (int k = i + 1; k < m->object_count; k++) {
        if (strcmp(m->objects[k].name, m->objects[i].name) == 0) {
            return true;
        }
    }
    return false;
}

/* Writes the plain variables alive now, innermost first. One hidden by
 * another of the same name is left out, and so is one without a value. */
void bot_note_variables(const VmSnapshot *m, char *out, size_t size)
{
    out[0] = 0;
    for (int i = m->object_count - 1; i >= 0; i--) {
        const VmObject *o = &m->objects[i];
        bool plain = !o->heap && !o->pointers && !o->record && o->cells == 1 && o->shown == 1;
        if (!plain || !m->written[o->first] || named_after(m, i)) {
            continue;
        }
        char item[VM_LABEL_BYTES + 16];
        int n = snprintf(item, sizeof item, "%s%s=%d", out[0] != 0 ? "  " : "", o->name, (int)m->cells[o->first]);
        size_t used = strlen(out);
        if (used + (size_t)n + 1 > size) {
            return;
        }
        memcpy(out + used, item, (size_t)n + 1);
    }
}

static int32_t act_on(void *ctx, ActionKind kind, int dir, int what)
{
    BotCtx *c = ctx;
    if (!c->may_act || c->intent->kind != ACT_NONE) {
        if (c->report->ignored == 0) {
            c->report->ignored_line = vm_host_line();
        }
        c->report->ignored++;
        return 0;
    }
    c->intent->kind = kind;
    c->intent->dir = dir;
    c->intent->what = what;
    c->intent->line = vm_host_line();
    c->report->acted_in = vm_host_file();
    VmSnapshot now;
    vm_host_memory(&now);
    bot_note_variables(&now, c->report->seen, sizeof c->report->seen);
    return 0;
}

static int32_t act(void *ctx, ActionKind kind, int dir)
{
    return act_on(ctx, kind, dir, 0);
}

static int32_t api_build(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_BUILD, args[0], args[1]);
}

static int32_t api_reinforce(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_REINFORCE, args[0]);
}

static int32_t api_repair(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_REPAIR, args[0]);
}

static int32_t api_dig(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DIG, args[0]);
}

static int32_t api_salvage(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_SALVAGE, args[0]);
}

static int32_t api_equip(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_EQUIP, args[0], args[1]);
}

static int32_t api_hand(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_HAND, args[0]);
}

static int32_t api_disarm(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DISARM, args[0]);
}

static int32_t api_set_trap(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_SET_TRAP, args[0], args[1]);
}

static int32_t api_move(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_MOVE, args[0]);
}

static int32_t api_gather(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_GATHER, args[0]);
}

static int32_t api_drop(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DROP, args[0]);
}

static int32_t api_attack(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_ATTACK, args[0]);
}

/* A worker learns another trade from what is beside it. */
static int32_t api_train(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_TRAIN, args[0], args[1]);
}

static int32_t api_train_price(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return arena_train_price((Kind)args[0]);
}

/* --- memory between turns -------------------------------------------------------- */

static void check_slot(const BotCtx *c, int32_t slot, const char *fn)
{
    const int has = arena_memory(me(c));
    if (slot < 0 || slot >= has) {
        vm_host_fail("%s(%d): a memória do rato tem %d posições, de 0 a %d", fn, slot, has, has - 1);
    }
}

static int32_t api_memory_slots(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_memory(me(ctx));
}

static int32_t api_recall(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(ctx, args[0], "recall");
    return me(ctx)->memory[args[0]];
}

static int32_t api_remember(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(ctx, args[0], "remember");
    BotCtx *c = ctx;
    if (c->index < 0) {
        return 0; /* the colony as a whole writes on the board: share */
    }
    c->arena->units[c->index].memory[args[0]] = args[1];
    return 0;
}

/* --- the task of a run ------------------------------------------------------------ */

static const Task *task_of(const BotCtx *c)
{
    return &c->arena->task;
}

static void check_mark(const BotCtx *c, int32_t i, const char *fn)
{
    if (i < 0 || i >= task_of(c)->marks) {
        vm_host_fail("%s(%d): marks() diz quantas marcas há, e a primeira é a 0", fn, i);
    }
}

static int32_t api_marks(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return task_of(ctx)->marks;
}

static int32_t mark_place(const BotCtx *c, int32_t i, const char *fn, bool row)
{
    int x;
    int y;
    check_mark(c, i, fn);
    task_mark(c->arena, c->side, i, &x, &y);
    return row ? y : x;
}

static int32_t api_mark_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return mark_place(ctx, args[0], "mark_x", false);
}

static int32_t api_mark_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return mark_place(ctx, args[0], "mark_y", true);
}

static int32_t api_mark_value(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_mark(ctx, args[0], "mark_value");
    return task_of(ctx)->value[args[0]];
}

static int32_t api_mark_done(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_mark(ctx, args[0], "mark_done");
    return ours(ctx)->run.lit[args[0]];
}

/* One of ours stands on it. */
static int32_t api_mark_taken(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const int o = arena_unit_at(c->arena, mark_place(c, args[0], "mark_taken", false), mark_place(c, args[0], "mark_taken", true));
    return o >= 0 && c->arena->units[o].side == c->side;
}

static int32_t api_task_open(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return task_of(c)->kind != TASK_NONE && ours(c)->run.solved == 0;
}

/* Runs only: elsewhere a way is something to research. */
static int32_t api_toward(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Unit *u = me(c);
    return c->arena->run ? arena_toward(c->arena, c->side, u->x, u->y, args[0], args[1]) : -1;
}

static int32_t api_press(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return act(ctx, ACT_PRESS, 0);
}

static int32_t api_stay(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return act(ctx, ACT_STAY, 0);
}

static bool in_sight(const BotCtx *c, const int32_t *args)
{
    return arena_in_bounds(c->arena, args[0], args[1]) && ours(c)->visible[args[1]][args[0]];
}

static const Unit *observed(const BotCtx *c, const int32_t *args)
{
    if (!in_sight(c, args)) return NULL;
    int i = arena_unit_at(c->arena, args[0], args[1]);
    return i < 0 ? NULL : &c->arena->units[i];
}

static int32_t workshop_order(BotCtx *c, int id, int base, int limit)
{
    int32_t order = id > 0 && id < limit ? base + id : HYBRID_ORDER;
    if (!c->order->craft) {
        c->order->craft = order;
        note_order(c);
    }
    return 0;
}

static int32_t api_species_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    const Unit *u = observed(c, args);
    if (!in_sight(c, args)) return -1;
    return u && u->side == SIDE_BUGS ? a->field.bug[u - a->units].species : 0;
}

static int32_t api_opening(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return c->side == SIDE_RIVAL ? c->arena->evolution.lesson % 4 : 0;
}

static int32_t api_genes_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    if (!in_sight(c, args)) return -1;
    for (int i = 0; i < a->spawn_count; i++) {
        if (a->spawn_x[i] == args[0] && a->spawn_y[i] == args[1]) return (int32_t)a->evolution.genes[i];
    }
    return 0;
}

static int32_t api_hive_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    if (!in_sight(c, args)) return -1;
    for (int i = 0; a->field.enabled && i < a->spawn_count; i++) {
        if (a->spawn_x[i] == args[0] && a->spawn_y[i] == args[1]) return a->field.hive[i].level + 1;
    }
    return 0;
}

static int32_t api_ally_kind(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Unit *u = observed(c, args);
    return u && u->side == c->side ? (int)u->kind : 0;
}

static int32_t api_ally_item(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Unit *u = observed(c, args);
    return u && u->side == c->side ? (int)u->item : 0;
}

static int32_t api_components(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return args[0] > 0 && args[0] < BUG_COUNT ? a->field.side[c->side].components[args[0]] : 0;
}

static int32_t api_hybrid(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    return workshop_order(c, args[0], HYBRID_ORDER, BUG_COUNT);
}

static int32_t api_recycle(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    return workshop_order(c, args[0], RECYCLE_ORDER, ITEM_COUNT);
}

static int32_t api_studied(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return args[0] > 0 && args[0] < ITEM_COUNT && (a->field.side[c->side].studied & (1 << args[0])) != 0;
}

static int32_t api_research_price(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return arena_research_cost(a, c->side, (Tech)args[0]);
}

static int32_t api_trap_wait(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    int last = a->field.side[c->side].last_trap;
    return a->field.enabled && last && last + 3 > a->turn ? last + 3 - a->turn : 0;
}

static int32_t api_controlled(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return a->field.side[c->side].sectors;
}

static int32_t api_prosperity(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return a->field.side[c->side].prosperous;
}

static int32_t api_occupation(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return a->field.side[c->side].holding;
}

static const VmHostFunc api[] = {
    {"my_id", 0, false, api_my_id},
    {"my_x", 0, false, api_my_x},
    {"my_y", 0, false, api_my_y},
    {"my_hp", 0, false, api_my_hp},
    {"my_cargo", 0, false, api_my_cargo},
    {"cargo_max", 0, false, api_cargo_max},
    {"turn", 0, false, api_turn},
    {"map_width", 0, false, api_map_width},
    {"map_height", 0, false, api_map_height},
    {"nest_x", 0, false, api_nest_x},
    {"nest_y", 0, false, api_nest_y},
    {"stored", 0, false, api_stored},
    {"goal", 0, false, api_goal},
    {"look", 2, false, api_look},
    {"crumbs", 2, false, api_crumbs},
    {"unit_at", 2, false, api_unit_at},
    {"move", 1, true, api_move},
    {"gather", 1, true, api_gather},
    {"drop", 1, true, api_drop},
    {"attack", 1, true, api_attack},
    {"recall", 1, false, api_recall},
    {"remember", 2, true, api_remember},
    {"my_kind", 0, false, api_my_kind},
    {"nearest_x", 1, false, api_nearest_x},
    {"nearest_y", 1, false, api_nearest_y},
    {"enemy_x", 0, false, api_enemy_x},
    {"enemy_y", 0, false, api_enemy_y},
    {"building_at", 2, false, api_building_at},
    {"work_left", 2, false, api_work_left},
    {"count", 1, false, api_count},
    {"price", 1, false, api_price},
    {"population", 0, false, api_population},
    {"population_max", 0, false, api_population_max},
    {"nest_hp", 0, false, api_nest_hp},
    {"debt", 0, false, api_debt},
    {"knows", 1, false, api_knows},
    {"route", 2, false, api_route},
    {"shared", 1, false, api_shared},
    {"share", 2, true, api_share},
    {"build", 2, true, api_build},
    {"repair", 1, true, api_repair},
    {"recruit", 1, true, api_recruit},
    {"research", 1, true, api_research},
    {"dig", 1, true, api_dig},
    {"piped", 2, false, api_piped},
    {"event", 0, false, api_event},
    {"next_event", 0, false, api_next_event},
    {"round_left", 0, false, api_round_left},
    {"charge", 0, false, api_charge},
    {"spell", 0, false, api_spell},
    {"rival_spell", 0, false, api_rival_spell},
    {"spell_price", 1, false, api_spell_price},
    {"formed", 1, false, api_formed},
    {"cast", 1, true, api_cast},
    {"train", 2, true, api_train},
    {"train_price", 1, false, api_train_price},
    {"steps_left", 0, false, api_steps_left},
    {"heat", 0, false, api_heat},
    /* from here on a project's own function of the same name wins */
    {"stock", 1, false, api_stock},
    {"cost", 2, false, api_cost},
    {"affordable", 1, false, api_affordable},
    {"left_at", 2, false, api_left_at},
    {"my_load", 0, false, api_my_load},
    {"breath", 0, false, api_breath},
    {"breath_max", 0, false, api_breath_max},
    {"my_item", 0, false, api_my_item},
    {"aim", 0, false, api_aim},
    {"salvage", 1, true, api_salvage},
    {"equip", 2, true, api_equip},
    {"craft", 1, true, api_craft},
    {"crafting", 0, false, api_crafting},
    {"items", 1, false, api_items},
    {"adopt", 1, true, api_adopt},
    {"vocation", 0, false, api_vocation},
    {"grab", 1, false, api_grab},
    {"release", 1, true, api_release},
    {"monument_left", 0, false, api_monument_left},
    {"rival_monument", 0, false, api_rival_monument},
    {"monument_x", 0, false, api_monument_x},
    {"monument_y", 0, false, api_monument_y},
    {"marks", 0, false, api_marks},
    {"mark_x", 1, false, api_mark_x},
    {"mark_y", 1, false, api_mark_y},
    {"mark_value", 1, false, api_mark_value},
    {"mark_done", 1, false, api_mark_done},
    {"mark_taken", 1, false, api_mark_taken},
    {"task_open", 0, false, api_task_open},
    {"press", 0, true, api_press},
    {"stay", 0, true, api_stay},
    {"toward", 2, false, api_toward},
    {"finds", 0, false, api_finds},
    {"find_x", 1, false, api_find_x},
    {"find_y", 1, false, api_find_y},
    {"find_item", 1, false, api_find_item},
    {"find_grade", 1, false, api_find_grade},
    {"my_grade", 0, false, api_my_grade},
    {"grade", 1, false, api_grade},
    {"gives", 2, false, api_gives},
    {"memory_slots", 0, false, api_memory_slots},
    {"hand", 1, true, api_hand},
    {"traps", 0, false, api_traps},
    {"trap_x", 1, false, api_trap_x},
    {"trap_y", 1, false, api_trap_y},
    {"trap_kind", 1, false, api_trap_kind},
    {"trap_at", 2, false, api_trap_at},
    {"trap_cost", 1, false, api_trap_cost},
    {"jammed", 0, false, api_jammed},
    {"disarm", 1, true, api_disarm},
    {"set_trap", 2, true, api_set_trap},
    {"species_at", 2, false, api_species_at},
    {"hive_at", 2, false, api_hive_at},
    {"ally_kind", 2, false, api_ally_kind},
    {"ally_item", 2, false, api_ally_item},
    {"components", 1, false, api_components},
    {"hybrid", 1, true, api_hybrid},
    {"recycle", 1, true, api_recycle},
    {"studied", 1, false, api_studied},
    {"research_price", 1, false, api_research_price},
    {"trap_wait", 0, false, api_trap_wait},
    {"controlled", 0, false, api_controlled},
    {"prosperity", 0, false, api_prosperity},
    {"occupation", 0, false, api_occupation},
    {"opening", 0, false, api_opening},
    {"genes_at", 2, false, api_genes_at},
    {"integrity", 2, false, api_integrity},
    {"reinforce", 1, true, api_reinforce},
};

#define API_LATER 68 /* how many those are */

static const VmConst consts[] = {
    {"SPIDER", BUG_SPIDER},
    {"TERMITE", BUG_TERMITE},
    {"BEETLE", BUG_BEETLE},
    {"ANT", BUG_ANT},
    {"MOTH", BUG_MOTH},
    {"CORRUPTOR", BUG_CORRUPTOR},
    {"NORTH", DIR_NORTH}, {"EAST", DIR_EAST}, {"SOUTH", DIR_SOUTH}, {"WEST", DIR_WEST},
    {"UNKNOWN", TILE_UNKNOWN}, {"FLOOR", TILE_FLOOR}, {"WALL", TILE_WALL},
    {"CRUMBS", TILE_CRUMBS}, {"NEST", TILE_NEST},
    {"NOBODY", WHO_NOBODY}, {"ALLY", WHO_ALLY}, {"ENEMY", WHO_ENEMY},
    {"MEMORY_SLOTS", ARENA_MEMORY},
    {"BUILDING", TILE_BUILDING}, {"CORRUPT", TILE_CORRUPT}, {"RIVAL_NEST", TILE_RIVAL_NEST},
    {"STORE", BUILD_STORE}, {"FARM", BUILD_FARM}, {"TOWER", BUILD_TOWER}, {"BARRACKS", BUILD_BARRACKS},
    {"LAB", BUILD_LAB}, {"RADAR", BUILD_RADAR}, {"FENCE", BUILD_FENCE},
    {"WORKER", UNIT_WORKER}, {"SCOUT", UNIT_SCOUT}, {"SOLDIER", UNIT_SOLDIER}, {"ENGINEER", UNIT_ENGINEER},
    {"CARRIER", UNIT_CARRIER}, {"MEDIC", UNIT_MEDIC},
    {"CARTOGRAPHY", TECH_MAP}, {"BIG_CHEEKS", TECH_CHEEKS}, {"SHARP_TEETH", TECH_TEETH}, {"FAST_CLOCK", TECH_CLOCK},
    {"INN", BUILD_INN}, {"PIPE", BUILD_PIPE},
    {"CALM", ROUND_CALM}, {"CAVE_IN", ROUND_CAVE_IN}, {"OPENING", ROUND_OPENING}, {"FEAST", ROUND_FEAST},
    {"DROUGHT", ROUND_DROUGHT}, {"BLACKOUT", ROUND_BLACKOUT}, {"JAMMING", ROUND_JAMMING}, {"COLD", ROUND_COLD},
    {"SWARM", ROUND_SWARM}, {"SALE", ROUND_SALE},
    {"FLOW", SPELL_FLOW}, {"RUSH", SPELL_RUSH}, {"SHIELD", SPELL_SHIELD}, {"SWEEP", SPELL_SWEEP}, {"FORK", SPELL_FORK},
    {"GROVE", TILE_GROVE}, {"HEAP", TILE_HEAP},
    {"BYTES", MAT_BYTES}, {"WOOD", MAT_WOOD}, {"STONE", MAT_STONE}, {"SCRAP", MAT_SCRAP},
    {"CLINIC", BUILD_CLINIC}, {"KITCHEN", BUILD_KITCHEN}, {"WORKSHOP", BUILD_WORKSHOP}, {"ARCHIVE", BUILD_ARCHIVE},
    {"MONUMENT", BUILD_MONUMENT}, {"SLINGER", UNIT_SLINGER}, {"MINER", UNIT_MINER},
    {"BAG", ITEM_BAG}, {"BLADE", ITEM_BLADE}, {"ARMOR", ITEM_ARMOR}, {"BOOTS", ITEM_BOOTS}, {"LAMP", ITEM_LAMP},
    {"FAN", ITEM_FAN}, {"FLASK", ITEM_FLASK}, {"NOTES", ITEM_NOTES},
    {"FORESTERS", VOCATION_FORESTERS}, {"MASONS", VOCATION_MASONS}, {"TINKERS", VOCATION_TINKERS},
    {"SCHOLARS", VOCATION_SCHOLARS}, {"RAIDERS", VOCATION_RAIDERS},
    {"SPIKE", TRAP_SPIKE}, {"GLUE", TRAP_GLUE}, {"THIEF", TRAP_THIEF}, {"STEAM", TRAP_STEAM}, {"NOISE", TRAP_NOISE},
    {"ROT", TRAP_ROT},
};

#define API_COUNT ((int)(sizeof api / sizeof api[0]))
#define CONST_COUNT ((int)(sizeof consts / sizeof consts[0]))

const KnownWord *bot_words(int *count)
{
    static const KnownWord words[] = {
        {"my_id", "my_id()", HL_API}, {"my_x", "my_x()", HL_API}, {"my_y", "my_y()", HL_API},
        {"my_hp", "my_hp()", HL_API}, {"my_cargo", "my_cargo()", HL_API},
        {"cargo_max", "cargo_max()", HL_API}, {"turn", "turn()", HL_API},
        {"map_width", "map_width()", HL_API}, {"map_height", "map_height()", HL_API},
        {"nest_x", "nest_x()", HL_API}, {"nest_y", "nest_y()", HL_API}, {"stored", "stored()", HL_API},
        {"goal", "goal()", HL_API}, {"look", "look(x, y)", HL_API}, {"crumbs", "crumbs(x, y)", HL_API},
        {"unit_at", "unit_at(x, y)", HL_API}, {"move", "move(dir)", HL_MOVE},
        {"gather", "gather(dir)", HL_CARGO}, {"drop", "drop(dir)", HL_CARGO},
        {"attack", "attack(dir)", HL_FIGHT}, {"recall", "recall(i)", HL_API},
        {"remember", "remember(i, value)", HL_API}, {"my_kind", "my_kind()", HL_API},
        {"nearest_x", "nearest_x(what)", HL_API}, {"nearest_y", "nearest_y(what)", HL_API},
        {"enemy_x", "enemy_x()", HL_API}, {"enemy_y", "enemy_y()", HL_API},
        {"building_at", "building_at(x, y)", HL_API}, {"work_left", "work_left(x, y)", HL_API},
        {"count", "count(kind)", HL_API}, {"price", "price(kind)", HL_API},
        {"population", "population()", HL_API}, {"population_max", "population_max()", HL_API},
        {"nest_hp", "nest_hp()", HL_API}, {"debt", "debt()", HL_API}, {"knows", "knows(tech)", HL_API}, {"route", "route(x, y)", HL_API},
        {"shared", "shared(i)", HL_API}, {"share", "share(i, value)", HL_API},
        {"build", "build(dir, kind)", HL_CARGO}, {"repair", "repair(dir)", HL_CARGO},
        {"recruit", "recruit(kind)", HL_CARGO}, {"research", "research(tech)", HL_CARGO},
        {"dig", "dig(dir)", HL_MOVE}, {"piped", "piped(x, y)", HL_API}, {"event", "event()", HL_API},
        {"next_event", "next_event()", HL_API}, {"round_left", "round_left()", HL_API}, {"charge", "charge()", HL_API},
        {"spell", "spell()", HL_API}, {"rival_spell", "rival_spell()", HL_API},
        {"spell_price", "spell_price(spell)", HL_API}, {"formed", "formed(spell)", HL_API},
        {"cast", "cast(spell)", HL_FIGHT}, {"train", "train(dir, kind)", HL_CARGO},
        {"train_price", "train_price(kind)", HL_API}, {"steps_left", "steps_left()", HL_API}, {"heat", "heat()", HL_API},
        {"stock", "stock(material)", HL_API}, {"cost", "cost(kind, material)", HL_API},
        {"affordable", "affordable(kind)", HL_API}, {"left_at", "left_at(x, y)", HL_API},
        {"my_load", "my_load()", HL_API}, {"breath", "breath()", HL_API}, {"breath_max", "breath_max()", HL_API},
        {"my_item", "my_item()", HL_API}, {"aim", "aim()", HL_API}, {"salvage", "salvage(dir)", HL_CARGO},
        {"equip", "equip(dir, item)", HL_CARGO}, {"craft", "craft(item)", HL_CARGO}, {"crafting", "crafting()", HL_API},
        {"items", "items(item)", HL_API}, {"adopt", "adopt(vocation)", HL_CARGO}, {"vocation", "vocation()", HL_API},
        {"grab", "grab(n)", HL_API}, {"release", "release(i)", HL_API}, {"monument_left", "monument_left()", HL_API},
        {"rival_monument", "rival_monument()", HL_API}, {"monument_x", "monument_x()", HL_API},
        {"monument_y", "monument_y()", HL_API},
        {"marks", "marks()", HL_API}, {"mark_x", "mark_x(i)", HL_API}, {"mark_y", "mark_y(i)", HL_API},
        {"mark_value", "mark_value(i)", HL_API}, {"mark_done", "mark_done(i)", HL_API},
        {"mark_taken", "mark_taken(i)", HL_API}, {"task_open", "task_open()", HL_API},
        {"press", "press()", HL_CARGO}, {"stay", "stay()", HL_MOVE},
        {"toward", "toward(x, y)", HL_API},
        {"finds", "finds()", HL_API}, {"find_x", "find_x(i)", HL_API}, {"find_y", "find_y(i)", HL_API},
        {"find_item", "find_item(i)", HL_API}, {"find_grade", "find_grade(i)", HL_API},
        {"my_grade", "my_grade()", HL_API}, {"grade", "grade(item)", HL_API}, {"gives", "gives(item, grade)", HL_API},
        {"memory_slots", "memory_slots()", HL_API}, {"hand", "hand(dir)", HL_CARGO},
        {"traps", "traps()", HL_API}, {"trap_x", "trap_x(i)", HL_API}, {"trap_y", "trap_y(i)", HL_API},
        {"trap_kind", "trap_kind(i)", HL_API}, {"trap_at", "trap_at(x, y)", HL_API},
        {"trap_cost", "trap_cost(trap)", HL_API}, {"jammed", "jammed()", HL_API},
        {"disarm", "disarm(dir)", HL_CARGO}, {"set_trap", "set_trap(dir, trap)", HL_CARGO},
        {"species_at", "species_at(x, y)", HL_API},
        {"hive_at", "hive_at(x, y)", HL_API},
        {"ally_kind", "ally_kind(x, y)", HL_API},
        {"ally_item", "ally_item(x, y)", HL_API},
        {"components", "components(species)", HL_API},
        {"hybrid", "hybrid(species)", HL_CARGO},
        {"recycle", "recycle(item)", HL_CARGO},
        {"studied", "studied(item)", HL_API},
        {"research_price", "research_price(tech)", HL_API},
        {"trap_wait", "trap_wait()", HL_API},
        {"controlled", "controlled()", HL_API},
        {"prosperity", "prosperity()", HL_API},
        {"occupation", "occupation()", HL_API},
        {"opening", "opening()", HL_API},
        {"genes_at", "genes_at(x, y)", HL_API},
        {"integrity", "integrity(x, y)", HL_API}, {"reinforce", "reinforce(dir)", HL_CARGO},
        {"SPIDER", NULL, HL_API},
        {"TERMITE", NULL, HL_API},
        {"BEETLE", NULL, HL_API},
        {"ANT", NULL, HL_API},
        {"MOTH", NULL, HL_API},
        {"CORRUPTOR", NULL, HL_API},
        {"NORTH", NULL, HL_API}, {"EAST", NULL, HL_API},
        {"SOUTH", NULL, HL_API}, {"WEST", NULL, HL_API}, {"UNKNOWN", NULL, HL_API}, {"FLOOR", NULL, HL_API},
        {"WALL", NULL, HL_API}, {"CRUMBS", NULL, HL_API}, {"NEST", NULL, HL_API}, {"NOBODY", NULL, HL_API},
        {"ALLY", NULL, HL_API}, {"ENEMY", NULL, HL_API}, {"MEMORY_SLOTS", NULL, HL_API},
        {"BUILDING", NULL, HL_API}, {"CORRUPT", NULL, HL_API}, {"RIVAL_NEST", NULL, HL_API},
        {"STORE", NULL, HL_API}, {"FARM", NULL, HL_API}, {"TOWER", NULL, HL_API}, {"BARRACKS", NULL, HL_API},
        {"LAB", NULL, HL_API}, {"RADAR", NULL, HL_API}, {"FENCE", NULL, HL_API}, {"WORKER", NULL, HL_API},
        {"SCOUT", NULL, HL_API}, {"SOLDIER", NULL, HL_API}, {"ENGINEER", NULL, HL_API},
        {"CARRIER", NULL, HL_API}, {"MEDIC", NULL, HL_API}, {"CARTOGRAPHY", NULL, HL_API},
        {"BIG_CHEEKS", NULL, HL_API}, {"SHARP_TEETH", NULL, HL_API}, {"FAST_CLOCK", NULL, HL_API},
        {"INN", NULL, HL_API}, {"PIPE", NULL, HL_API}, {"CALM", NULL, HL_API}, {"CAVE_IN", NULL, HL_API},
        {"OPENING", NULL, HL_API}, {"FEAST", NULL, HL_API}, {"DROUGHT", NULL, HL_API}, {"BLACKOUT", NULL, HL_API},
        {"JAMMING", NULL, HL_API}, {"COLD", NULL, HL_API}, {"SWARM", NULL, HL_API}, {"SALE", NULL, HL_API},
        {"FLOW", NULL, HL_API}, {"RUSH", NULL, HL_API}, {"SHIELD", NULL, HL_API}, {"SWEEP", NULL, HL_API},
        {"FORK", NULL, HL_API}, {"GROVE", NULL, HL_API}, {"HEAP", NULL, HL_API}, {"BYTES", NULL, HL_API},
        {"WOOD", NULL, HL_API}, {"STONE", NULL, HL_API}, {"SCRAP", NULL, HL_API}, {"CLINIC", NULL, HL_API},
        {"KITCHEN", NULL, HL_API}, {"WORKSHOP", NULL, HL_API}, {"ARCHIVE", NULL, HL_API}, {"MONUMENT", NULL, HL_API},
        {"SLINGER", NULL, HL_API}, {"MINER", NULL, HL_API}, {"BAG", NULL, HL_API}, {"BLADE", NULL, HL_API},
        {"ARMOR", NULL, HL_API}, {"BOOTS", NULL, HL_API}, {"LAMP", NULL, HL_API}, {"FAN", NULL, HL_API},
        {"FLASK", NULL, HL_API}, {"NOTES", NULL, HL_API}, {"FORESTERS", NULL, HL_API},
        {"MASONS", NULL, HL_API}, {"TINKERS", NULL, HL_API}, {"SCHOLARS", NULL, HL_API}, {"RAIDERS", NULL, HL_API},
        {"SPIKE", NULL, HL_API}, {"GLUE", NULL, HL_API}, {"THIEF", NULL, HL_API}, {"STEAM", NULL, HL_API},
        {"NOISE", NULL, HL_API}, {"ROT", NULL, HL_API},
        {"on_enemy_detected", "void on_enemy_detected(int x, int y) {\n    $\n}", HL_API},
        {"on_resource_depleted", "void on_resource_depleted(int x, int y) {\n    $\n}", HL_API},
        {"on_unit_damaged", "void on_unit_damaged(int amount) {\n    $\n}", HL_API},
        {"on_route_blocked", "void on_route_blocked(int dir) {\n    $\n}", HL_API},
        {"on_inventory_full", "void on_inventory_full(void) {\n    $\n}", HL_API},
        {"on_turn_started", "void on_turn_started(void) {\n    $\n}", HL_API},
        {"on_turn_ended", "void on_turn_ended(void) {\n    $\n}", HL_API},
        {"on_colony_turn", "void on_colony_turn(void) {\n    $\n}", HL_API},
        {"on_round_started", "void on_round_started(int event) {\n    $\n}", HL_API},
        {"on_craft", "void on_craft(int *piece, int n) {\n    $\n}", HL_API},
        {"on_task", "void on_task(void) {\n    $\n}", HL_API},
        {"on_rat_lost", "void on_rat_lost(int x, int y) {\n    $\n}", HL_API},
        {"on_work_lost", "void on_work_lost(int kind, int x, int y) {\n    $\n}", HL_API},
        {"on_nest_hit", "void on_nest_hit(int left) {\n    $\n}", HL_API},
        {"on_hungry", "void on_hungry(int missing) {\n    $\n}", HL_API},
        {"on_enemy_spell", "void on_enemy_spell(int spell) {\n    $\n}", HL_API},
        {"on_item", "int on_item(int item, int grade) {\n    $return 0;\n}", HL_API},
        {"on_item_found", "void on_item_found(int x, int y, int item) {\n    $\n}", HL_API},
        {"on_trap_found", "void on_trap_found(int x, int y, int trap) {\n    $\n}", HL_API},
        {"on_species", "void on_species(int x, int y, int species) {\n    $\n}", HL_API},
        {"on_component", "void on_component(int species, int total) {\n    $\n}", HL_API},
        {"on_spells", "void on_spells(void) {\n    $\n}", HL_API},
        {"on_monument", "void on_monument(void) {\n    $\n}", HL_API},
        {"on_walls", "void on_walls(void) {\n    $\n}", HL_API},
        {"on_barracks", "void on_barracks(void) {\n    $\n}", HL_API},
        {"on_workshop", "void on_workshop(void) {\n    $\n}", HL_API},
        {"on_inns", "void on_inns(void) {\n    $\n}", HL_API},
        {"on_library", "void on_library(void) {\n    $\n}", HL_API},
        {"on_school", "void on_school(void) {\n    $\n}", HL_API},
        {"on_tunnels", "void on_tunnels(void) {\n    $\n}", HL_API},
        {"on_atlas", "void on_atlas(void) {\n    $\n}", HL_API},
    };
    *count = (int)(sizeof words / sizeof words[0]);
    return words;
}

/* True if the list above names everything the game offers, in order. */
bool bot_words_complete(void)
{
    int count;
    const KnownWord *w = bot_words(&count);
    if (count != API_COUNT + CONST_COUNT + CB_COUNT) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        const char *name = i < API_COUNT               ? api[i].name
                         : i < API_COUNT + CONST_COUNT ? consts[i - API_COUNT].name
                                                       : bot_callback_name((Callback)(i - API_COUNT - CONST_COUNT));
        if (i < API_COUNT) {
            const char *sig = w[i].usage;
            size_t len = strlen(name);
            if (!sig || strncmp(sig, name, len) || sig[len] != '(') return false;
            const char *arg = sig + len + 1;
            int argc = *arg == ')' ? 0 : 1;
            while (*arg && *arg != ')') {
                if (*arg++ == ',') argc++;
            }
            if (*arg != ')' || argc != api[i].argc) return false;
        }
        if (strcmp(w[i].name, name) != 0) {
            return false;
        }
    }
    return true;
}

BotCtx bot_current;
_Static_assert(API_COUNT <= BOT_HOST_CAPACITY && CONST_COUNT <= BOT_HOST_CAPACITY, "Raise test host capacity");
const VmHost bot_host = {api, API_COUNT, consts, CONST_COUNT, &bot_current, API_COUNT - API_LATER};

/* --- what a run keeps locked --------------------------------------------------------- */

/* Without the words of those modules. Words of modules give way to the
 * program's own, locked or not: who wrote a route() before the Atlas came
 * keeps it. */
const VmHost *bot_host_without(unsigned locked)
{
    static VmHostFunc funcs[API_COUNT];
    static VmConst names[CONST_COUNT];
    static VmHost host;
    if (locked == 0) {
        return &bot_host;
    }
    host = (VmHost){funcs, 0, names, 0, &bot_current, 0};
    for (int later = 0; later < 2; later++) {
        for (int i = 0; i < API_COUNT; i++) {
            const Module of = module_of_word(api[i].name);
            const bool gives_way = i >= API_COUNT - API_LATER || of != MOD_NONE;
            if (gives_way == (later == 1) && (locked & MODULE_BIT(of)) == 0) {
                funcs[host.func_count++] = api[i];
            }
        }
        host.firm = later == 0 ? host.func_count : host.firm;
    }
    for (int i = 0; i < CONST_COUNT; i++) {
        if ((locked & MODULE_BIT(module_of_word(consts[i].name))) == 0) {
            names[host.const_count++] = consts[i];
        }
    }
    return &host;
}

static bool word_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

/* The first word of a line that waits for a module. */
Module bot_locked_word(const char *line, unsigned locked, char *word, size_t size)
{
    for (size_t i = 0; line[i] != 0 && line[i] != '\n';) {
        size_t n = 0;
        while (word_char(line[i + n])) {
            n++;
        }
        if (n > 0 && n < size) {
            memcpy(word, line + i, n);
            word[n] = 0;
            const Module m = module_of_word(word);
            if (m != MOD_NONE && (locked & MODULE_BIT(m)) != 0) {
                return m;
            }
        }
        i += n > 0 ? n : 1;
    }
    return MOD_NONE;
}
