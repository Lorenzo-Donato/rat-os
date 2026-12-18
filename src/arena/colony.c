#include "arena/rules.h"

#include <stdlib.h>
#include <string.h>

/* Construction, recruiting, research, production and upkeep. Every choice
 * gives something up: scouts see but do not carry, carriers carry but do
 * not gather, soldiers only fight, and a building being raised or
 * improved does nothing until it is ready. */

/* cost is everything together; goods, how much of it is wood, stone and
 * scrap. What is left is bytes. */
static const KindFacts facts[KIND_END] = {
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

enum {
    MEDIC_HEALS = 2,
    FREE_POPULATION = 6,
    FARM_POPULATION = 3,     /* more rats a farm can feed, per level */
    INN_POPULATION = 2,      /* and an inn */
    INN_HEALS_EVERY = 3,     /* turns, for a rat beside it */
    INN_WARMS = 3,           /* bytes of upkeep it saves in the cold, per level */
    PIPE_TOLL = 1,
    DIG_WORK = 8,
    WALL_STONE = 3,
    MINER_STONE = 5,
    UNITS_PER_UPKEEP = 3,    /* this many mouths or walls cost one byte */
    HELD_PER_UPKEEP = 32,    /* ints of the archive in use, for one byte */
    CLINIC_COOLS = 25,       /* heat, for a rat beside it */
    KITCHEN_GIVES = 20,      /* breath, for one byte */
    DEBT_PAID = 10,          /* of the leaks, per repair of the nest */
    RUBBLE = 5,              /* of a ruined building's price, the share left as scrap */
    CROWD = 4,               /* each of a kind adds its price over this to the next */
};

const KindFacts *kind_facts(Kind kind)
{
    return &facts[kind > KIND_NONE && kind < KIND_END ? kind : KIND_NONE];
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
static int capacity(const Arena *a, const Building *b, int nominal)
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
        n += b->side == side && b->work == 0 ? capacity(a, b, feeds * b->level) : 0;
    }
    return n < ARENA_MAX_POPULATION ? n : ARENA_MAX_POPULATION;
}

static int buildings_of(const Arena *a, Side side)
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
    int due = (arena_population(a, side) + buildings_of(a, side)) / UNITS_PER_UPKEEP;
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

static Price base_price(const Arena *a, Side side, Kind kind)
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
    const Price p = base_price(a, side, kind);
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
        const int worth = a->field.enabled && b->kind == BUILD_MONUMENT ? 33 : facts[b->kind].cost;
        n += b->side == side && b->work == 0 ? worth * b->level : 0;
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        n += u->alive && u->side == side ? facts[u->kind].cost : 0;
    }
    for (int t = 0; t < TECH_COUNT; t++) {
        n += a->colony[side].tech[t] ? tech_cost((Tech)t) : 0;
    }
    n += c->run.seals * SEAL_WORTH;
    return n + arena_repertoire(&a->colony[side].stats); /* trying something new is worth a point */
}

/* --- checking ------------------------------------------------------------------ */

/* A new one, or the next level of the one that is there. */
static Price build_price(const Arena *a, const Unit *u, const Building *here, Kind kind)
{
    Price price = here != NULL ? price_times(base_price(a, u->side, kind), here->level + 1, 1) : arena_cost(a, u->side, kind);
    return class_work_price(u->kind, price);
}

static bool has_monument(const Arena *a, Side side)
{
    for (int i = 0; i < a->building_count; i++) {
        if (a->buildings[i].kind == BUILD_MONUMENT && a->buildings[i].side == side) {
            return true;
        }
    }
    return false;
}

