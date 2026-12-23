/* What buildings do each turn: strike, produce, charge and rest. */
#include <stdlib.h>

#include "arena/colony_parts.h"
#include "arena/rules.h"

/* --- fighting -------------------------------------------------------------------- */

static void ruin(Arena *a, Building *b, Side by, ArenaLog *log)
{
    arena_emit(log, (ArenaEvent){.kind = EV_RUINED, .unit = -1, .other = (int)b->kind, .x = b->x, .y = b->y, .side = b->side});
    if (side_is_colony(by)) {
        material_loot(a, by, 1 + colony_kinds[b->kind].cost / RUBBLE, b->x, b->y, log);
    }
    colony_clear_building(a, b);
}

void works_strike(Arena *a, const Unit *u, int x, int y, int line, ArenaLog *log)
{
    int nest = arena_nest_at(a, x, y);
    int b = arena_building_at(a, x, y);
    if (nest == COLONIES && b < 0) {
        return;
    }
    /* a run is five rounds long: its nests do not fall in a few turns */
    int hit = a->run && b < 0 ? 1 : spell_damage(a, b >= 0 ? a->buildings[b].side : (Side)nest, spell_attack(a, u));
    if (a->field.enabled && hit > 0 && u->kind == UNIT_SOLDIER) hit += b < 0 ? 2 : 1;
    if (a->field.enabled && b >= 0 && u->side == SIDE_BUGS && a->field.bug[u - a->units].species == BUG_TERMITE) hit += 2;
    arena_emit(log, (ArenaEvent){.kind = EV_STRUCK, .unit = u->id, .other = -1, .x = x, .y = y,
                                 .value = hit, .line = line, .side = u->side});
    if (b >= 0) {
        a->buildings[b].hp -= hit;
        if (a->buildings[b].hp <= 0) {
            ruin(a, &a->buildings[b], u->side, log);
        }
        return;
    }
    Colony *c = &a->colony[nest];
    c->nest_hp -= hit;
    if (c->nest_hp <= 0 && c->nest_hp + hit > 0) {
        arena_emit(log, (ArenaEvent){.kind = EV_RUINED, .unit = -1, .other = KIND_NONE, .x = x, .y = y, .side = (Side)nest});
    }
}

/* Each finished tower hits the nearest enemy in range. */
void works_shoot(Arena *a, Hit hits[ARENA_MAX_UNITS], ArenaLog *log)
{
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind != BUILD_TOWER || b->work > 0) {
            continue;
        }
        int best = -1;
        int near = TOWER_RANGE + b->level; /* one more than its reach */
        for (int k = 0; k < a->unit_count; k++) {
            const Unit *u = &a->units[k];
            int dist = abs(u->x - b->x) + abs(u->y - b->y);
            if (u->alive && u->side != b->side && dist < near && class_noticed(u, dist)) {
                near = dist;
                best = k;
            }
        }
        if (best >= 0) {
            int hit = class_shelter(a, best, spell_damage(a, a->units[best].side, colony_capacity(a, b, colony_kinds[BUILD_TOWER].attack + (b->level == BUILD_LEVELS))));
            hits[best] = (Hit){hits[best].damage + hit, (int)b->side + 1};
            arena_emit(log, (ArenaEvent){.kind = EV_SHOT, .unit = -1, .other = a->units[best].id, .x = a->units[best].x,
                                         .y = a->units[best].y, .value = hit, .side = b->side});
        }
    }
}

/* --- economy ----------------------------------------------------------------------- */

static void produce(Arena *a)
{
    static const int every[BUILD_LEVELS + 1] = {1, 6, 4, 3};
    if (a->now == ROUND_DROUGHT) {
        return;
    }
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        const int period = every[b->level] + follows(a, b->side, VOCATION_TINKERS);
        if (b->kind == BUILD_FARM && b->work == 0 && a->turn % period == 0) {
            if (a->field.enabled >= 3) {
                int full = works_full_hp(a, b);
                int cycle = a->turn / period;
                /* Fractional harvests without a new counter in saved games. */
                if (b->hp < full && cycle * b->hp / full == (cycle - 1) * b->hp / full) continue;
            }
            a->colony[b->side].stored++;
            a->colony[b->side].stats.produced++;
        }
    }
}

/* A colony that cannot pay loses health, never its last point. */
static void charge_upkeep(Arena *a, Side side, ArenaLog *log)
{
    Colony *c = &a->colony[side];
    int due = arena_upkeep(a, side);
    int paid = due < c->stored ? due : c->stored;
    colony_spend(c, paid);
    if (paid == due) {
        return;
    }
    arena_emit(log, (ArenaEvent){.kind = EV_HUNGRY, .unit = -1, .other = -1, .x = c->nest_x, .y = c->nest_y,
                                 .value = due - paid, .side = side});
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        u->hp -= u->alive && u->side == side && u->hp > 1;
    }
}

/* Three houses, three uses: an inn mends slowly (and shelters, see
 * arena_population_max and effort.c), a clinic mends and cools at once,
 * a kitchen turns bytes into breath. */
static void look_after(Arena *a, const Building *b, Unit *u, ArenaLog *log)
{
    int done = 0;
    if (b->kind == BUILD_CLINIC || (b->kind == BUILD_INN && a->turn % INN_HEALS_EVERY == 0)) {
        done = colony_mended(&u->hp, u->max_hp, b->level);
    }
    if (b->kind == BUILD_CLINIC) {
        u->heat = u->heat > CLINIC_COOLS * b->level ? u->heat - CLINIC_COOLS * b->level : 0;
    }
    if (done > 0) {
        arena_emit(log, unit_event(u, EV_HEALED, done, 0));
    }
    Colony *c = &a->colony[b->side];
    if (b->kind == BUILD_KITCHEN && c->stored > 0 && u->breath <= arena_breath_max(u) - KITCHEN_GIVES) {
        colony_spend(c, 1);
        effort_give(u, KITCHEN_GIVES + 10 * (b->level - 1));
        arena_emit(log, unit_event(u, EV_FED, KITCHEN_GIVES, 0));
    }
}

static void rest(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        bool house = b->kind == BUILD_INN || b->kind == BUILD_CLINIC || b->kind == BUILD_KITCHEN;
        for (int d = 0; house && b->work == 0 && d < DIR_COUNT; d++) {
            int o = arena_unit_at(a, b->x + dir_dx(d), b->y + dir_dy(d));
            if (o >= 0 && a->units[o].side == b->side) {
                look_after(a, b, &a->units[o], log);
            }
        }
    }
}

void works_economy(Arena *a, ArenaLog *log)
{
    produce(a);
    groves_grow(a);
    rest(a, log);
    for (int c = 0; c < COLONIES && a->turn % UPKEEP_EVERY == 0; c++) {
        charge_upkeep(a, (Side)c, log);
    }
}
