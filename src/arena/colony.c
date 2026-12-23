#include "arena/colony_parts.h"
#include "arena/rules.h"

/* Construction, recruiting, research, production and upkeep. Every choice
 * gives something up: scouts see but do not carry, carriers carry but do
 * not gather, soldiers only fight, and a building being raised or
 * improved does nothing until it is ready. */

/* cost is everything together; goods, how much of it is wood, stone and
 * scrap. What is left is bytes. */
const KindFacts colony_kinds[KIND_END] = {
    [BUILD_STORE] = {.cost = 8, .goods = {3, 0, 0}, .hp = 12, .vision = 2},
    [BUILD_FARM] = {.cost = 12, .goods = {4, 0, 0}, .hp = 8, .vision = 1},
    [BUILD_TOWER] = {.cost = 10, .goods = {0, 5, 0}, .hp = 16, .vision = TOWER_RANGE + 1, .attack = 3},
    [BUILD_BARRACKS] = {.cost = 10, .goods = {3, 2, 0}, .hp = 12, .vision = 2},
    [BUILD_LAB] = {.cost = 14, .goods = {0, 3, 2}, .hp = 8, .vision = 1},
    [BUILD_RADAR] = {.cost = 8, .goods = {1, 0, 2}, .hp = 6, .vision = 8},
    [BUILD_FENCE] = {.cost = 2, .goods = {1, 0, 0}, .hp = 10, .vision = 0},
    [BUILD_INN] = {.cost = 10, .goods = {4, 1, 0}, .hp = 10, .vision = 2},
    [BUILD_PIPE] = {.cost = 2, .goods = {0, 0, 1}, .hp = 3, .vision = 1},
    [BUILD_CLINIC] = {.cost = 10, .goods = {2, 2, 0}, .hp = 10, .vision = 1},
    [BUILD_KITCHEN] = {.cost = 9, .goods = {3, 1, 0}, .hp = 10, .vision = 1},
    [BUILD_WORKSHOP] = {.cost = 12, .goods = {3, 2, 2}, .hp = 10, .vision = 1},
    [BUILD_ARCHIVE] = {.cost = 10, .goods = {2, 0, 3}, .hp = 8, .vision = 1},
    [BUILD_MONUMENT] = {.cost = 56, .goods = {12, 14, 8}, .hp = 36, .vision = 2},
    [UNIT_WORKER] = {.cost = 6, .hp = 5, .vision = ARENA_VISION, .cargo = 3, .attack = 1, .build = 2, .mend = 1, .dig = 2, .breath = 40, .strength = 4, .reach = 1},
    [UNIT_SCOUT] = {.cost = 5, .hp = 3, .vision = 6, .cargo = 1, .build = 1, .dig = 1, .breath = 70, .strength = 2, .reach = 1},
    [UNIT_SOLDIER] = {.cost = 10, .hp = 9, .vision = ARENA_VISION, .attack = 3, .breath = 40, .reach = 1},
    [UNIT_ENGINEER] = {.cost = 8, .hp = 4, .vision = ARENA_VISION, .cargo = 2, .attack = 1, .build = 4, .mend = 3, .dig = 4, .breath = 36, .strength = 4, .reach = 1},
    [UNIT_CARRIER] = {.cost = 8, .hp = 4, .vision = ARENA_VISION, .cargo = 10, .build = 1, .dig = 1, .breath = 50, .strength = 14, .reach = 1},
    [UNIT_MEDIC] = {.cost = 8, .hp = 4, .vision = ARENA_VISION, .mend = 1, .breath = 40, .reach = 1},
    [UNIT_SLINGER] = {.cost = 10, .goods = {0, 1, 0}, .hp = 4, .vision = ARENA_VISION + 1, .attack = 2, .breath = 32, .reach = 3},
    [UNIT_MINER] = {.cost = 9, .goods = {0, 0, 1}, .hp = 6, .vision = 2, .cargo = 6, .attack = 1, .dig = 8, .breath = 50, .strength = 10, .reach = 1},
};

const KindFacts *kind_facts(Kind kind)
{
    return &colony_kinds[kind > KIND_NONE && kind < KIND_END ? kind : KIND_NONE];
}

int tech_cost(Tech t)
{
    static const int cost[TECH_COUNT] = {15, 20, 20, 25};
    return t >= 0 && t < TECH_COUNT ? cost[t] : 0;
}

int arena_building_at(const Arena *a, int x, int y)
{
    if (!arena_in_bounds(a, x, y) || a->tile[y][x] != TILE_BUILDING) {
        return -1;
    }
    for (int i = 0; i < a->building_count; i++) {
        if (a->buildings[i].kind != KIND_NONE && a->buildings[i].x == x && a->buildings[i].y == y) {
            return i;
        }
    }
    return -1;
}

int arena_count(const Arena *a, Side side, Kind kind)
{
    int n = 0;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        n += kind != KIND_NONE && b->kind == kind && b->side == side && b->work == 0;
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        n += u->alive && u->kind == kind && u->side == side;
    }
    return n;
}

int arena_integrity(const Arena *a, const Building *b)
{
    if (b->kind == KIND_NONE || b->hp <= 0 || b->level <= 0) return 0;
    int full = works_full_hp(a, b);
    int percent = 100 * b->hp / full;
    if (b->hp > full && percent == 100) return 101;
    return percent > 0 ? percent : 1;
}

/* Damage reduces capacity, never granting extra output for a shield. */
int colony_capacity(const Arena *a, const Building *b, int nominal)
{
    if (a->field.enabled < 3 || nominal == 0) return nominal;
    int full = works_full_hp(a, b);
    return b->hp >= full ? nominal : (nominal * b->hp + full - 1) / full;
}