static ArenaRefusal check_build(const Arena *a, const Unit *u, Kind kind, int x, int y)
{
    if (!kind_is_building(kind)) {
        return REFUSE_BAD_KIND;
    }
    if (facts[u->kind].build == 0) {
        return REFUSE_CLASS;
    }
    int at = arena_building_at(a, x, y);
    const Building *b = at >= 0 ? &a->buildings[at] : NULL;
    if (b != NULL && (b->side != u->side || b->kind != kind)) {
        return REFUSE_OCCUPIED;
    }
    if (b != NULL && b->work > 0) {
        return REFUSE_NONE; /* goes on with the work, already paid */
    }
    if (b != NULL && b->level >= (kind == BUILD_MONUMENT ? 1 : BUILD_LEVELS)) {
        return REFUSE_MAX_LEVEL;
    }
    if (b == NULL && kind == BUILD_MONUMENT && has_monument(a, u->side)) {
        return REFUSE_ONLY_ONE;
    }
    if (b == NULL && (a->tile[y][x] != TILE_FLOOR || task_marked(a, x, y))) {
        return REFUSE_OCCUPIED;
    }
    const Price price = build_price(a, u, b, kind);
    return arena_affords(a, u->side, &price) ? REFUSE_NONE : REFUSE_POOR;
}

static const Price patch = {{[MAT_WOOD] = 1}};
static const Price brace = {{[MAT_STONE] = 1}};

static ArenaRefusal check_reinforce(const Arena *a, const Unit *u, int x, int y)
{
    if (a->field.enabled < 3) return REFUSE_NO_WORKS;
    if (u->kind != UNIT_ENGINEER) return REFUSE_CLASS;
    int i = arena_building_at(a, x, y);
    if (i < 0 || a->buildings[i].side != u->side) return REFUSE_NOT_YOURS;
    const Building *b = &a->buildings[i];
    int full = works_full_hp(a, b);
    if (b->work || b->hp < full) return REFUSE_NEEDS_FULL;
    if (b->hp > full) return REFUSE_REINFORCED;
    return arena_affords(a, u->side, &brace) ? REFUSE_NONE : REFUSE_STONE;
}

static ArenaRefusal check_repair(const Arena *a, const Unit *u, int x, int y)
{
    int nest = arena_nest_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int o = arena_unit_at(a, x, y);
    if (facts[u->kind].mend == 0) {
        return REFUSE_CLASS;
    }
    if (o >= 0) {
        const Unit *t = &a->units[o];
        if (t->side != u->side || u->kind != UNIT_MEDIC) {
            return REFUSE_CLASS;
        }
        return t->hp < t->max_hp || t->stunned > 0 || t->heat > 0 ? REFUSE_NONE : REFUSE_NOTHING_BROKEN;
    }
    if (a->tile[y][x] == TILE_CORRUPT) {
        return REFUSE_NONE;
    }
    if (a->field.enabled >= 3 && ((b >= 0 && a->buildings[b].side != u->side)
        || (nest < COLONIES && nest != (int)u->side))) return REFUSE_NOT_YOURS;
    if (b >= 0 && a->buildings[b].side == u->side) {
        const Building *t = &a->buildings[b];
        if (t->hp >= works_full_hp(a, t)) return REFUSE_NOTHING_BROKEN;
        if (a->field.enabled >= 3 && !arena_affords(a, u->side, &patch)) return REFUSE_WOOD;
        return REFUSE_NONE;
    }
    if (nest == (int)u->side) {
        const Colony *c = &a->colony[nest];
        if (a->field.enabled >= 3 && c->nest_hp <= 0) return REFUSE_NO_TARGET;
        if (a->field.enabled >= 3 && c->nest_hp < NEST_HP && !arena_affords(a, u->side, &patch)) return REFUSE_WOOD;
        return c->nest_hp < NEST_HP || c->debt > 0 ? REFUSE_NONE : REFUSE_NOTHING_BROKEN;
    }
    return REFUSE_NOTHING_BROKEN;
}

int works_full_hp(const Arena *a, const Building *b)
{
    int hp = facts[b->kind].hp * b->level;
    return follows(a, b->side, VOCATION_MASONS) ? hp * 3 / 2 : hp;
}

