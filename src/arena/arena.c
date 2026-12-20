#include "arena/rules.h"

#include <stdlib.h>
#include <string.h>

/* xorshift32: small, fast and the same on every platform */
uint32_t arena_random(Arena *a)
{
    uint32_t x = a->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    a->rng = x;
    return x;
}

int dir_dx(int dir)
{
    return dir == DIR_EAST ? 1 : dir == DIR_WEST ? -1 : 0;
}

int dir_dy(int dir)
{
    return dir == DIR_SOUTH ? 1 : dir == DIR_NORTH ? -1 : 0;
}

bool arena_in_bounds(const Arena *a, int x, int y)
{
    return x >= 0 && y >= 0 && x < a->w && y < a->h;
}

int arena_unit_at(const Arena *a, int x, int y)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && u->x == x && u->y == y) {
            return i;
        }
    }
    return -1;
}

const Unit *arena_unit_by_id(const Arena *a, int id)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].id == id) {
            return &a->units[i];
        }
    }
    return NULL;
}

int arena_population(const Arena *a, Side side)
{
    int n = 0;
    for (int i = 0; i < a->unit_count; i++) {
        n += a->units[i].alive && a->units[i].side == side;
    }
    return n;
}

int arena_colony_alive(const Arena *a)
{
    return arena_population(a, SIDE_COLONY);
}

/* A new unit. A fallen bug's slot is reused; a rat's only when there is
 * no other room (its record stays for the diagnostics). */
static int free_slot(const Arena *a, Side side)
{
    for (int i = 0; i < a->unit_count && side == SIDE_BUGS; i++) {
        if (!a->units[i].alive && a->units[i].side == SIDE_BUGS) {
            return i;
        }
    }
    if (a->unit_count < ARENA_MAX_UNITS) {
        return a->unit_count;
    }
    for (int i = 0; i < a->unit_count; i++) {
        if (!a->units[i].alive) {
            return i;
        }
    }
    return -1;
}

int arena_add_unit(Arena *a, Side side, Kind kind, int x, int y)
{
    static const KindFacts bug = {.hp = 3, .attack = 1};
    int slot = free_slot(a, side);
    if (slot < 0) {
        return -1;
    }
    a->unit_count += slot == a->unit_count;
    const KindFacts *f = side == SIDE_BUGS ? &bug : kind_facts(kind);
    Unit *u = &a->units[slot];
    memset(u, 0, sizeof *u);
    u->id = a->next_id++;
    u->side = side;
    u->kind = kind;
    u->alive = true;
    u->x = x;
    u->y = y;
    u->max_hp = u->hp = f->hp;
    u->cargo_max = f->cargo;
    u->attack = f->attack;
    if (side_is_colony(side)) {
        const bool *tech = a->colony[side].tech;
        u->pilot = a->colony[side].born++ % 2;
        u->cargo_max += tech[TECH_CHEEKS] && f->cargo > 0 ? 2 : 0;
        u->attack += tech[TECH_TEETH] && class_fights(kind) ? 1 : 0;
        u->breath = f->breath;
    }
    if (a->field.enabled) ecology_birth(a, slot);
    return slot;
}

int arena_nest_at(const Arena *a, int x, int y)
{
    int c = 0;
    while (c < COLONIES && !(a->colony[c].playing && a->colony[c].nest_x == x && a->colony[c].nest_y == y)) {
        c++;
    }
    return c;
}

static void look_around(Arena *a, Side side, int cx, int cy, int range)
{
    Colony *c = &a->colony[side];
    for (int dy = -range; dy <= range; dy++) {
        int reach = range - abs(dy);
        for (int x = cx - reach; x <= cx + reach; x++) {
            int y = cy + dy;
            if (!arena_in_bounds(a, x, y)) {
                continue;
            }
            bool rival = a->tile[y][x] == TILE_NEST && arena_nest_at(a, x, y) != (int)side;
            c->visible[y][x] = true;
            c->seen[y][x] = rival ? TILE_RIVAL_NEST : a->tile[y][x];
        }
    }
}

void arena_update_vision(Arena *a)
{
    for (int i = 0; i < COLONIES; i++) {
        Colony *c = &a->colony[i];
        memset(c->visible, 0, sizeof c->visible);
        if (c->playing) { /* a colony always knows its own nest */
            c->seen[c->nest_y][c->nest_x] = TILE_NEST;
        }
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && side_is_colony(u->side)) {
            look_around(a, u->side, u->x, u->y, u->jammed > 0 ? 1 : kind_facts(u->kind)->vision + worn(u, ITEM_LAMP));
        }
    }
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if (b->kind != KIND_NONE && b->work == 0) {
            look_around(a, b->side, b->x, b->y, kind_facts(b->kind)->vision + (b->kind == BUILD_RADAR ? 2 * (b->level - 1) : 0));
            if (b->kind == BUILD_MONUMENT) { /* nobody misses it */
                look_around(a, side_other(b->side), b->x, b->y, 1);
            }
        }
    }
    for (int i = 0; arena_colony_rules(a) && i < COLONIES; i++) {
        if (!a->colony[i].playing) continue;
        look_around(a, (Side)i, a->colony[i].nest_x, a->colony[i].nest_y, ARENA_VISION);
    }
}

