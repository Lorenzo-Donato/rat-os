/* The steps where the units gather, bite and unload. */
#include "arena/rules.h"
#include "arena/turn.h"

void turn_gathering(Arena *a, Intent *acts, ArenaLog *log)
{
    bool done[ARENA_MAX_UNITS] = {false};
    for (int i = 0; i < a->unit_count; i++) {
        if (done[i] || !a->units[i].alive || acts[i].kind != ACT_GATHER) {
            continue;
        }
        int x = a->units[i].x + dir_dx(acts[i].dir);
        int y = a->units[i].y + dir_dy(acts[i].dir);
        /* everyone gathering from this deposit, in index order */
        int who[ARENA_MAX_UNITS];
        int count = 0;
        for (int j = i; j < a->unit_count; j++) {
            if (!done[j] && a->units[j].alive && acts[j].kind == ACT_GATHER &&
                a->units[j].x + dir_dx(acts[j].dir) == x && a->units[j].y + dir_dy(acts[j].dir) == y) {
                who[count++] = j;
                done[j] = true;
            }
        }
        thinking_order(a, who, count);
        for (int k = 0; k < count; k++) {
            int j = who[k];
            Unit *u = &a->units[j];
            if (a->amount[y][x] == 0) {
                turn_emit(log, EV_CONTESTED, u, -1, x, y, 0, acts[j].line);
                continue;
            }
            const Matter what = material_in(a->tile[y][x]);
            bool quick = spell_on(a, u->side, SPELL_FLOW) || (what == MAT_WOOD && follows(a, u->side, VOCATION_FORESTERS));
            bool twice = quick && a->amount[y][x] > 1 && u->cargo + 1 < u->cargo_max;
            int taken = twice ? 2 : 1;
            a->amount[y][x] = (uint8_t)(a->amount[y][x] - taken);
            u->load = what;
            u->cargo += taken;
            u->gathered += taken;
            a->colony[u->side].stats.gathered += taken;
            turn_emit(log, EV_GATHERED, u, (int)what, x, y, u->cargo, acts[j].line);
            if (u->cargo == u->cargo_max) {
                turn_emit(log, EV_INVENTORY_FULL, u, -1, u->x, u->y, u->cargo, 0);
            }
        }
        if (a->amount[y][x] == 0) {
            a->tile[y][x] = TILE_FLOOR;
            turn_emit_world(log, EV_DEPLETED, -1, x, y, 0);
        }
    }
}

void arena_hurt_unit(Arena *a, int index, int damage, ArenaLog *log)
{
    Unit *u = &a->units[index];
    if (damage <= 0 || !u->alive) {
        return;
    }
    u->hp -= damage;
    u->damage_taken += damage;
    if (u->hp > 0) {
        return;
    }
    u->hp = 0;
    u->alive = false;
    u->cargo = 0;  /* what it carried is lost */
    gear_drop(a, u, log);
    a->defeated += u->side == SIDE_BUGS;
    if (side_is_colony(u->side)) {
        a->colony[u->side].stats.lost++;
        a->colony[side_other(u->side)].stats.beaten++;
    }
    turn_emit(log, EV_DIED, u, -1, u->x, u->y, 0, 0);
}

/* Bites land together, from where everyone stood. A bug's bite at a nest
 * eats from the stock: see resolve_nest. */
void turn_bites(Arena *a, Intent *acts, bool *gnaw, ArenaLog *log)
{
    Hit hits[ARENA_MAX_UNITS] = {{0, 0}};
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (acts[i].kind != ACT_ATTACK) {
            continue;
        }
        int x = u->x + dir_dx(acts[i].dir);
        int y = u->y + dir_dy(acts[i].dir);
        if (kind_facts(u->kind)->reach > 1 && side_is_colony(u->side)) {
            arena_aim(a, u, acts[i].dir, &x, &y);
        }
        int o = arena_unit_at(a, x, y);
        if (o >= 0) {
            int hit = class_shelter(a, o, spell_damage(a, a->units[o].side, spell_attack(a, u)));
            hits[o] = (Hit){hits[o].damage + hit, side_is_colony(u->side) ? (int)u->side + 1 : hits[o].by};
            turn_emit(log, EV_BITE, u, a->units[o].id, x, y, hit, acts[i].line);
        } else if (u->side == SIDE_BUGS && arena_nest_at(a, x, y) < COLONIES) {
            gnaw[i] = true;
        } else {
            works_strike(a, u, x, y, acts[i].line, log);
        }
    }
    works_shoot(a, hits, log);
    for (int i = 0; i < a->unit_count; i++) {
        bool stood = a->units[i].alive;
        arena_hurt_unit(a, i, hits[i].damage, log);
        if (stood && !a->units[i].alive && hits[i].by > 0 && arena_colony_rules(a)) {
            if (a->field.enabled && a->units[i].side == SIDE_BUGS) ecology_loot(a, i, (Side)(hits[i].by - 1), log);
            material_loot(a, (Side)(hits[i].by - 1), a->units[i].side == SIDE_BUGS ? 1 : 2, a->units[i].x, a->units[i].y, log);
        }
        if (!a->units[i].alive) {
            acts[i].kind = ACT_NONE;
        }
    }
}

/* Cargo passes to a nest, a store or an ally. Putting it down is also a
 * breather. */
enum { UNLOADING_RESTS = 10 };

static void deliver(Arena *a, Unit *u, const Intent *act, ArenaLog *log)
{
    int x = u->x + dir_dx(act->dir);
    int y = u->y + dir_dy(act->dir);
    bool nest = arena_nest_at(a, x, y) == (int)u->side;
    if (nest || arena_building_at(a, x, y) >= 0) {
        int kept = u->cargo - (u->kind == UNIT_CARRIER ? 0 : arena_deliver_toll(a, x, y));
        *material_pile(&a->colony[u->side], u->load) += kept;
        a->colony[u->side].stats.hauled[u->load] += kept;
        u->delivered += kept;
        turn_emit(log, EV_DELIVERED, u, (int)u->load, x, y, kept, act->line);
        u->cargo = 0;
        effort_give(u, UNLOADING_RESTS);
        return;
    }
    int o = arena_unit_at(a, x, y);
    if (o < 0 || a->units[o].side != u->side) {
        return; /* it walked away */
    }
    Unit *ally = &a->units[o];
    int room = ally->cargo_max - ally->cargo;
    int amount = u->cargo < room ? u->cargo : room;
    if (amount > 0 && (ally->cargo == 0 || ally->load == u->load)) {
        ally->load = u->load;
        ally->cargo += amount;
        u->cargo -= amount;
        turn_emit(log, EV_GAVE, u, ally->id, x, y, amount, act->line);
    }
}

void turn_nest(Arena *a, const Intent *acts, const bool *gnaw, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->alive && acts[i].kind == ACT_DROP) {
            deliver(a, u, &acts[i], log);
        }
        if (!u->alive || !gnaw[i]) {
            continue;
        }
        int nest = arena_nest_at(a, u->x + dir_dx(acts[i].dir), u->y + dir_dy(acts[i].dir));
        if (nest < COLONIES && a->colony[nest].stored > 0) {
            a->colony[nest].stored--;
            a->eaten++;
            arena_emit(log, (ArenaEvent){.kind = EV_EATEN, .unit = u->id, .other = -1, .x = a->colony[nest].nest_x,
                                         .y = a->colony[nest].nest_y, .value = 1, .side = (Side)nest});
        }
    }
}