static ArenaRefusal check_salvage(const Arena *a, const Unit *u, int x, int y)
{
    int b = arena_building_at(a, x, y);
    if (facts[u->kind].build == 0) {
        return REFUSE_CLASS;
    }
    return b >= 0 && a->buildings[b].side == u->side ? REFUSE_NONE : REFUSE_NOT_YOURS;
}

ArenaRefusal works_check(const Arena *a, int index, const Intent *in, int x, int y)
{
    if (a->goal_kind != GOAL_RIVAL) {
        return REFUSE_NO_WORKS;
    }
    const Unit *u = &a->units[index];
    if (in->kind == ACT_DIG) {
        bool edge = x == 0 || y == 0 || x == a->w - 1 || y == a->h - 1;
        return facts[u->kind].dig == 0 ? REFUSE_CLASS : a->tile[y][x] != TILE_WALL || edge ? REFUSE_NO_WALL : REFUSE_NONE;
    }
    switch (in->kind) {
    case ACT_REINFORCE: return check_reinforce(a, u, x, y);
    case ACT_TRAIN: return class_check_train(a, u, (Kind)in->what, x, y);
    case ACT_BUILD: return check_build(a, u, (Kind)in->what, x, y);
    case ACT_SALVAGE: return check_salvage(a, u, x, y);
    case ACT_EQUIP: return gear_check_equip(a, u, (Item)in->what, x, y);
    case ACT_HAND: return gear_check_hand(a, u, x, y);
    default: return check_repair(a, u, x, y);
    }
}

/* --- works ------------------------------------------------------------------------ */

static void spend(Colony *c, int bytes)
{
    material_spend(c, &(Price){{bytes, 0, 0, 0}});
}

static void tell_works(ArenaLog *log, EventKind kind, const Unit *u, const Building *b, int line)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = u->id, .other = (int)b->kind, .x = b->x, .y = b->y,
                                 .value = b->level, .line = line, .side = u->side});
}

static void refuse(Arena *a, Unit *u, int x, int y, ArenaRefusal why, int line, ArenaLog *log)
{
    u->invalid++;
    a->colony[u->side].stats.refused++;
    arena_emit(log, (ArenaEvent){.kind = EV_INVALID, .unit = u->id, .other = -1, .x = x, .y = y,
                                 .value = (int)why, .line = line, .side = u->side});
}

static Building *new_building(Arena *a, Side side, Kind kind, int x, int y)
{
    int i = 0;
    while (i < a->building_count && a->buildings[i].kind != KIND_NONE) {
        i++;
    }
    if (i == ARENA_MAX_BUILDINGS) {
        return NULL;
    }
    a->building_count += i == a->building_count;
    a->buildings[i] = (Building){.kind = kind, .side = side, .x = x, .y = y, .hp = 1};
    a->tile[y][x] = TILE_BUILDING;
    return &a->buildings[i];
}

static void build(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    Kind kind = (Kind)act->what;
    ArenaRefusal why = arena_unit_at(a, x, y) >= 0 ? REFUSE_OCCUPIED : check_build(a, u, kind, x, y);
    if (why != REFUSE_NONE) { /* someone was faster, with the cell or the bytes */
        refuse(a, u, x, y, why, act->line, log);
        return;
    }
    int at = arena_building_at(a, x, y);
    Building *b = at >= 0 ? &a->buildings[at] : NULL;
    if (b == NULL || b->work == 0) {
        const Price price = build_price(a, u, b, kind);
        b = b != NULL ? b : new_building(a, u->side, kind, x, y);
        if (b == NULL) {
            refuse(a, u, x, y, REFUSE_OCCUPIED, act->line, log);
            return;
        }
        gear_built_over(a, x, y, u->side);
        material_spend(&a->colony[u->side], &price);
        b->level++;
        b->work = a->field.enabled && kind == BUILD_MONUMENT ? 33 : facts[kind].cost;
        tell_works(log, EV_BUILD_STARTED, u, b, act->line);
    }
    int done = facts[u->kind].build < b->work ? facts[u->kind].build : b->work;
    int full = works_full_hp(a, b);
    b->work -= done;
    b->hp = b->hp + done < full ? b->hp + done : full;
    if (b->work == 0) {
        tell_works(log, EV_BUILT, u, b, act->line);
        repertoire_add(a, u->side, REPERTOIRE_BUILD + (int)kind);
    }
}