/* Reads one character of the map. Returns false if it means nothing. */
static bool place_tile(Arena *a, const ArenaScenario *sc, int x, int y)
{
    a->tile[y][x] = TILE_FLOOR;
    switch (sc->rows[y][x]) {
    case '#':
        a->tile[y][x] = TILE_WALL;
        return true;
    case '*':
        a->tile[y][x] = TILE_CRUMBS;
        a->amount[y][x] = (uint8_t)sc->deposit_amount;
        return true;
    case 'N':
        a->tile[y][x] = TILE_NEST;
        a->colony[SIDE_COLONY].playing = true;
        a->colony[SIDE_COLONY].nest_x = x;
        a->colony[SIDE_COLONY].nest_y = y;
        return true;
    case 'b':
        if (a->spawn_count < ARENA_MAX_SPAWNS) {
            a->spawn_x[a->spawn_count] = x;
            a->spawn_y[a->spawn_count] = y;
            a->spawn_count++;
        }
        return true;
    case 'X':
        a->target_x = x;
        a->target_y = y;
        return true;
    case 'M': return gear_place(a, ITEM_BAG, 1, x, y);
    case 'L': return gear_place(a, ITEM_LAMP, 1, x, y);
    case 'V': return gear_place(a, ITEM_FAN, 1, x, y);
    case '^': return traps_place(a, x, y);
    case 'r':
    case 'B':
    case '.':
        return true;
    default:
        return false;
    }
}

/* Units are numbered in reading order, rats first, so ids do not depend on
 * anything else. */
static bool place_units(Arena *a, const ArenaScenario *sc, char mark, Side side)
{
    bool engineer = sc->goal_kind == GOAL_FORTIFY || sc->goal_kind == GOAL_GUARD;
    Kind kind = side == SIDE_BUGS ? KIND_NONE : engineer ? UNIT_ENGINEER : UNIT_WORKER;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            if (sc->rows[y][x] == mark && arena_add_unit(a, side, kind, x, y) < 0) {
                return false;
            }
        }
    }
    return true;
}

bool arena_load(Arena *a, const ArenaScenario *sc, uint32_t seed)
{
    memset(a, 0, sizeof *a);
    int h = 0;
    while (sc->rows[h] != NULL) {
        h++;
    }
    if (h == 0 || h > ARENA_MAX_H) {
        return false;
    }
    int w = (int)strlen(sc->rows[0]);
    if (w == 0 || w > ARENA_MAX_W) {
        return false;
    }
    a->w = w;
    a->h = h;
    memset(a->colony[SIDE_COLONY].seen, TILE_UNKNOWN, sizeof a->colony[SIDE_COLONY].seen);
    a->target_x = a->target_y = -1;
    a->next_id = 1;
    for (int y = 0; y < h; y++) {
        if ((int)strlen(sc->rows[y]) != w) {
            return false;
        }
        for (int x = 0; x < w; x++) {
            if (!place_tile(a, sc, x, y)) {
                return false;
            }
        }
    }
    if (!a->colony[SIDE_COLONY].playing) {
        return false;
    }
    a->goal_kind = sc->goal_kind;
    if (arena_colony_rules(a)) {
        a->field.enabled = 3;
        a->colony[SIDE_COLONY].nest_hp = NEST_HP;
    }
    if (!place_units(a, sc, 'r', SIDE_COLONY) || !place_units(a, sc, 'B', SIDE_BUGS)) {
        return false;
    }
    a->goal = sc->goal_kind == GOAL_REACH ? 1 : sc->goal;
    a->max_turns = sc->max_turns;
    a->bug_first_turn = sc->bug_first_turn;
    a->bug_every = sc->bug_every > 0 ? sc->bug_every : 1;
    a->bug_max = sc->bug_max;
    a->seed = seed;
    a->rng = seed != 0 ? seed : 0x9E3779B9u;
    Colony *home = &a->colony[SIDE_COLONY];
    if ((sc->goal_kind == GOAL_FORTIFY || sc->goal_kind == GOAL_GUARD) && a->target_x < 0) return false;
    if (sc->goal_kind == GOAL_FORTIFY) {
        a->tile[a->target_y][a->target_x] = TILE_BUILDING;
        a->buildings[a->building_count++] = (Building){.kind = BUILD_TOWER, .level = 1, .hp = 1,
            .side = SIDE_RIVAL, .x = a->target_x, .y = a->target_y};
        home->stored = 15;
        home->goods[MAT_STONE - 1] = 6;
        home->goods[MAT_WOOD - 1] = 3;
    } else if (sc->goal_kind == GOAL_GUARD) {
        home->goods[MAT_SCRAP - 1] = 2;
    } else if (sc->goal_kind == GOAL_RECOVER) {
        if (!a->unit_count || a->units[0].side != SIDE_COLONY) return false;
        a->units[0].breath = 1;
    } else if (sc->goal_kind == GOAL_SUPPLY) {
        home->stored = 3;
    }
    if (sc->rounds || sc->goal_kind == GOAL_SUPPLY) {
        rounds_begin(a, PACE_WILD);
        if (sc->first_event != ROUND_CALM) {
            a->next = sc->first_event; /* a lesson that needs one event in particular */
        }
    }
    a->outcome = OUTCOME_RUNNING;
    arena_update_vision(a);
    gear_spot(a, NULL);
    traps_spot(a, NULL);
    return true;
}

