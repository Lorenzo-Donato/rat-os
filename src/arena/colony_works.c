/* Building, repairing, digging and salvaging. */
#include "arena/colony_parts.h"
#include "arena/rules.h"

/* --- checking ------------------------------------------------------------------ */

/* A new one, or the next level of the one that is there. */
static Price build_price(const Arena *a, const Unit *u, const Building *here, Kind kind)
{
    Price colony_price = here != NULL ? price_times(colony_base_price(a, u->side, kind), here->level + 1, 1) : arena_cost(a, u->side, kind);
    return class_work_price(u->kind, colony_price);
}

static bool colony_has_monument(const Arena *a, Side side)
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
    if (colony_kinds[u->kind].build == 0) {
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
    if (b == NULL && kind == BUILD_MONUMENT && colony_has_monument(a, u->side)) {
        return REFUSE_ONLY_ONE;
    }
    if (b == NULL && (a->tile[y][x] != TILE_FLOOR || task_marked(a, x, y))) {
        return REFUSE_OCCUPIED;
    }
    const Price colony_price = build_price(a, u, b, kind);
    return arena_affords(a, u->side, &colony_price) ? REFUSE_NONE : REFUSE_POOR;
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

static ArenaRefusal check_heal(const Unit *medic, const Unit *t)
{
    if (t->side != medic->side || medic->kind != UNIT_MEDIC) {
        return REFUSE_CLASS;
    }
    return t->hp < t->max_hp || t->stunned > 0 || t->heat > 0 ? REFUSE_NONE : REFUSE_NOTHING_BROKEN;
}

static ArenaRefusal check_mend_building(const Arena *a, const Building *t)
{
    if (t->hp >= works_full_hp(a, t)) return REFUSE_NOTHING_BROKEN;
    if (a->field.enabled >= 3 && !arena_affords(a, t->side, &patch)) return REFUSE_WOOD;
    return REFUSE_NONE;
}

static ArenaRefusal check_mend_nest(const Arena *a, Side side)
{
    const Colony *c = &a->colony[side];
    if (a->field.enabled >= 3 && c->nest_hp <= 0) return REFUSE_NO_TARGET;
    if (a->field.enabled >= 3 && c->nest_hp < NEST_HP && !arena_affords(a, side, &patch)) return REFUSE_WOOD;
    return c->nest_hp < NEST_HP || c->debt > 0 ? REFUSE_NONE : REFUSE_NOTHING_BROKEN;
}

static ArenaRefusal works_check_repair(const Arena *a, const Unit *u, int x, int y)
{
    int nest = arena_nest_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int o = arena_unit_at(a, x, y);
    if (colony_kinds[u->kind].mend == 0) {
        return REFUSE_CLASS;
    }
    if (o >= 0) {
        return check_heal(u, &a->units[o]);
    }
    if (a->tile[y][x] == TILE_CORRUPT) {
        return REFUSE_NONE;
    }
    if (a->field.enabled >= 3 && ((b >= 0 && a->buildings[b].side != u->side)
        || (nest < COLONIES && nest != (int)u->side))) return REFUSE_NOT_YOURS;
    if (b >= 0 && a->buildings[b].side == u->side) {
        return check_mend_building(a, &a->buildings[b]);
    }
    if (nest == (int)u->side) {
        return check_mend_nest(a, u->side);
    }
    return REFUSE_NOTHING_BROKEN;
}

int works_full_hp(const Arena *a, const Building *b)
{
    int hp = colony_kinds[b->kind].hp * b->level;
    return follows(a, b->side, VOCATION_MASONS) ? hp * 3 / 2 : hp;
}

static ArenaRefusal works_check_salvage(const Arena *a, const Unit *u, int x, int y)
{
    int b = arena_building_at(a, x, y);
    if (colony_kinds[u->kind].build == 0) {
        return REFUSE_CLASS;
    }
    return b >= 0 && a->buildings[b].side == u->side ? REFUSE_NONE : REFUSE_NOT_YOURS;
}

ArenaRefusal works_check(const Arena *a, int index, const Intent *in, int x, int y)
{
    if (!arena_colony_rules(a)) {
        return REFUSE_NO_WORKS;
    }
    const Unit *u = &a->units[index];
    if (in->kind == ACT_DIG) {
        bool edge = x == 0 || y == 0 || x == a->w - 1 || y == a->h - 1;
        return colony_kinds[u->kind].dig == 0 ? REFUSE_CLASS : a->tile[y][x] != TILE_WALL || edge ? REFUSE_NO_WALL : REFUSE_NONE;
    }
    switch (in->kind) {
    case ACT_REINFORCE: return check_reinforce(a, u, x, y);
    case ACT_TRAIN: return class_check_train(a, u, (Kind)in->what, x, y);
    case ACT_BUILD: return check_build(a, u, (Kind)in->what, x, y);
    case ACT_SALVAGE: return works_check_salvage(a, u, x, y);
    case ACT_EQUIP: return gear_check_equip(a, u, (Item)in->what, x, y);
    case ACT_HAND: return gear_check_hand(a, u, x, y);
    default: return works_check_repair(a, u, x, y);
    }
}

/* --- works ------------------------------------------------------------------------ */

void colony_spend(Colony *c, int bytes)
{
    material_spend(c, &(Price){{bytes, 0, 0, 0}});
}

static void colony_tell(ArenaLog *log, EventKind kind, const Unit *u, const Building *b, int line)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = u->id, .other = (int)b->kind, .x = b->x, .y = b->y,
                                 .value = b->level, .line = line, .side = u->side});
}