static int mended(int *hp, int full, int amount)
{
    int done = full - *hp < amount ? full - *hp : amount;
    *hp += done;
    return done;
}

static void repair(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    int amount = facts[u->kind].mend;
    int o = arena_unit_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int done = 0;
    if (o >= 0 && a->units[o].side == u->side) {
        a->units[o].stunned = 0;
        a->units[o].heat = 0;
        done = mended(&a->units[o].hp, a->units[o].max_hp, MEDIC_HEALS);
    } else if (a->tile[y][x] == TILE_CORRUPT) {
        done = a->amount[y][x] < amount ? a->amount[y][x] : amount;
        a->amount[y][x] = (uint8_t)(a->amount[y][x] - done);
        if (a->amount[y][x] == 0) {
            a->tile[y][x] = TILE_FLOOR;
            arena_emit(log, (ArenaEvent){.kind = EV_CLEANED, .unit = u->id, .other = -1, .x = x, .y = y, .line = act->line, .side = u->side});
        }
    } else if (b >= 0) {
        done = mended(&a->buildings[b].hp, works_full_hp(a, &a->buildings[b]), amount);
    } else if (arena_nest_at(a, x, y) == (int)u->side) {
        Colony *c = &a->colony[u->side];
        c->debt = c->debt > DEBT_PAID ? c->debt - DEBT_PAID : 0;
        done = mended(&c->nest_hp, NEST_HP, amount);
    }
    if (a->field.enabled >= 3 && o < 0 && done > 0 && (b >= 0 || arena_nest_at(a, x, y) == (int)u->side)) {
        material_spend(&a->colony[u->side], &patch);
    }
    arena_emit(log, (ArenaEvent){.kind = EV_REPAIRED, .unit = u->id, .other = -1, .x = x, .y = y,
                                 .value = done, .line = act->line, .side = u->side});
}

/* Stone for whoever broke the wall, as much as it can carry. */
static void quarry(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log)
{
    int found = (u->kind == UNIT_MINER ? MINER_STONE : WALL_STONE) - follows(a, u->side, VOCATION_FORESTERS);
    int room = u->cargo > 0 && u->load != MAT_STONE ? 0 : u->cargo_max - u->cargo;
    int taken = found < room ? found : room;
    if (taken <= 0) {
        return;
    }
    u->load = MAT_STONE;
    u->cargo += taken;
    u->gathered += taken;
    ArenaEvent ev = unit_event(u, EV_QUARRIED, taken, line);
    ev.x = x;
    ev.y = y;
    arena_emit(log, ev);
}

/* A wall gives way little by little, whoever digs; the way is open to all. */
static void dig(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log)
{
    if (a->tile[y][x] != TILE_WALL) {
        return; /* someone finished it this turn */
    }
    a->amount[y][x] = (uint8_t)(a->amount[y][x] + facts[u->kind].dig);
    if (a->amount[y][x] >= DIG_WORK) {
        a->amount[y][x] = 0;
        a->tile[y][x] = TILE_FLOOR;
        arena_emit(log, (ArenaEvent){.kind = EV_DUG, .unit = u->id, .other = -1, .x = x, .y = y, .line = line, .side = u->side});
        quarry(a, u, x, y, line, log);
    }
}

static void clear_building(Arena *a, Building *b)
{
    a->tile[b->y][b->x] = TILE_FLOOR;
    b->kind = KIND_NONE;
}