/* --- checking ------------------------------------------------------------------ */

/* What comes out of a tile, MAT_COUNT if nothing does. */
static Matter material_in(int tile)
{
    return tile == TILE_CRUMBS ? MAT_BYTES : tile == TILE_GROVE ? MAT_WOOD : tile == TILE_HEAP ? MAT_SCRAP : MAT_COUNT;
}

static ArenaRefusal check_gather(const Arena *a, const Unit *u, int tile)
{
    if (material_in(tile) == MAT_COUNT) {
        return REFUSE_NOT_DEPOSIT;
    }
    if (u->cargo_max == 0 || u->kind == UNIT_CARRIER) {
        return REFUSE_CLASS;
    }
    if (spell_on(a, u->side, SPELL_RUSH)) {
        return REFUSE_SPELL;
    }
    if (u->cargo > 0 && u->load != material_in(tile)) {
        return REFUSE_MIXED;
    }
    return u->cargo >= u->cargo_max ? REFUSE_CARGO_FULL : REFUSE_NONE;
}

/* Its own nest, a finished store, a pipe that leads to one, or an ally
 * with room. */
static ArenaRefusal check_drop(const Arena *a, const Unit *u, int x, int y)
{
    int b = arena_building_at(a, x, y);
    int o = arena_unit_at(a, x, y);
    bool store = b >= 0 && a->buildings[b].side == u->side && a->buildings[b].kind == BUILD_STORE && a->buildings[b].work == 0;
    bool piped = b >= 0 && arena_piped(a, u->side, x, y);
    bool ally = o >= 0 && arena_colony_rules(a) && a->units[o].side == u->side;
    if (arena_nest_at(a, x, y) != (int)u->side && !store && !piped && !ally) {
        return REFUSE_NOT_NEST;
    }
    if (u->cargo == 0) {
        return REFUSE_CARGO_EMPTY;
    }
    if (ally && a->units[o].cargo > 0 && a->units[o].load != u->load) {
        return REFUSE_MIXED;
    }
    return ally && a->units[o].cargo >= a->units[o].cargo_max ? REFUSE_CARGO_FULL : REFUSE_NONE;
}

/* Something an attack may land on: an enemy, or its nest or works. */
static bool hostile(const Arena *a, const Unit *u, int x, int y)
{
    int o = arena_unit_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int nest = arena_nest_at(a, x, y);
    return o >= 0 ? a->units[o].side != u->side
                  : (b >= 0 && a->buildings[b].side != u->side) || (nest < COLONIES && nest != (int)u->side);
}

bool arena_aim(const Arena *a, const Unit *u, int dir, int *x, int *y)
{
    const int reach = side_is_colony(u->side) ? kind_facts(u->kind)->reach : 1;
    for (int r = 1; r <= reach && u->attack > 0; r++) {
        *x = u->x + r * dir_dx(dir);
        *y = u->y + r * dir_dy(dir);
        if (!arena_in_bounds(a, *x, *y)) {
            return false;
        }
        if (hostile(a, u, *x, *y)) {
            return true;
        }
        if (a->tile[*y][*x] != TILE_FLOOR || arena_unit_at(a, *x, *y) >= 0) {
            return false; /* something in the way */
        }
    }
    return false;
}

