#include "arena/rules.h"

#include "core/i18n.h"

/* Six ways to win a battle, so that four very different colonies can:
 *   force       the rival nest falls, or its last rat does;
 *   monument    one is raised and stands for MONUMENT_HOLDS turns;
 *   knowledge   everything researched and MASTERY_FINE sorts of fine item
 *               made;
 *   economy     sustained production with liquid reserves;
 *   territory   a majority of the nine sectors held over time; in the last
 *               turns of a 12 x 12, four and more than the rival will do;
 *   worth       nobody did any of those: at the last turn, who is worth
 *               more.
 * A finished monument is seen by both sides. A run plays all its rounds:
 * there, only force ends it sooner, and the rest is worth points. */

const char *way_name(Way w)
{
    static const StrId names[WAY_COUNT] = {S_WAY_WORTH, S_WAY_FORCE, S_WAY_MONUMENT, S_WAY_KNOWLEDGE, S_WAY_ECONOMY, S_WAY_TERRITORY};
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

static int third(int coordinate, int extent)
{
    return coordinate < extent / 3 ? 0 : coordinate >= extent - extent / 3 ? 2 : 1;
}

/* Occupation is checked by the referee. Bots see only their own public streak.
 * A contested sector has no owner, however many rats pile into it. */
static void control(Arena *a, ArenaLog *log)
{
    unsigned mask[COLONIES] = {0};
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && side_is_colony(u->side)) {
            mask[u->side] |= 1u << (3 * third(u->y, a->h) + third(u->x, a->w));
        }
    }
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind != KIND_NONE && b->work == 0 && b->kind != BUILD_FENCE && b->kind != BUILD_PIPE) {
            mask[b->side] |= 1u << (3 * third(b->y, a->h) + third(b->x, a->w));
        }
    }
    for (int c = 0; c < COLONIES; c++) {
        FieldStats *f = &a->field.side[c];
        const Colony *home = &a->colony[c];
        f->sectors = 0;
        for (unsigned bits = mask[c] & ~mask[1-c]; bits; bits >>= 1) f->sectors += (int)(bits & 1u);
        int theirs = 0;
        for (unsigned bits = mask[1-c] & ~mask[c]; bits; bits >>= 1) theirs += (int)(bits & 1u);
        bool held = f->sectors >= 5 || (arena_closing(a) && f->sectors == 4 && theirs < 4);
        f->holding = held ? f->holding + 1 : 0;
        bool small = a->field.enabled >= 4 && a->w == 12;
        int target = a->max_turns / (small ? 4 : 3);
        bool rich = home->stored >= (small ? 18 : 24) && home->stats.produced + home->stats.hauled[MAT_BYTES] >= target
                    && arena_count(a, (Side)c, BUILD_FARM) >= 2;
        f->prosperous = rich ? f->prosperous + 1 : 0;
        if (f->holding == 1 || f->prosperous == 1) {
            arena_emit(log, (ArenaEvent){.kind = EV_CONTROL, .unit = -1, .other = -1, .side = (Side)c,
                       .x = home->nest_x, .y = home->nest_y, .value = f->holding == 1 ? WAY_TERRITORY : WAY_ECONOMY});
        }
    }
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
    if (a->field.enabled) {
        control(a, log);
        const FieldStats *f = a->field.side;
        int hold = arena_control_turns(a);
        if (f[0].holding >= hold || f[1].holding >= hold) {
            a->way = WAY_TERRITORY;
            return between(a, f[0].holding >= hold, f[1].holding >= hold);
        }
        if (f[0].prosperous >= 10 || f[1].prosperous >= 10) {
            a->way = WAY_ECONOMY;
            return between(a, f[0].prosperous >= 10, f[1].prosperous >= 10);
        }
    }
    a->way = WAY_WORTH;
    return a->turn < a->max_turns ? OUTCOME_RUNNING : by_worth(a);
}