/* Half of what it took to build comes back; three quarters for tinkers. */
static void salvage(Arena *a, const Unit *u, int x, int y, int line, ArenaLog *log)
{
    int i = arena_building_at(a, x, y);
    if (i < 0 || a->buildings[i].side != u->side) {
        return;
    }
    Building *b = &a->buildings[i];
    const int quarters = follows(a, u->side, VOCATION_TINKERS) ? 3 : 2;
    for (int g = 0; g < GOODS; g++) {
        a->colony[u->side].goods[g] += facts[b->kind].goods[g] * b->level * quarters / 4;
    }
    arena_emit(log, (ArenaEvent){.kind = EV_SALVAGED, .unit = u->id, .other = (int)b->kind, .x = x, .y = y, .line = line, .side = u->side});
    clear_building(a, b);
}

/* Someone before it may have spent the bytes. */
static void train(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    Kind kind = (Kind)act->what;
    ArenaRefusal why = class_check_train(a, u, kind, x, y);
    if (why != REFUSE_NONE) {
        refuse(a, u, x, y, why, act->line, log);
        return;
    }
    spend(&a->colony[u->side], arena_train_price(kind));
    class_train(a, u, kind, act->line, log);
}

static void equip(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    ArenaRefusal why = gear_check_equip(a, u, (Item)act->what, x, y);
    if (why != REFUSE_NONE) {
        refuse(a, u, x, y, why, act->line, log);
        return;
    }
    gear_equip(a, u, (Item)act->what, act->line, log);
}

/* Whoever was beside it may have walked away. */
static void hand(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log)
{
    const ArenaRefusal why = gear_check_hand(a, u, x, y);
    if (why != REFUSE_NONE) {
        refuse(a, u, x, y, why, line, log);
        return;
    }
    gear_hand(a, u, x, y, line, log);
}

static bool construction(ActionKind kind)
{
    return kind == ACT_REPAIR || kind == ACT_REINFORCE || kind == ACT_BUILD || kind == ACT_SALVAGE;
}

/* Snapshot before combat. Never infer damage from the bounded display log. */
void works_prepare(const Arena *a, const Intent *acts, WorkTarget *targets)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (!construction(acts[i].kind)) continue;
        const Unit *u = &a->units[i];
        int x = u->x + dir_dx(acts[i].dir), y = u->y + dir_dy(acts[i].dir);
        int b = arena_building_at(a, x, y);
        int nest = arena_nest_at(a, x, y);
        const Building *work = b >= 0 ? &a->buildings[b] : NULL;
        targets[i] = (WorkTarget){
            .actor_hp = u->hp, .building = b, .patient = arena_unit_at(a, x, y),
            .target_hp = work ? work->hp : nest < COLONIES ? a->colony[nest].nest_hp : 0,
            .level = work ? work->level : 0, .work = work ? work->work : 0
        };
    }
}

static bool interrupted(const Arena *a, const Unit *u, ActionKind kind, const WorkTarget *t, int x, int y)
{
    int at = arena_building_at(a, x, y);
    if (t->building >= 0 && (at != t->building || a->buildings[at].hp < t->target_hp)) return true;
    /* A second builder may finish the order, never buy the next upgrade. */
    if (kind == ACT_BUILD && at >= 0 && !a->buildings[at].work
        && (t->work || a->buildings[at].level != t->level)) return true;
    if (kind != ACT_REPAIR && kind != ACT_REINFORCE) return false;
    if (u->hp < t->actor_hp || at != t->building || arena_unit_at(a, x, y) != t->patient) return true;
    int nest = arena_nest_at(a, x, y);
    return nest < COLONIES && a->colony[nest].nest_hp < t->target_hp;
}

