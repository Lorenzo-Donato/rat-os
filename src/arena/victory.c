#include "arena/rules.h"

#include "core/i18n.h"

/* Four ways to win a battle, so that four very different colonies can:
 *   force       the rival nest falls, or its last rat does;
 *   monument    one is raised and stands for MONUMENT_HOLDS turns;
 *   knowledge   everything researched and MASTERY_FINE sorts of fine item
 *               made;
 *   worth       nobody did any of those: at the last turn, who is worth
 *               more.
 * A finished monument is seen by both sides. A run plays all its rounds:
 * there, only force ends it sooner, and the rest is worth points. */

const char *way_name(Way w)
{
    static const StrId names[WAY_COUNT] = {S_WAY_WORTH, S_WAY_FORCE, S_WAY_MONUMENT, S_WAY_KNOWLEDGE};
    return w >= WAY_WORTH && w < WAY_COUNT ? tr(names[w]) : "?";
}

int arena_monument_left(const Arena *a, Side side)
{
    const int since = a->colony[side].monument;
    const int left = since + MONUMENT_HOLDS - a->turn;
    return since == 0 ? -1 : left > 0 ? left : 0;
}

/* Starts the count when it is finished, and forgets it when it falls. */
static void watch_monument(Arena *a, Side side, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind == BUILD_MONUMENT && b->side == side && b->work == 0) {
            if (c->monument == 0) {
                c->monument = a->turn;
                arena_emit(log, (ArenaEvent){.kind = EV_MONUMENT, .unit = -1, .other = -1, .x = b->x, .y = b->y, .value = MONUMENT_HOLDS, .side = side});
            }
            return;
        }
    }
    c->monument = 0;
}

static bool knows_all(const Arena *a, Side side)
{
    int known = 0;
    for (int t = 0; t < TECH_COUNT; t++) {
        known += a->colony[side].tech[t];
    }
    return known == TECH_COUNT && arena_mastered(a, side) >= MASTERY_FINE;
}

static bool standing(const Arena *a, Side side)
{
    return a->colony[side].nest_hp > 0 && arena_population(a, side) > 0;
}

static Outcome by_worth(const Arena *a)
{
    int lead = arena_score(a, SIDE_COLONY) - arena_score(a, SIDE_RIVAL);
    return lead > 0 ? OUTCOME_WON : lead < 0 ? OUTCOME_LOST_RIVAL : OUTCOME_DRAW;
}

/* done: what each side achieved. Both on the same turn: the worthier. */
static Outcome between(const Arena *a, bool home, bool rival)
{
    return home == rival ? by_worth(a) : home ? OUTCOME_WON : OUTCOME_LOST_RIVAL;
}

Outcome victory_judge(Arena *a, ArenaLog *log)
{
    bool up[COLONIES];
    bool built[COLONIES];
    bool wise[COLONIES];
    for (int c = 0; c < COLONIES; c++) {
        watch_monument(a, (Side)c, log);
        up[c] = standing(a, (Side)c);
        built[c] = arena_monument_left(a, (Side)c) == 0;
        wise[c] = knows_all(a, (Side)c);
    }
    if (!up[0] || !up[1]) {
        a->way = WAY_FORCE;
        return between(a, up[0], up[1]);
    }
    if (!a->run && (built[0] || built[1])) {
        a->way = WAY_MONUMENT;
        return between(a, built[0], built[1]);
    }
    if (!a->run && (wise[0] || wise[1])) {
        a->way = WAY_KNOWLEDGE;
        return between(a, wise[0], wise[1]);
    }
    a->way = WAY_WORTH;
    return a->turn < a->max_turns ? OUTCOME_RUNNING : by_worth(a);
}