static ArenaRefusal check_attack(const Arena *a, const Unit *u, int dir, int x, int y)
{
    if (kind_facts(u->kind)->reach > 1 && u->side != SIDE_BUGS && !spell_on(a, u->side, SPELL_SHIELD)) {
        return arena_aim(a, u, dir, &x, &y) ? REFUSE_NONE : REFUSE_NO_TARGET;
    }
    int nest = arena_nest_at(a, x, y);
    int b = arena_building_at(a, x, y);
    int o = arena_unit_at(a, x, y);
    if (u->attack == 0) {
        return REFUSE_CLASS;
    }
    if (spell_on(a, u->side, SPELL_SHIELD)) {
        return REFUSE_SPELL;
    }
    if (u->side == SIDE_BUGS && (nest < COLONIES || b >= 0)) {
        return REFUSE_NONE; /* bugs gnaw at anything */
    }
    if (arena_colony_rules(a) && ((nest < COLONIES && nest != (int)u->side) || (b >= 0 && a->buildings[b].side != u->side))) {
        return REFUSE_NONE;
    }
    if (o < 0) {
        return nest < COLONIES || b >= 0 ? REFUSE_FRIENDLY : REFUSE_NO_TARGET;
    }
    return a->units[o].side == u->side ? REFUSE_FRIENDLY : REFUSE_NONE;
}

ArenaRefusal arena_check(const Arena *a, int index, const Intent *in)
{
    const Unit *u = &a->units[index];
    if (in->kind == ACT_NONE || in->kind == ACT_STAY) {
        return REFUSE_NONE;
    }
    if (in->kind == ACT_PRESS) {
        return u->stunned > 0 ? REFUSE_STUNNED : task_check_press(a, u);
    }
    if (in->dir < 0 || in->dir >= DIR_COUNT) {
        return REFUSE_BAD_DIR;
    }
    int x = u->x + dir_dx(in->dir);
    int y = u->y + dir_dy(in->dir);
    if (!arena_in_bounds(a, x, y)) {
        return REFUSE_EDGE;
    }
    if (u->stunned > 0) {
        return REFUSE_STUNNED;
    }
    if (run_locked(a, u->side, in)) {
        return REFUSE_LOCKED;
    }
    ArenaRefusal tired = effort_check(a, u, in);
    if (tired != REFUSE_NONE) {
        return tired;
    }
    int t = a->tile[y][x];
    switch (in->kind) {
    case ACT_MOVE: return t == TILE_FLOOR ? REFUSE_NONE : t == TILE_WALL ? REFUSE_WALL : REFUSE_INTO_THING;
    case ACT_GATHER: return check_gather(a, u, t);
    case ACT_DROP: return check_drop(a, u, x, y);
    case ACT_ATTACK: return check_attack(a, u, in->dir, x, y);
    case ACT_DISARM:
    case ACT_SET_TRAP: return u->side == SIDE_BUGS ? REFUSE_CLASS : traps_check(a, u, in, x, y);
    default: return works_check(a, index, in, x, y);
    }
}

/* --- resolving ------------------------------------------------------------------ */

void arena_emit(ArenaLog *log, ArenaEvent ev)
{
    if (log->count == ARENA_MAX_EVENTS) {
        log->dropped++;
        return;
    }
    log->events[log->count++] = ev;
}

/* An event of a unit about a cell and maybe another unit. */
static void emit(ArenaLog *log, EventKind kind, const Unit *u, int other, int x, int y, int value, int line)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = u->id, .other = other, .x = x, .y = y,
                                 .value = value, .line = line, .side = u->side});
}

/* An event of the world. */
static void emit_world(ArenaLog *log, EventKind kind, int other, int x, int y, int value)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = -1, .other = other, .x = x, .y = y,
                                 .value = value, .side = SIDE_BUGS});
}

/* Where every unit wants to go this turn, and who cannot. */
typedef struct {
    int x[ARENA_MAX_UNITS];
    int y[ARENA_MAX_UNITS];
    bool moving[ARENA_MAX_UNITS];
    bool blocked[ARENA_MAX_UNITS];
} MovePlan;

static MovePlan plan_moves(const Arena *a, const Intent *acts)
{
    MovePlan p;
    memset(&p, 0, sizeof p);
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        p.moving[i] = u->alive && acts[i].kind == ACT_MOVE;
        p.x[i] = u->x + (p.moving[i] ? dir_dx(acts[i].dir) : 0);
        p.y[i] = u->y + (p.moving[i] ? dir_dy(acts[i].dir) : 0);
    }
    return p;
}

/* Several want the same cell: one goes, the one that thought least, and
 * ties rotate every turn, so one never repeats forever. */
static void block_contested(const Arena *a, const Intent *acts, MovePlan *p, ArenaLog *log)
{
    bool grouped[ARENA_MAX_UNITS] = {false};
    for (int i = 0; i < a->unit_count; i++) {
        if (!p->moving[i] || grouped[i]) {
            continue;
        }
        int group[ARENA_MAX_UNITS];
        int count = 0;
        for (int j = i; j < a->unit_count; j++) {
            if (p->moving[j] && !grouped[j] && p->x[j] == p->x[i] && p->y[j] == p->y[i]) {
                group[count++] = j;
                grouped[j] = true;
            }
        }
        thinking_order(a, group, count);
        for (int k = 1; k < count; k++) {
            int j = group[k];
            p->blocked[j] = true;
            emit(log, EV_COLLISION, &a->units[j], a->units[group[0]].id, p->x[j], p->y[j], 0, acts[j].line);
        }
    }
}

