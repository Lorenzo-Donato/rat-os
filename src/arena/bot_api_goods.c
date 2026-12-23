/* What a program asks about materials, items, traps and crafts. */
#include "arena/bot_api.h"
#include "arena/bot_api_parts.h"

/* --- materials and crafts ----------------------------------------------------- */

int32_t api_stock(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_stock(c->arena, c->side, (Matter)args[0]);
}

/* price() tells the bytes; this, any material. */
int32_t api_cost(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Price cost = arena_cost(c->arena, c->side, (Kind)args[0]);
    return args[1] >= 0 && args[1] < MAT_COUNT ? cost.of[args[1]] : 0;
}

int32_t api_affordable(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Price p = arena_cost(c->arena, c->side, (Kind)args[0]);
    return arena_affords(c->arena, c->side, &p);
}

/* What is left to gather at a cell in sight; -1 out of sight. */
int32_t api_left_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !our_colony(ctx)->visible[args[1]][args[0]]) {
        return -1;
    }
    int t = a->tile[args[1]][args[0]];
    return t == TILE_CRUMBS || t == TILE_GROVE || t == TILE_HEAP ? a->amount[args[1]][args[0]] : 0;
}

int32_t api_my_load(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)caller(ctx)->load;
}

int32_t api_breath(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->breath;
}

int32_t api_breath_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return arena_breath_max(caller(ctx));
}

int32_t api_my_item(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)caller(ctx)->item;
}

int32_t api_my_grade(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->quality;
}

int32_t api_grade(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_best_item(c->arena, c->side, (Item)args[0]);
}

int32_t api_gives(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return item_effect((Item)args[0], args[1]);
}

/* --- what lies on the ground --- */

int32_t api_finds(void *ctx, const int32_t *args, int argc)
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

int32_t api_find_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return find_of(ctx, args[0], "find_x")->x;
}

int32_t api_find_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return find_of(ctx, args[0], "find_y")->y;
}

int32_t api_find_item(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return (int32_t)find_of(ctx, args[0], "find_item")->item;
}

int32_t api_find_grade(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return find_of(ctx, args[0], "find_grade")->quality;
}

/* --- what lies hidden --- */

int32_t api_traps(void *ctx, const int32_t *args, int argc)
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

int32_t api_trap_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return trap_of(ctx, args[0], "trap_x")->x;
}

int32_t api_trap_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return trap_of(ctx, args[0], "trap_y")->y;
}

/* Negative if it is the colony's own. */
int32_t api_trap_kind(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Trap *t = trap_of(c, args[0], "trap_kind");
    return arena_trap_seen(c->arena, c->side, t->x, t->y);
}

int32_t api_trap_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_trap_seen(c->arena, c->side, args[0], args[1]);
}

int32_t api_trap_cost(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return trap_cost((TrapKind)args[0]);
}

int32_t api_jammed(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return caller(ctx)->jammed;
}

/* The direction in which an attack would land now, or -1. */
int32_t api_aim(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    int x;
    int y;
    for (int d = 0; c->index >= 0 && d < DIR_COUNT; d++) {
        if (arena_aim(c->arena, caller(c), d, &x, &y) && our_colony(c)->visible[y][x]) {
            return d;
        }
    }
    return -1;
}

/* Where the program asked the colony for something. */
void note_order(const BotCtx *c)
{
    c->order->line = vm_host_line();
    *c->ordered_in = vm_host_file();
}

int32_t api_craft(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->craft == 0) {
        o->craft = args[0] > 0 && args[0] < ITEM_COUNT ? args[0] : ITEM_COUNT;
        note_order(ctx);
    }
    return 0;
}

int32_t api_crafting(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)our_colony(ctx)->job.item;
}

int32_t api_items(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    int n = 0;
    for (int q = 0; q < QUALITIES && args[0] > ITEM_NONE && args[0] < ITEM_COUNT; q++) {
        n += our_colony(ctx)->items[args[0]][q];
    }
    return n;
}

int32_t api_adopt(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->adopt == 0) {
        o->adopt = args[0] > INT32_MAX - ORDER_VOCATION ? VOCATION_COUNT : args[0];
        note_order(ctx);
    }
    return 0;
}

int32_t api_vocation(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)our_colony(ctx)->vocation;
}