int arena_population_max(const Arena *a, Side side)
{
    int n = FREE_POPULATION;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        int feeds = b->kind == BUILD_FARM ? FARM_POPULATION : b->kind == BUILD_INN ? INN_POPULATION : 0;
        n += b->side == side && b->work == 0 ? colony_capacity(a, b, feeds * b->level) : 0;
    }
    return n < ARENA_MAX_POPULATION ? n : ARENA_MAX_POPULATION;
}

static int colony_buildings(const Arena *a, Side side)
{
    int n = 0;
    for (int i = 0; i < a->building_count; i++) {
        Kind k = a->buildings[i].kind;
        n += k != KIND_NONE && k != BUILD_FENCE && k != BUILD_PIPE && a->buildings[i].side == side;
    }
    return n;
}

int arena_upkeep(const Arena *a, Side side)
{
    int due = (arena_population(a, side) + colony_buildings(a, side)) / UNITS_PER_UPKEEP;
    due += a->colony[side].held / HELD_PER_UPKEEP + follows(a, side, VOCATION_RAIDERS);
    if (spell_on(a, side, SPELL_FORK)) {
        due *= 2;
    }
    if (a->now == ROUND_COLD) {
        int warm = 0;
        for (int i = 0; i < a->building_count; i++) {
            const Building *b = &a->buildings[i];
            warm += b->kind == BUILD_INN && b->side == side && b->work == 0 ? INN_WARMS * b->level : 0;
        }
        due += due > warm ? due - warm : 0;
    }
    return due;
}

Price colony_base_price(const Arena *a, Side side, Kind kind)
{
    const KindFacts *f = kind_facts(kind);
    Price p = {{f->cost, f->goods[0], f->goods[1], f->goods[2]}};
    for (int g = 0; g < GOODS; g++) {
        p.of[MAT_BYTES] -= f->goods[g];
    }
    if (a->field.enabled && kind == BUILD_MONUMENT) p = (Price){{18, 6, 6, 3}};
    if (a->field.enabled == 1 && kind == BUILD_LAB) p = (Price){{9, 0, 2, 1}};
    if (a->field.enabled >= 2 && kind == BUILD_WORKSHOP) p = (Price){{6, 2, 1, 1}};
    if (a->field.enabled >= 2 && kind == BUILD_LAB) p = (Price){{7, 0, 1, 1}};
    p = vocation_price(a, side, kind, p);
    const bool sale = kind != KIND_NONE && a->now == ROUND_SALE && a->on_sale == kind;
    return sale ? price_times(p, 1, 2) : p;
}

Price arena_cost(const Arena *a, Side side, Kind kind)
{
    int same = 0;
    for (int i = 0; i < a->building_count && kind_is_building(kind); i++) {
        same += a->buildings[i].kind == kind && a->buildings[i].side == side;
    }
    const bool plain = kind == BUILD_FENCE || kind == BUILD_PIPE || same == 0;
    const Price p = colony_base_price(a, side, kind);
    if (a->field.enabled >= 2 && kind == BUILD_FARM && same) return price_times(p, 2 + same, 2);
    return plain ? p : price_times(p, CROWD + same, CROWD);
}

int arena_price(const Arena *a, Side side, Kind kind)
{
    const Price cost = arena_cost(a, side, kind);
    return cost.of[MAT_BYTES];
}

/* --- pipes ---------------------------------------------------------------------- */

/* A network is a graph: from the pipe, through its neighbours, until a
 * nest or a store is found. One broken pipe cuts off all that came after. */
bool arena_piped(const Arena *a, Side side, int x, int y)
{
    bool seen[ARENA_MAX_BUILDINGS] = {false};
    int queue[ARENA_MAX_BUILDINGS];
    int head = 0;
    int tail = 0;
    int first = arena_building_at(a, x, y);
    if (first < 0 || a->buildings[first].kind != BUILD_PIPE || a->buildings[first].side != side || a->buildings[first].work > 0) {
        return false;
    }
    queue[tail++] = first;
    seen[first] = true;
    while (head < tail) {
        const Building *b = &a->buildings[queue[head++]];
        for (int d = 0; d < DIR_COUNT; d++) {
            int nx = b->x + dir_dx(d);
            int ny = b->y + dir_dy(d);
            if (arena_nest_at(a, nx, ny) == (int)side) {
                return true;
            }
            int i = arena_building_at(a, nx, ny);
            if (i < 0 || seen[i] || a->buildings[i].side != side || a->buildings[i].work > 0) {
                continue;
            }
            if (a->buildings[i].kind == BUILD_STORE) {
                return true;
            }
            if (a->buildings[i].kind == BUILD_PIPE) {
                seen[i] = true;
                queue[tail++] = i;
            }
        }
    }
    return false;
}

int arena_deliver_toll(const Arena *a, int x, int y)
{
    int b = arena_building_at(a, x, y);
    return b >= 0 && a->buildings[b].kind == BUILD_PIPE ? PIPE_TOLL : 0;
}

int arena_score(const Arena *a, Side side)
{
    const Colony *c = &a->colony[side];
    int n = (c->stored + c->goods[0] + c->goods[1] + c->goods[2]) / IDLE_BYTES;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        const int worth = a->field.enabled && b->kind == BUILD_MONUMENT ? 33 : colony_kinds[b->kind].cost;
        n += b->side == side && b->work == 0 ? worth * b->level : 0;
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        n += u->alive && u->side == side ? colony_kinds[u->kind].cost : 0;
    }
    for (int t = 0; t < TECH_COUNT; t++) {
        n += a->colony[side].tech[t] ? tech_cost((Tech)t) : 0;
    }
    n += c->run.seals * SEAL_WORTH;
    return n + arena_repertoire(&a->colony[side].stats); /* trying something new is worth a point */
}