/* Nobody walks through anybody: a swap stops both. Except, in a run, two
 * rats of one colony, who make way for each other. */
static void block_swaps(const Arena *a, const Intent *acts, MovePlan *p, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        for (int j = i + 1; j < a->unit_count; j++) {
            if (!p->moving[i] || !p->moving[j] || p->blocked[i] || p->blocked[j]) {
                continue;
            }
            const Unit *ui = &a->units[i];
            const Unit *uj = &a->units[j];
            if (a->run && ui->side == uj->side) {
                continue;
            }
            if (p->x[i] == uj->x && p->y[i] == uj->y && p->x[j] == ui->x && p->y[j] == ui->y) {
                emit(log, EV_SWAP, ui, uj->id, ui->x, ui->y, 0, acts[i].line);
                emit(log, EV_SWAP, uj, ui->id, uj->x, uj->y, 0, acts[j].line);
                p->blocked[i] = p->blocked[j] = true;
            }
        }
    }
}

/* A unit that stays blocks its cell; repeat until nothing changes. */
static void block_occupied(const Arena *a, const Intent *acts, MovePlan *p, ArenaLog *log)
{
    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < a->unit_count; i++) {
            if (!p->moving[i] || p->blocked[i]) {
                continue;
            }
            int o = arena_unit_at(a, p->x[i], p->y[i]);
            if (o >= 0 && (!p->moving[o] || p->blocked[o])) {
                p->blocked[i] = true;
                changed = true;
                emit(log, EV_BLOCKED, &a->units[i], a->units[o].id, p->x[i], p->y[i], 0, acts[i].line);
            }
        }
    }
}

static void resolve_moves(Arena *a, const Intent *acts, ArenaLog *log)
{
    MovePlan p = plan_moves(a, acts);
    block_contested(a, acts, &p, log);
    block_swaps(a, acts, &p, log);
    block_occupied(a, acts, &p, log);
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!p.moving[i]) {
            continue;
        }
        ColonyStats *stats = side_is_colony(u->side) ? &a->colony[u->side].stats : NULL;
        if (p.blocked[i]) {
            u->blocked++;
            if (stats != NULL) {
                stats->blocked++;
            }
            continue;
        }
        if (stats != NULL) {
            stats->walked++;
        }
        u->x = p.x[i];
        u->y = p.y[i];
        emit(log, EV_MOVED, u, -1, u->x, u->y, 0, acts[i].line);
    }
}

static void resolve_gathering(Arena *a, Intent *acts, ArenaLog *log)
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
                emit(log, EV_CONTESTED, u, -1, x, y, 0, acts[j].line);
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
            emit(log, EV_GATHERED, u, (int)what, x, y, u->cargo, acts[j].line);
            if (u->cargo == u->cargo_max) {
                emit(log, EV_INVENTORY_FULL, u, -1, u->x, u->y, u->cargo, 0);
            }
        }
        if (a->amount[y][x] == 0) {
            a->tile[y][x] = TILE_FLOOR;
            emit_world(log, EV_DEPLETED, -1, x, y, 0);
        }
    }
}

static void spawn_bugs(Arena *a, ArenaLog *log)
{
    if (a->bug_first_turn <= 0 || a->spawn_count == 0 || a->turn < a->bug_first_turn ||
        (a->turn - a->bug_first_turn) % a->bug_every != 0 || arena_population(a, SIDE_BUGS) >= a->bug_max) {
        return;
    }
    int first = a->field.enabled ? (a->turn / a->bug_every) % a->spawn_count : (int)(arena_random(a) % (uint32_t)a->spawn_count);
    for (int k = 0; k < a->spawn_count; k++) {
        int s = (first + k) % a->spawn_count;
        Hive *h = &a->field.hive[s];
        unsigned genes = a->evolution.genes[s];
        int cost = genes & GENE(G_TWINS) ? 1 : genes & GENE(G_BROOD) ? 2 : 3;
        if (a->field.enabled && (h->biomass < cost || a->turn - h->last_spawn < 12)) continue;
        int x = a->spawn_x[s];
        int y = a->spawn_y[s];
        /* the map may have closed the hole since */
        if (a->tile[y][x] == TILE_FLOOR && arena_unit_at(a, x, y) < 0) {
            int slot = arena_add_unit(a, SIDE_BUGS, KIND_NONE, x, y);
            if (slot >= 0) {
                if (a->field.enabled) {
                    h->biomass -= cost;
                    h->last_spawn = a->turn;
                }
                emit(log, EV_SPAWNED, &a->units[slot], -1, x, y, 0, 0);
            }
            return;
        }
    }
}

