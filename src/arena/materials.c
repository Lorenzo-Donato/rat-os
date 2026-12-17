#include "arena/rules.h"

#include "core/i18n.h"

/* Four things to gather, each in its own way:
 *   bytes   from crumbs and farms; they pay for rats, upkeep and thinking;
 *   wood    from groves, which grow back unless the last piece is taken;
 *   stone   out of walls: every wall dug is also a way in for the rival;
 *   scrap   from heaps, from whoever falls in a fight, from one's own
 *           works taken apart.
 * A rat carries one sort at a time, and stone weighs double. */

enum {
    GROWS_EVERY = 12,       /* turns, for one more piece of wood */
    GROVE_FULL = 8,
};

const char *material_name(Matter m)
{
    static const StrId names[MAT_COUNT] = {S_MAT_BYTES, S_MAT_WOOD, S_MAT_STONE, S_MAT_SCRAP};
    return m >= MAT_BYTES && m < MAT_COUNT ? tr(names[m]) : "?";
}

int *material_pile(Colony *c, Matter m)
{
    return m == MAT_BYTES ? &c->stored : &c->goods[m - 1];
}

int arena_stock(const Arena *a, Side side, Matter m)
{
    const Colony *c = &a->colony[side];
    return m == MAT_BYTES ? c->stored : m > MAT_BYTES && m < MAT_COUNT ? c->goods[m - 1] : 0;
}

bool arena_affords(const Arena *a, Side side, const Price *p)
{
    for (int m = 0; m < MAT_COUNT; m++) {
        if (arena_stock(a, side, (Matter)m) < p->of[m]) {
            return false;
        }
    }
    return true;
}

void material_spend(Colony *c, const Price *p)
{
    for (int m = 0; m < MAT_COUNT; m++) {
        *material_pile(c, (Matter)m) -= p->of[m];
        c->stats.spent += p->of[m];
    }
}

Price price_times(Price p, int by, int over)
{
    for (int m = 0; m < MAT_COUNT; m++) {
        p.of[m] = (p.of[m] * by + over - 1) / over;
    }
    return p;
}

void material_loot(Arena *a, Side side, int scrap, int x, int y, ArenaLog *log)
{
    if (side >= COLONIES) {
        return;
    }
    Colony *c = &a->colony[side];
    scrap += follows(a, side, VOCATION_TINKERS) ? 1 : 0;
    c->goods[MAT_SCRAP - 1] += scrap;
    c->stored += follows(a, side, VOCATION_RAIDERS) ? 3 : 0;
    arena_emit(log, (ArenaEvent){.kind = EV_LOOT, .unit = -1, .other = -1, .x = x, .y = y, .value = scrap, .side = side});
}

/* A grove with something left grows; an empty one is floor already. */
void groves_grow(Arena *a)
{
    if (a->turn % GROWS_EVERY != 0 || a->now == ROUND_DROUGHT) {
        return;
    }
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            a->amount[y][x] = (uint8_t)(a->amount[y][x] + (a->tile[y][x] == TILE_GROVE && a->amount[y][x] < GROVE_FULL));
        }
    }
}