static void colony_refuse(Arena *a, Unit *u, int x, int y, ArenaRefusal why, int line, ArenaLog *log)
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

static void colony_build(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    Kind kind = (Kind)act->what;
    ArenaRefusal why = arena_unit_at(a, x, y) >= 0 ? REFUSE_OCCUPIED : check_build(a, u, kind, x, y);
    if (why != REFUSE_NONE) { /* someone was faster, with the cell or the bytes */
        colony_refuse(a, u, x, y, why, act->line, log);
        return;
    }
    int at = arena_building_at(a, x, y);
    Building *b = at >= 0 ? &a->buildings[at] : NULL;
    if (b == NULL || b->work == 0) {
        const Price colony_price = build_price(a, u, b, kind);
        b = b != NULL ? b : new_building(a, u->side, kind, x, y);
        if (b == NULL) {
            colony_refuse(a, u, x, y, REFUSE_OCCUPIED, act->line, log);
            return;
        }
        gear_built_over(a, x, y, u->side);
        material_spend(&a->colony[u->side], &colony_price);
        b->level++;
        b->work = a->field.enabled && kind == BUILD_MONUMENT ? 33 : colony_kinds[kind].cost;
        colony_tell(log, EV_BUILD_STARTED, u, b, act->line);
    }
    int done = colony_kinds[u->kind].build < b->work ? colony_kinds[u->kind].build : b->work;
    int full = works_full_hp(a, b);
    b->work -= done;
    b->hp = b->hp + done < full ? b->hp + done : full;
    if (b->work == 0) {
        colony_tell(log, EV_BUILT, u, b, act->line);
        repertoire_add(a, u->side, REPERTOIRE_BUILD + (int)kind);
    }
}

int colony_mended(int *hp, int full, int amount)
{
    int done = full - *hp < amount ? full - *hp : amount;
    *hp += done;
    return done;
}