/* Cancels what cannot be done, and says why. */
static void refuse_impossible(Arena *a, Intent *acts, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!u->alive) {
            acts[i].kind = ACT_NONE;
            continue;
        }
        ArenaRefusal why = arena_check(a, i, &acts[i]);
        if (why != REFUSE_NONE) {
            int x = u->x + (acts[i].dir >= 0 && acts[i].dir < DIR_COUNT ? dir_dx(acts[i].dir) : 0);
            int y = u->y + (acts[i].dir >= 0 && acts[i].dir < DIR_COUNT ? dir_dy(acts[i].dir) : 0);
            ArenaEvent *before = log->count < ARENA_MAX_EVENTS ? &log->events[log->count] : NULL;
            emit(log, EV_INVALID, u, -1, x, y, (int)why, acts[i].line);
            if (before != NULL && why == REFUSE_BAD_DIR) {
                before->other = acts[i].dir;
            }
            u->invalid++;
            if (side_is_colony(u->side)) {
                a->colony[u->side].stats.refused++;
            }
            acts[i].kind = ACT_NONE;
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
    emit(log, EV_DIED, u, -1, u->x, u->y, 0, 0);
}

/* Bites land together, from where everyone stood. A bug's bite at a nest
 * eats from the stock: see resolve_nest. */
static void resolve_bites(Arena *a, Intent *acts, bool *gnaw, ArenaLog *log)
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
            emit(log, EV_BITE, u, a->units[o].id, x, y, hit, acts[i].line);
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
        emit(log, EV_DELIVERED, u, (int)u->load, x, y, kept, act->line);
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
        emit(log, EV_GAVE, u, ally->id, x, y, amount, act->line);
    }
}

static void resolve_nest(Arena *a, const Intent *acts, const bool *gnaw, ArenaLog *log)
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

/* Reports the enemies that came into each colony's sight this turn. */
static void spot_enemies(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        for (int c = 0; c < COLONIES; c++) {
            if ((int)u->side == c || !a->colony[c].playing) {
                continue;
            }
            bool now = u->alive && a->colony[c].visible[u->y][u->x];
            if (now && !u->seen[c]) {
                if (a->field.enabled && u->side == SIDE_BUGS) {
                    arena_emit(log, (ArenaEvent){.kind = EV_SPECIES, .unit = -1, .other = a->field.bug[i].species,
                               .value = a->field.bug[i].rank, .x = u->x, .y = u->y, .side = (Side)c});
                }
                arena_emit(log, (ArenaEvent){.kind = EV_ENEMY_SEEN, .unit = -1, .other = u->id, .x = u->x, .y = u->y, .side = (Side)c});
            }
            u->seen[c] = now;
        }
    }
}

int arena_progress(const Arena *a)
{
    if (a->goal_kind == GOAL_DEFEAT) {
        return a->defeated;
    }
    if (a->goal_kind == GOAL_REACH) {
        int u = arena_unit_at(a, a->target_x, a->target_y);
        return u >= 0 && a->units[u].side == SIDE_COLONY ? 1 : 0;
    }
    if (a->goal_kind == GOAL_FORTIFY) {
        int i = arena_building_at(a, a->target_x, a->target_y);
        if (i < 0) return 1;
        const Building *b = &a->buildings[i];
        if (b->side != SIDE_COLONY || b->kind != BUILD_TOWER) return 0;
        int hp = arena_integrity(a, b);
        return b->work ? 1 : 2 + (hp >= 100) + (hp > 100);
    }
    if (a->goal_kind == GOAL_GUARD) {
        return (a->units[0].alive && a->units[0].item == ITEM_BAG) +
               (arena_trap_seen(a, SIDE_COLONY, a->target_x, a->target_y) == -TRAP_GLUE);
    }
    if (a->goal_kind == GOAL_RECOVER) {
        return a->colony[SIDE_COLONY].stats.hauled[MAT_BYTES];
    }
    if (a->goal_kind == GOAL_SUPPLY) {
        int hauled = a->colony[SIDE_COLONY].stats.hauled[MAT_BYTES];
        return (hauled < 3 ? hauled : 3) + (arena_population(a, SIDE_COLONY) >= 2);
    }
    return a->goal_kind == GOAL_RIVAL ? arena_score(a, SIDE_COLONY) : a->colony[SIDE_COLONY].stored;
}

