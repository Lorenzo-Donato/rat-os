/* What a colony orders: recruits and research. */
#include "arena/colony_parts.h"
#include "arena/rules.h"

/* --- orders ------------------------------------------------------------------------- */

bool works_free_beside(const Arena *a, int x, int y, int *fx, int *fy)
{
    for (int d = 0; d < DIR_COUNT; d++) {
        int cx = x + dir_dx(d);
        int cy = y + dir_dy(d);
        if (arena_in_bounds(a, cx, cy) && a->tile[cy][cx] == TILE_FLOOR && arena_unit_at(a, cx, cy) < 0) {
            *fx = cx;
            *fy = cy;
            return true;
        }
    }
    return false;
}

/* Fighters leave from the barracks, everyone else from the nest. */
static bool birthplace(const Arena *a, Side side, Kind kind, int *x, int *y)
{
    const bool fighter = class_fights(kind);
    for (int i = 0; i < a->building_count && fighter; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind == BUILD_BARRACKS && b->side == side && b->work == 0 && works_free_beside(a, b->x, b->y, x, y)) {
            return true;
        }
    }
    return !fighter && works_free_beside(a, a->colony[side].nest_x, a->colony[side].nest_y, x, y);
}

static ArenaRefusal recruit(Arena *a, Side side, Kind kind, ArenaLog *log)
{
    int x;
    int y;
    if (!kind_is_unit(kind)) {
        return REFUSE_BAD_KIND;
    }
    if (class_fights(kind) && arena_count(a, side, BUILD_BARRACKS) == 0) {
        return REFUSE_NEEDS_BARRACKS;
    }
    if (arena_population(a, side) >= arena_population_max(a, side)) {
        return REFUSE_CROWDED;
    }
    const Price colony_price = arena_cost(a, side, kind);
    if (!arena_affords(a, side, &colony_price)) {
        return REFUSE_POOR;
    }
    int slot = birthplace(a, side, kind, &x, &y) ? arena_add_unit(a, side, kind, x, y) : -1;
    if (slot < 0) {
        return REFUSE_NO_ROOM;
    }
    material_spend(&a->colony[side], &colony_price);
    ArenaEvent ev = unit_event(&a->units[slot], EV_RECRUITED, 0, 0);
    ev.other = (int)kind;
    arena_emit(log, ev);
    return REFUSE_NONE;
}

int arena_research_cost(const Arena *a, Side side, Tech t)
{
    int cost = tech_cost(t);
    if (a->field.enabled >= 2) cost = (cost + 1) / 2;
    else if (a->field.enabled) cost = (cost * 2 + 2) / 3;
    return cost * (follows(a, side, VOCATION_SCHOLARS) ? 3 : 4) / 4;
}

static ArenaRefusal research(Arena *a, Side side, int tech, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    if (tech < 0 || tech >= TECH_COUNT) {
        return REFUSE_BAD_KIND;
    }
    if (c->tech[tech]) {
        return REFUSE_KNOWN;
    }
    if (arena_count(a, side, BUILD_LAB) == 0) {
        return REFUSE_NEEDS_LAB;
    }
    const int cost = arena_research_cost(a, side, (Tech)tech);
    if (c->stored < cost) {
        return REFUSE_POOR;
    }
    colony_spend(c, cost);
    c->tech[tech] = true;
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->side == side) {
            u->cargo_max += tech == TECH_CHEEKS && u->cargo_max > 0 ? 2 : 0;
            u->attack += tech == TECH_TEETH && class_fights(u->kind) ? 1 : 0;
        }
    }
    arena_emit(log, (ArenaEvent){.kind = EV_RESEARCHED, .unit = -1, .other = tech, .x = c->nest_x, .y = c->nest_y, .side = side});
    return REFUSE_NONE;
}

void works_refusal(Arena *a, Side side, int what, ArenaRefusal why, int line, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    if (why != REFUSE_NONE) {
        c->stats.refused++;
        arena_emit(log, (ArenaEvent){.kind = EV_ORDER_REFUSED, .unit = -1, .other = what, .x = c->nest_x, .y = c->nest_y,
                                     .value = (int)why, .line = line, .side = side});
    }
}

void works_orders(Arena *a, const ColonyOrder orders[COLONIES], ArenaLog *log)
{
    for (int c = 0; c < COLONIES; c++) {
        Side side = (Side)c;
        const ColonyOrder *o = &orders[c];
        if (o->recruit != 0) {
            works_refusal(a, side, o->recruit, recruit(a, side, (Kind)o->recruit, log), o->line, log);
        }
        if (o->research != 0) {
            works_refusal(a, side, ORDER_TECH + o->research - 1, research(a, side, o->research - 1, log), o->line, log);
        }
    }
}
