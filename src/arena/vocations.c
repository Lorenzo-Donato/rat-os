#include "arena/rules.h"

#include "core/i18n.h"

/* What a colony decides to be good at, once, in its first turns. Each
 * gives with one hand and takes with the other:
 *   foresters  two pieces of wood at a time; walls give less stone
 *   masons     works ask for less stone and stand longer; rats cost more
 *   tinkers    crafts in half the time, more scrap; farms are slower
 *   scholars   cheaper research, more steps; soldiers bite less
 *   raiders    cheaper fighters, bytes for each kill; more upkeep
 * The effects are where the thing they change is. */

const char *vocation_name(Vocation v)
{
    static const StrId names[VOCATION_COUNT] = {S_VO_NONE, S_VO_FORESTERS, S_VO_MASONS, S_VO_TINKERS, S_VO_SCHOLARS, S_VO_RAIDERS};
    return v >= VOCATION_NONE && v < VOCATION_COUNT ? tr(names[v]) : "?";
}

const char *vocation_trait(Vocation v)
{
    static const StrId traits[VOCATION_COUNT] = {S_VT_NONE, S_VT_FORESTERS, S_VT_MASONS, S_VT_TINKERS, S_VT_SCHOLARS, S_VT_RAIDERS};
    return v >= VOCATION_NONE && v < VOCATION_COUNT ? tr(traits[v]) : "";
}

Price vocation_price(const Arena *a, Side side, Kind kind, Price p)
{
    const bool fighter = kind == UNIT_SOLDIER || kind == UNIT_SLINGER;
    if (follows(a, side, VOCATION_MASONS)) {
        p.of[MAT_STONE] = p.of[MAT_STONE] * 2 / 3;
        p.of[MAT_BYTES] += kind_is_unit(kind) ? 1 : 0;
    }
    if (follows(a, side, VOCATION_RAIDERS) && fighter) {
        p.of[MAT_BYTES] -= 2;
    }
    return p;
}

void vocations_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log)
{
    for (int i = 0; i < COLONIES; i++) {
        Colony *c = &a->colony[i];
        const int v = orders[i].adopt;
        if (v == 0 || v == (int)c->vocation) { /* asked for again every turn: fine */
            continue;
        }
        ArenaRefusal why = v < 0 || v >= VOCATION_COUNT ? REFUSE_BAD_KIND
                           : c->vocation != VOCATION_NONE || a->turn > VOCATION_UNTIL ? REFUSE_LATE
                                                                                      : REFUSE_NONE;
        works_refusal(a, (Side)i, ORDER_VOCATION + v, why, orders[i].line, log);
        if (why == REFUSE_NONE) {
            c->vocation = (Vocation)v;
            arena_emit(log, (ArenaEvent){.kind = EV_ADOPTED, .unit = -1, .other = -1, .x = c->nest_x, .y = c->nest_y, .value = v, .side = (Side)i});
        }
    }
}