static void decide_outcome(Arena *a, ArenaLog *log)
{
    if (a->goal_kind == GOAL_RIVAL) {
        a->outcome = victory_judge(a, log);
    } else if (arena_progress(a) >= a->goal) {
        a->outcome = OUTCOME_WON;
    } else if (arena_colony_alive(a) == 0) {
        a->outcome = OUTCOME_LOST_COLONY;
    } else if (a->turn >= a->max_turns) {
        a->outcome = OUTCOME_LOST_TIME;
    }
    if (a->outcome != OUTCOME_RUNNING) {
        emit_world(log, EV_OUTCOME, -1, 0, 0, (int)a->outcome);
    }
}

/* Whoever was stopped is a turn nearer to going on. */
static void recover(Arena *a)
{
    for (int i = 0; i < a->unit_count; i++) {
        a->units[i].stunned -= a->units[i].stunned > 0;
    }
}

void arena_resolve(Arena *a, const Intent intents[ARENA_MAX_UNITS], ArenaLog *log)
{
    TurnInput in;
    memset(&in, 0, sizeof in);
    memcpy(in.intents, intents, sizeof in.intents);
    arena_resolve_turn(a, &in, log);
}

void arena_resolve_turn(Arena *a, const TurnInput *in, ArenaLog *log)
{
    log->count = 0;
    log->dropped = 0;
    if (a->outcome != OUTCOME_RUNNING) {
        return;
    }
    for (int c = 0; c < COLONIES; c++) {
        run_pick(a, (Side)c, in->pick[c]); /* unless it was taken already */
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && side_is_colony(u->side)) {
            FieldStats *f = &a->field.side[u->side];
            f->active++;
            f->worn += u->item != ITEM_NONE;
        }
    }
    a->turn++;
    Intent acts[ARENA_MAX_UNITS];
    bool gnaw[ARENA_MAX_UNITS] = {false};
    bool battle = arena_colony_rules(a);
    memcpy(acts, in->intents, sizeof acts);
    ColonyOrder orders[COLONIES];
    memcpy(orders, in->orders, sizeof orders);

    thinking_begin(a, in);
    refuse_impossible(a, acts, log);
    WorkTarget targets[ARENA_MAX_UNITS];
    if (battle && a->field.enabled >= 3) works_prepare(a, acts, targets);
    if (battle) {
        effort_spend(a, acts);
    }
    recover(a);
    gear_take(a, in, log);
    if (a->faults) {
        faults_apply(a, in, log);
    }
    resolve_bites(a, acts, gnaw, log);
    int from_x[ARENA_MAX_UNITS];
    int from_y[ARENA_MAX_UNITS];
    for (int i = 0; i < a->unit_count; i++) {
        from_x[i] = a->units[i].x;
        from_y[i] = a->units[i].y;
    }
    resolve_moves(a, acts, log);
    traps_spring(a, from_x, from_y, log);
    traps_act(a, acts, log);
    resolve_gathering(a, acts, log);
    resolve_nest(a, acts, gnaw, log);
    if (battle) {
        if (in->stumbled > 0) {
            arena_emit(log, (ArenaEvent){.kind = EV_STUMBLED, .unit = -1, .other = -1, .x = -1, .y = -1, .value = in->stumbled, .side = SIDE_RIVAL});
        }
        run_screen(a, orders, log);
        works_resolve(a, acts, targets, log);
        for (int c = 0; c < COLONIES; c++) {
            a->colony[c].held = orders[c].held;
        }
        vocations_orders(a, orders, log);
        works_economy(a, log);
        works_orders(a, orders, log);
        crafts_orders(a, orders, log);
        spells_orders(a, orders, log);
        spells_pass(a);
        if (a->run) {
            task_resolve(a, acts, log);
        }
        thinking_heat(a, log);
    }
    /* A scenario may ask for rounds without the colony rules (a lesson):
     * it does nothing when the arena has none. */
    rounds_advance(a, log);
    if (a->faults) {
        faults_spread(a, log);
    }
    traps_tick(a, log);
    if (a->field.enabled) ecology_tick(a, log);
    spawn_bugs(a, log);
    arena_update_vision(a);
    gear_spot(a, log);
    traps_spot(a, log);
    spot_enemies(a, log);
    for (int i = 0; i < log->count; i++) {
        const ArenaEvent *e = &log->events[i];
        if (!side_is_colony(e->side)) continue;
        FieldStats *f = &a->field.side[e->side];
        if (e->kind == EV_STRUCK || e->kind == EV_BITE || e->kind == EV_SHOT) f->damage += e->value;
        f->placed += e->kind == EV_TRAP_SET;
        f->disarmed += e->kind == EV_DISARMED;
        f->caught += e->kind == EV_SPRUNG;
        f->failures += e->kind == EV_INVALID || e->kind == EV_COLLISION || e->kind == EV_BLOCKED ||
                       e->kind == EV_SWAP || e->kind == EV_CONTESTED;
    }
    decide_outcome(a, log);
}