static void repair(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    int amount = colony_kinds[u->kind].mend;
    int o = arena_unit_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int done = 0;
    if (o >= 0 && a->units[o].side == u->side) {
        a->units[o].stunned = 0;
        a->units[o].heat = 0;
        done = colony_mended(&a->units[o].hp, a->units[o].max_hp, MEDIC_HEALS);
    } else if (a->tile[y][x] == TILE_CORRUPT) {
        done = a->amount[y][x] < amount ? a->amount[y][x] : amount;
        a->amount[y][x] = (uint8_t)(a->amount[y][x] - done);
        if (a->amount[y][x] == 0) {
            a->tile[y][x] = TILE_FLOOR;
            arena_emit(log, (ArenaEvent){.kind = EV_CLEANED, .unit = u->id, .other = -1, .x = x, .y = y, .line = act->line, .side = u->side});
        }
    } else if (b >= 0) {
        done = colony_mended(&a->buildings[b].hp, works_full_hp(a, &a->buildings[b]), amount);
    } else if (arena_nest_at(a, x, y) == (int)u->side) {
        Colony *c = &a->colony[u->side];
        c->debt = c->debt > DEBT_PAID ? c->debt - DEBT_PAID : 0;
        done = colony_mended(&c->nest_hp, NEST_HP, amount);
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
static void colony_dig(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log)
{
    if (a->tile[y][x] != TILE_WALL) {
        return; /* someone finished it this turn */
    }
    a->amount[y][x] = (uint8_t)(a->amount[y][x] + colony_kinds[u->kind].dig);
    if (a->amount[y][x] >= DIG_WORK) {
        a->amount[y][x] = 0;
        a->tile[y][x] = TILE_FLOOR;
        arena_emit(log, (ArenaEvent){.kind = EV_DUG, .unit = u->id, .other = -1, .x = x, .y = y, .line = line, .side = u->side});
        quarry(a, u, x, y, line, log);
    }
}

void colony_clear_building(Arena *a, Building *b)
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
        a->colony[u->side].goods[g] += colony_kinds[b->kind].goods[g] * b->level * quarters / 4;
    }
    arena_emit(log, (ArenaEvent){.kind = EV_SALVAGED, .unit = u->id, .other = (int)b->kind, .x = x, .y = y, .line = line, .side = u->side});
    colony_clear_building(a, b);
}

/* Someone before it may have spent the bytes. */
static void train(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    Kind kind = (Kind)act->what;
    ArenaRefusal why = class_check_train(a, u, kind, x, y);
    if (why != REFUSE_NONE) {
        colony_refuse(a, u, x, y, why, act->line, log);
        return;
    }
    colony_spend(&a->colony[u->side], arena_train_price(kind));
    class_train(a, u, kind, act->line, log);
}

static void equip(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    ArenaRefusal why = gear_check_equip(a, u, (Item)act->what, x, y);
    if (why != REFUSE_NONE) {
        colony_refuse(a, u, x, y, why, act->line, log);
        return;
    }
    gear_equip(a, u, (Item)act->what, act->line, log);
}

/* Whoever was beside it may have walked away. */
static void hand(Arena *a, Unit *u, int x, int y, int line, ArenaLog *log)
{
    const ArenaRefusal why = gear_check_hand(a, u, x, y);
    if (why != REFUSE_NONE) {
        colony_refuse(a, u, x, y, why, line, log);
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

/* The construction of the later fields: refused, or a reinforcement done.
 * False if the act is still to be done. */
static bool construct(Arena *a, Unit *u, const Intent *act, const WorkTarget *target, int x, int y, ArenaLog *log)
{
    ArenaRefusal why = REFUSE_NONE;
    if (interrupted(a, u, act->kind, target, x, y)) why = REFUSE_INTERRUPTED;
    else if (act->kind == ACT_REPAIR) why = works_check_repair(a, u, x, y);
    else if (act->kind == ACT_REINFORCE) why = check_reinforce(a, u, x, y);
    if (why != REFUSE_NONE) {
        colony_refuse(a, u, x, y, why, act->line, log);
        return true;
    }
    if (act->kind != ACT_REINFORCE) return false;
    Building *b = &a->buildings[target->building];
    int extra = (works_full_hp(a, b) + 3) / 4;
    material_spend(&a->colony[u->side], &brace);
    b->hp += extra;
    arena_emit(log, (ArenaEvent){.kind = EV_REINFORCED, .unit = u->id, .other = b->kind,
               .x = x, .y = y, .value = extra, .line = act->line, .side = u->side});
    return true;
}

static void work(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    switch (act->kind) {
    case ACT_BUILD: colony_build(a, u, act, x, y, log); break;
    case ACT_REPAIR: repair(a, u, act, x, y, log); break;
    case ACT_DIG: colony_dig(a, u, x, y, act->line, log); break;
    case ACT_TRAIN: train(a, u, act, x, y, log); break;
    case ACT_SALVAGE: salvage(a, u, x, y, act->line, log); break;
    case ACT_EQUIP: equip(a, u, act, x, y, log); break;
    case ACT_HAND: hand(a, u, x, y, act->line, log); break;
    default: break;
    }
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
        if (!u->alive) continue;
        if (a->field.enabled >= 3 && construction(acts[i].kind) && construct(a, u, &acts[i], &targets[i], x, y, log)) continue;
        work(a, u, &acts[i], x, y, log);
    }
}