void works_resolve(Arena *a, const Intent *acts, const WorkTarget *targets, ArenaLog *log)
{
    int order[ARENA_MAX_UNITS];
    for (int i = 0; i < a->unit_count; i++) {
        order[i] = i;
    }
    thinking_order(a, order, a->unit_count);
    for (int k = 0; k < a->unit_count; k++) {
        int i = order[k];
        Unit *u = &a->units[i];
        int x = u->x + dir_dx(acts[i].dir);
        int y = u->y + dir_dy(acts[i].dir);
        ActionKind kind = acts[i].kind;
        if (u->alive && a->field.enabled >= 3 && construction(kind)) {
            ArenaRefusal why = REFUSE_NONE;
            if (interrupted(a, u, kind, &targets[i], x, y)) why = REFUSE_INTERRUPTED;
            else if (kind == ACT_REPAIR) why = check_repair(a, u, x, y);
            else if (kind == ACT_REINFORCE) why = check_reinforce(a, u, x, y);
            if (why != REFUSE_NONE) {
                refuse(a, u, x, y, why, acts[i].line, log);
                continue;
            }
            if (kind == ACT_REINFORCE) {
                Building *b = &a->buildings[targets[i].building];
                int extra = (works_full_hp(a, b) + 3) / 4;
                material_spend(&a->colony[u->side], &brace);
                b->hp += extra;
                arena_emit(log, (ArenaEvent){.kind = EV_REINFORCED, .unit = u->id, .other = b->kind,
                           .x = x, .y = y, .value = extra, .line = acts[i].line, .side = u->side});
                continue;
            }
        }
        if (u->alive && acts[i].kind == ACT_BUILD) {
            build(a, u, &acts[i], x, y, log);
        } else if (u->alive && acts[i].kind == ACT_REPAIR) {
            repair(a, u, &acts[i], x, y, log);
        } else if (u->alive && acts[i].kind == ACT_DIG) {
            dig(a, u, x, y, acts[i].line, log);
        } else if (u->alive && acts[i].kind == ACT_TRAIN) {
            train(a, u, &acts[i], x, y, log);
        } else if (u->alive && acts[i].kind == ACT_SALVAGE) {
            salvage(a, u, x, y, acts[i].line, log);
        } else if (u->alive && acts[i].kind == ACT_EQUIP) {
            equip(a, u, &acts[i], x, y, log);
        } else if (u->alive && acts[i].kind == ACT_HAND) {
            hand(a, u, x, y, acts[i].line, log);
        }
    }
}

/* --- fighting -------------------------------------------------------------------- */

static void ruin(Arena *a, Building *b, Side by, ArenaLog *log)
{
    arena_emit(log, (ArenaEvent){.kind = EV_RUINED, .unit = -1, .other = (int)b->kind, .x = b->x, .y = b->y, .side = b->side});
    if (side_is_colony(by)) {
        material_loot(a, by, 1 + facts[b->kind].cost / RUBBLE, b->x, b->y, log);
    }
    clear_building(a, b);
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
            int hit = class_shelter(a, best, spell_damage(a, a->units[best].side, capacity(a, b, facts[BUILD_TOWER].attack + (b->level == BUILD_LEVELS))));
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
    spend(c, paid);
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
        done = mended(&u->hp, u->max_hp, b->level);
    }
    if (b->kind == BUILD_CLINIC) {
        u->heat = u->heat > CLINIC_COOLS * b->level ? u->heat - CLINIC_COOLS * b->level : 0;
    }
    if (done > 0) {
        arena_emit(log, unit_event(u, EV_HEALED, done, 0));
    }
    Colony *c = &a->colony[b->side];
    if (b->kind == BUILD_KITCHEN && c->stored > 0 && u->breath <= arena_breath_max(u) - KITCHEN_GIVES) {
        spend(c, 1);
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
    const Price price = arena_cost(a, side, kind);
    if (!arena_affords(a, side, &price)) {
        return REFUSE_POOR;
    }
    int slot = birthplace(a, side, kind, &x, &y) ? arena_add_unit(a, side, kind, x, y) : -1;
    if (slot < 0) {
        return REFUSE_NO_ROOM;
    }
    material_spend(&a->colony[side], &price);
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
    spend(c, cost);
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
