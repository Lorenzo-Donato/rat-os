/* What a program asks and orders as a colony: population, research, rounds
 * and spells. */
#include "arena/bot_api.h"
#include "arena/bot_api_parts.h"

static Side foe_colony(const BotCtx *c)
{
    return c->side == SIDE_COLONY ? SIDE_RIVAL : SIDE_COLONY;
}

int32_t api_monument_left(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_monument_left(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side);
}

int32_t api_rival_monument(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_monument_left(((BotCtx *)ctx)->arena, foe_colony(ctx));
}

/* Where the rival's stands: everyone sees it. */
static const Building *their_monument(const BotCtx *c)
{
    for (int i = 0; i < c->arena->building_count; i++) {
        const Building *b = &c->arena->buildings[i];
        if (b->kind == BUILD_MONUMENT && b->side == foe_colony(c) && b->work == 0) {
            return b;
        }
    }
    return NULL;
}

int32_t api_monument_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Building *b = their_monument(ctx);
    return b != NULL ? b->x : -1;
}

int32_t api_monument_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Building *b = their_monument(ctx);
    return b != NULL ? b->y : -1;
}

int32_t api_population(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return arena_population(c->arena, c->side);
}

int32_t api_population_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return arena_population_max(c->arena, c->side);
}

int32_t api_nest_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return our_colony(ctx)->nest_hp;
}

int32_t api_debt(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return our_colony(ctx)->debt;
}

int32_t api_knows(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return args[0] >= 0 && args[0] < TECH_COUNT && our_colony(ctx)->tech[args[0]];
}

/* Only with cartography researched. */
int32_t api_route(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Unit *u = caller(c);
    return our_colony(c)->tech[TECH_MAP] && !deaf(c) ? arena_route(c->arena, c->side, u->x, u->y, args[0], args[1]) : -1;
}

/* The first order of each sort in a turn is the one that counts. */
int32_t api_recruit(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->recruit == 0) {
        o->recruit = args[0];
        note_order(ctx);
    }
    return 0;
}

int32_t api_research(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->research == 0) {
        o->research = args[0] >= INT32_MAX - ORDER_TECH ? TECH_COUNT + 1 : args[0] + 1;
        note_order(ctx);
    }
    return 0;
}

/* --- rounds and spells ------------------------------------------------- */

int32_t api_event(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)arena_told(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side);
}

int32_t api_next_event(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_forecast(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side);
}

int32_t api_round_left(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_round_left(((BotCtx *)ctx)->arena);
}

int32_t api_charge(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return our_colony(ctx)->charge;
}

int32_t api_spell(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)our_colony(ctx)->spell;
}

int32_t api_rival_spell(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return (int32_t)c->arena->colony[c->side == SIDE_COLONY ? SIDE_RIVAL : SIDE_COLONY].spell;
}

int32_t api_spell_price(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return spell_price(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, (Spell)args[0]);
}

int32_t api_formed(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return arena_formed(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, (Spell)args[0]);
}

int32_t api_cast(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->cast == 0) {
        o->cast = args[0] > INT32_MAX - ORDER_SPELL ? SPELL_COUNT : args[0];
        note_order(ctx);
    }
    return 0;
}

int32_t api_piped(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return arena_piped(((BotCtx *)ctx)->arena, ((BotCtx *)ctx)->side, args[0], args[1]);
}
