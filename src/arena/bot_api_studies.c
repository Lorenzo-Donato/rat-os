/* What a program asks about species, research, the ally and the ways to win. */
#include "arena/bot_api.h"
#include "arena/bot_api_parts.h"

static bool in_sight(const BotCtx *c, const int32_t *args)
{
    return arena_in_bounds(c->arena, args[0], args[1]) && our_colony(c)->visible[args[1]][args[0]];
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

int32_t api_species_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    const Unit *u = observed(c, args);
    if (!in_sight(c, args)) return -1;
    return u && u->side == SIDE_BUGS ? a->field.bug[u - a->units].species : 0;
}

int32_t api_opening(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return c->side == SIDE_RIVAL ? c->arena->evolution.lesson % 4 : 0;
}

int32_t api_genes_at(void *ctx, const int32_t *args, int argc)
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

int32_t api_hive_at(void *ctx, const int32_t *args, int argc)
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

int32_t api_ally_kind(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Unit *u = observed(c, args);
    return u && u->side == c->side ? (int)u->kind : 0;
}

int32_t api_ally_item(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Unit *u = observed(c, args);
    return u && u->side == c->side ? (int)u->item : 0;
}

int32_t api_components(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return args[0] > 0 && args[0] < BUG_COUNT ? a->field.side[c->side].components[args[0]] : 0;
}

int32_t api_hybrid(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    return workshop_order(c, args[0], HYBRID_ORDER, BUG_COUNT);
}

int32_t api_recycle(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    return workshop_order(c, args[0], RECYCLE_ORDER, ITEM_COUNT);
}

int32_t api_studied(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return args[0] > 0 && args[0] < ITEM_COUNT && (a->field.side[c->side].studied & (1 << args[0])) != 0;
}

int32_t api_research_price(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return arena_research_cost(a, c->side, (Tech)args[0]);
}

int32_t api_trap_wait(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    int last = a->field.side[c->side].last_trap;
    return a->field.enabled && last && last + 3 > a->turn ? last + 3 - a->turn : 0;
}

int32_t api_controlled(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return a->field.side[c->side].sectors;
}

int32_t api_prosperity(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return a->field.side[c->side].prosperous;
}

int32_t api_occupation(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    (void)args;
    BotCtx *c = ctx;
    const Arena *a = c->arena;
    return a->field.side[c->side].holding;
}