/* FNV-1a over every field that matters for the rules. */
static uint32_t fnv(uint32_t h, const void *data, size_t n)
{
    const uint8_t *p = data;
    for (size_t i = 0; i < n; i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

uint32_t arena_hash(const Arena *a)
{
    uint32_t h = 2166136261u;
    h = fnv(h, &a->turn, sizeof a->turn);
    for (int c = 0; c < COLONIES; c++) {
        const Colony *o = &a->colony[c];
        int fields[] = {o->stored, o->nest_hp, o->debt, o->tech[0], o->tech[1], o->tech[2], o->tech[3],
                        o->charge, (int)o->spell, o->spell_left, o->goods[0], o->goods[1], o->goods[2],
                        (int)o->job.item, o->job.work, (int)o->vocation, o->held, o->monument, (int)o->stats.mastered,
                        (int)o->run.modules, o->run.seals, o->run.solved, o->run.slips, o->run.offer[0]};
        h = fnv(h, fields, sizeof fields);
        h = fnv(h, o->run.lit, sizeof o->run.lit);
    }
    h = fnv(h, &a->luck, sizeof a->luck);
    int round[] = {a->round, (int)a->now, (int)a->next, (int)a->on_sale};
    h = fnv(h, round, sizeof round);
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        int fields[] = {(int)b->kind, (int)b->side, b->x, b->y, b->hp, b->level, b->work};
        h = fnv(h, fields, sizeof fields);
    }
    h = fnv(h, &a->rng, sizeof a->rng);
    h = fnv(h, a->tile, sizeof a->tile);
    h = fnv(h, a->amount, sizeof a->amount);
    h = fnv(h, &a->find_luck, sizeof a->find_luck);
    for (int i = 0; i < a->find_count; i++) {
        const Find *f = &a->finds[i];
        int fields[] = {(int)f->item, f->quality, f->x, f->y, f->gone, f->known[SIDE_COLONY], f->known[SIDE_RIVAL]};
        h = fnv(h, fields, sizeof fields);
    }
    h = fnv(h, &a->trap_luck, sizeof a->trap_luck);
    for (int i = 0; i < a->trap_count; i++) {
        const Trap *t = &a->traps[i];
        int fields[] = {(int)t->kind, t->x, t->y, t->owner, t->uses, t->fade, (int)t->rotted, t->gone, t->known[SIDE_COLONY], t->known[SIDE_RIVAL]};
        h = fnv(h, fields, sizeof fields);
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        int fields[] = {u->id, u->alive, u->x, u->y, u->hp, u->cargo, (int)u->side, (int)u->kind, u->stunned, u->heat,
                        (int)u->load, u->breath, (int)u->item, u->quality, u->jammed};
        h = fnv(h, fields, sizeof fields);
    }
    if (a->field.enabled) {
        h = fnv(h, &a->field, sizeof a->field);
        if (a->field.enabled >= 2) h = fnv(h, &a->evolution, sizeof a->evolution);
        if (a->w == 32 && a->spawn_count > 2) {
            h = fnv(h, a->spawn_x, sizeof a->spawn_x);
            h = fnv(h, a->spawn_y, sizeof a->spawn_y);
        }
    }
    return h;
}

unsigned arena_log_triggers(const Arena *a, const ArenaLog *log)
{
    unsigned flags = 0;
    for (int i = 0; i < log->count; i++) {
        const ArenaEvent *ev = &log->events[i];
        const Unit *o = arena_unit_by_id(a, ev->other);
        bool ours = ev->side == SIDE_COLONY;
        switch (ev->kind) {
        case EV_BITE:
        case EV_SHOT:
            if (o != NULL && o->side == SIDE_COLONY) {
                flags |= STOP_DAMAGE;
            }
            break;
        case EV_ENEMY_SEEN: if (ours) flags |= STOP_ENEMY; break;
        case EV_INVALID:
        case EV_ORDER_REFUSED: if (ours) flags |= STOP_REFUSED; break;
        case EV_SCRIPT_ERROR: if (ours) flags |= STOP_ERROR; break;
        case EV_DEPLETED: if (a->colony[SIDE_COLONY].visible[ev->y][ev->x]) flags |= STOP_DEPLETED; break;
        case EV_DELIVERED: if (ours) flags |= STOP_DELIVERED; break;
        case EV_OUTCOME: flags |= STOP_END; break;
        case EV_ROUND: flags |= STOP_ROUND; break;
        case EV_SLIP: if (ours) flags |= STOP_SLIP; break;
        case EV_SOLVED: if (ours) flags |= STOP_SOLVED; break;
        default: break;
        }
    }
    return flags;
}
