#include "arena/arena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/i18n.h"

enum {
    RAT_HP = 5,
    RAT_CARGO = 3,
    RAT_ATTACK = 1,
    BUG_HP = 3,
    BUG_ATTACK = 1,
    BUG_SENSE = 5,  /* a bug goes for a rat this close, otherwise for the nest */
};

/* xorshift32: small, fast and the same on every platform */
static uint32_t rng_next(Arena *a)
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

int arena_colony_alive(const Arena *a)
{
    int n = 0;
    for (int i = 0; i < a->unit_count; i++) {
        n += a->units[i].alive && a->units[i].side == SIDE_COLONY;
    }
    return n;
}

static int bugs_alive(const Arena *a)
{
    int n = 0;
    for (int i = 0; i < a->unit_count; i++) {
        n += a->units[i].alive && a->units[i].side == SIDE_BUGS;
    }
    return n;
}

/* A new unit; a fallen bug's slot is reused, a rat's never is (its
 * record stays for the diagnostics). */
static int add_unit(Arena *a, Side side, int x, int y)
{
    int slot = -1;
    if (side == SIDE_BUGS) {
        for (int i = 0; i < a->unit_count; i++) {
            if (!a->units[i].alive && a->units[i].side == SIDE_BUGS) {
                slot = i;
                break;
            }
        }
    }
    if (slot < 0) {
        if (a->unit_count == ARENA_MAX_UNITS) {
            return -1;
        }
        slot = a->unit_count++;
    }
    Unit *u = &a->units[slot];
    memset(u, 0, sizeof *u);
    u->id = a->next_id++;
    u->side = side;
    u->alive = true;
    u->x = x;
    u->y = y;
    u->max_hp = u->hp = side == SIDE_COLONY ? RAT_HP : BUG_HP;
    u->cargo_max = side == SIDE_COLONY ? RAT_CARGO : 0;
    u->attack = side == SIDE_COLONY ? RAT_ATTACK : BUG_ATTACK;
    return slot;
}

static void update_vision(Arena *a)
{
    memset(a->visible, 0, sizeof a->visible);
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (!u->alive || u->side != SIDE_COLONY) {
            continue;
        }
        for (int dy = -ARENA_VISION; dy <= ARENA_VISION; dy++) {
            for (int dx = -ARENA_VISION; dx <= ARENA_VISION; dx++) {
                int x = u->x + dx;
                int y = u->y + dy;
                if (abs(dx) + abs(dy) <= ARENA_VISION && arena_in_bounds(a, x, y)) {
                    a->visible[y][x] = true;
                    a->known[y][x] = true;
                    a->seen[y][x] = a->tile[y][x];
                }
            }
        }
    }
    /* the colony always knows its own nest */
    a->known[a->nest_y][a->nest_x] = true;
    a->seen[a->nest_y][a->nest_x] = TILE_NEST;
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
        a->nest_x = x;
        a->nest_y = y;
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
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            if (sc->rows[y][x] == mark && add_unit(a, side, x, y) < 0) {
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
    memset(a->seen, TILE_UNKNOWN, sizeof a->seen);
    a->nest_x = a->target_x = a->target_y = -1;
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
    if (a->nest_x < 0) {
        return false;
    }
    if (!place_units(a, sc, 'r', SIDE_COLONY) || !place_units(a, sc, 'B', SIDE_BUGS)) {
        return false;
    }
    a->goal_kind = sc->goal_kind;
    a->goal = sc->goal_kind == GOAL_REACH ? 1 : sc->goal;
    a->max_turns = sc->max_turns;
    a->bug_first_turn = sc->bug_first_turn;
    a->bug_every = sc->bug_every > 0 ? sc->bug_every : 1;
    a->bug_max = sc->bug_max;
    a->seed = seed;
    a->rng = seed != 0 ? seed : 0x9E3779B9u;
    a->outcome = OUTCOME_RUNNING;
    update_vision(a);
    return true;
}

/* --- checking ------------------------------------------------------------------ */

ArenaRefusal arena_check(const Arena *a, int index, const Intent *in)
{
    const Unit *u = &a->units[index];
    if (in->kind == ACT_NONE) {
        return REFUSE_NONE;
    }
    if (in->dir < 0 || in->dir >= DIR_COUNT) {
        return REFUSE_BAD_DIR;
    }
    int x = u->x + dir_dx(in->dir);
    int y = u->y + dir_dy(in->dir);
    if (!arena_in_bounds(a, x, y)) {
        return REFUSE_EDGE;
    }
    int t = a->tile[y][x];
    switch (in->kind) {
    case ACT_MOVE:
        if (t == TILE_WALL) {
            return REFUSE_WALL;
        }
        if (t != TILE_FLOOR) {
            return REFUSE_INTO_THING;
        }
        return REFUSE_NONE;
    case ACT_GATHER:
        if (t != TILE_CRUMBS) {
            return REFUSE_NOT_DEPOSIT;
        }
        if (u->cargo >= u->cargo_max) {
            return REFUSE_CARGO_FULL;
        }
        return REFUSE_NONE;
    case ACT_DROP:
        if (t != TILE_NEST) {
            return REFUSE_NOT_NEST;
        }
        if (u->cargo == 0) {
            return REFUSE_CARGO_EMPTY;
        }
        return REFUSE_NONE;
    case ACT_ATTACK: {
        if (u->side == SIDE_BUGS && t == TILE_NEST) {
            return REFUSE_NONE; /* bugs gnaw at the nest */
        }
        int other = arena_unit_at(a, x, y);
        if (other < 0) {
            return REFUSE_NO_TARGET;
        }
        if (a->units[other].side == u->side) {
            return REFUSE_FRIENDLY;
        }
        return REFUSE_NONE;
    }
    default:
        return REFUSE_NONE;
    }
}

/* --- the bugs' instinct ----------------------------------------------------- */

static bool walkable(const Arena *a, int x, int y)
{
    return arena_in_bounds(a, x, y) && a->tile[y][x] == TILE_FLOOR;
}

static int step_toward(const Arena *a, const Unit *u, int tx, int ty)
{
    int dx = tx - u->x;
    int dy = ty - u->y;
    int horizontal = dx > 0 ? DIR_EAST : DIR_WEST;
    int vertical = dy > 0 ? DIR_SOUTH : DIR_NORTH;
    int first = abs(dx) >= abs(dy) ? horizontal : vertical;
    int second = first == horizontal ? vertical : horizontal;
    if ((first == horizontal ? dx : dy) != 0 &&
        walkable(a, u->x + dir_dx(first), u->y + dir_dy(first))) {
        return first;
    }
    if ((second == horizontal ? dx : dy) != 0 &&
        walkable(a, u->x + dir_dx(second), u->y + dir_dy(second))) {
        return second;
    }
    return -1;
}

void arena_bug_intents(const Arena *a, Intent intents[ARENA_MAX_UNITS])
{
    Arena scratch = *a;  /* the random detours must not change the real state */
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (!u->alive || u->side != SIDE_BUGS) {
            continue;
        }
        Intent *in = &intents[i];
        memset(in, 0, sizeof *in);
        if ((a->turn + u->id) % 2 != 0) {
            continue;  /* bugs are slow: they act every other turn */
        }
        /* bite whatever is next to it: a rat first, then the nest */
        for (int d = 0; d < DIR_COUNT && in->kind == ACT_NONE; d++) {
            int o = arena_unit_at(a, u->x + dir_dx(d), u->y + dir_dy(d));
            if (o >= 0 && a->units[o].side == SIDE_COLONY) {
                in->kind = ACT_ATTACK;
                in->dir = d;
            }
        }
        for (int d = 0; d < DIR_COUNT && in->kind == ACT_NONE; d++) {
            int x = u->x + dir_dx(d);
            int y = u->y + dir_dy(d);
            if (arena_in_bounds(a, x, y) && a->tile[y][x] == TILE_NEST) {
                in->kind = ACT_ATTACK;
                in->dir = d;
            }
        }
        if (in->kind != ACT_NONE) {
            continue;
        }
        int tx = a->nest_x;
        int ty = a->nest_y;
        int best = BUG_SENSE + 1;
        for (int k = 0; k < a->unit_count; k++) {
            const Unit *r = &a->units[k];
            int dist = abs(r->x - u->x) + abs(r->y - u->y);
            if (r->alive && r->side == SIDE_COLONY && dist < best) {
                best = dist;
                tx = r->x;
                ty = r->y;
            }
        }
        int d = step_toward(a, u, tx, ty);
        if (d < 0) {
            d = (int)(rng_next(&scratch) % DIR_COUNT);  /* stuck: wander */
            if (!walkable(a, u->x + dir_dx(d), u->y + dir_dy(d))) {
                continue;
            }
        }
        in->kind = ACT_MOVE;
        in->dir = d;
    }
}

/* --- resolving ------------------------------------------------------------------ */

static void emit(ArenaLog *log, EventKind kind, int unit, int other, int x, int y, int value, int line)
{
    if (log->count == ARENA_MAX_EVENTS) {
        log->dropped++;
        return;
    }
    ArenaEvent *e = &log->events[log->count++];
    e->kind = kind;
    e->unit = unit;
    e->other = other;
    e->x = x;
    e->y = y;
    e->value = value;
    e->line = line;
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

/* Several want the same cell: one goes, chosen by a priority that rotates
 * every turn, so a tie never repeats forever. */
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
        int winner = group[a->turn % count];
        for (int k = 0; k < count; k++) {
            int j = group[k];
            if (j != winner) {
                p->blocked[j] = true;
                emit(log, EV_COLLISION, a->units[j].id, a->units[winner].id, p->x[j], p->y[j], 0, acts[j].line);
            }
        }
    }
}

/* Nobody walks through anybody: a swap stops both. */
static void block_swaps(const Arena *a, const Intent *acts, MovePlan *p, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        for (int j = i + 1; j < a->unit_count; j++) {
            if (!p->moving[i] || !p->moving[j] || p->blocked[i] || p->blocked[j]) {
                continue;
            }
            const Unit *ui = &a->units[i];
            const Unit *uj = &a->units[j];
            if (p->x[i] == uj->x && p->y[i] == uj->y && p->x[j] == ui->x && p->y[j] == ui->y) {
                emit(log, EV_SWAP, ui->id, uj->id, ui->x, ui->y, 0, acts[i].line);
                emit(log, EV_SWAP, uj->id, ui->id, uj->x, uj->y, 0, acts[j].line);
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
                emit(log, EV_BLOCKED, a->units[i].id, a->units[o].id, p->x[i], p->y[i], 0, acts[i].line);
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
        if (p.blocked[i]) {
            u->blocked++;
            continue;
        }
        u->x = p.x[i];
        u->y = p.y[i];
        emit(log, EV_MOVED, u->id, -1, u->x, u->y, 0, acts[i].line);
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
        int start = a->turn % count;
        for (int k = 0; k < count; k++) {
            int j = who[(start + k) % count];
            Unit *u = &a->units[j];
            if (a->amount[y][x] == 0) {
                emit(log, EV_CONTESTED, u->id, -1, x, y, 0, acts[j].line);
                continue;
            }
            a->amount[y][x]--;
            u->cargo++;
            u->gathered++;
            emit(log, EV_GATHERED, u->id, -1, x, y, u->cargo, acts[j].line);
            if (u->cargo == u->cargo_max) {
                emit(log, EV_INVENTORY_FULL, u->id, -1, u->x, u->y, u->cargo, 0);
            }
        }
        if (a->amount[y][x] == 0) {
            a->tile[y][x] = TILE_FLOOR;
            emit(log, EV_DEPLETED, -1, -1, x, y, 0, 0);
        }
    }
}

static void spawn_bugs(Arena *a, ArenaLog *log)
{
    if (a->bug_first_turn <= 0 || a->spawn_count == 0 || a->turn < a->bug_first_turn ||
        (a->turn - a->bug_first_turn) % a->bug_every != 0 || bugs_alive(a) >= a->bug_max) {
        return;
    }
    int first = (int)(rng_next(a) % (uint32_t)a->spawn_count);
    for (int k = 0; k < a->spawn_count; k++) {
        int s = (first + k) % a->spawn_count;
        int x = a->spawn_x[s];
        int y = a->spawn_y[s];
        if (arena_unit_at(a, x, y) < 0) {
            int slot = add_unit(a, SIDE_BUGS, x, y);
            if (slot >= 0) {
                emit(log, EV_SPAWNED, a->units[slot].id, -1, x, y, 0, 0);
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
            emit(log, EV_INVALID, u->id, -1, x, y, (int)why, acts[i].line);
            if (before != NULL && why == REFUSE_BAD_DIR) {
                before->other = acts[i].dir;
            }
            u->invalid++;
            acts[i].kind = ACT_NONE;
        }
    }
}

static void hurt(Arena *a, const int *damage, Intent *acts, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (damage[i] == 0) {
            continue;
        }
        u->hp -= damage[i];
        u->damage_taken += damage[i];
        if (u->hp <= 0) {
            u->hp = 0;
            u->alive = false;
            u->cargo = 0;  /* what it carried is lost */
            acts[i].kind = ACT_NONE;
            a->defeated += u->side == SIDE_BUGS;
            emit(log, EV_DIED, u->id, -1, u->x, u->y, 0, 0);
        }
    }
}

/* Bites land together, from where everyone stood. A bite at an empty
 * cell gnaws the nest, if it is there: see resolve_nest. */
static void resolve_bites(Arena *a, Intent *acts, bool *gnaw, ArenaLog *log)
{
    int damage[ARENA_MAX_UNITS] = {0};
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (acts[i].kind != ACT_ATTACK) {
            continue;
        }
        int x = u->x + dir_dx(acts[i].dir);
        int y = u->y + dir_dy(acts[i].dir);
        int o = arena_unit_at(a, x, y);
        if (o >= 0) {
            damage[o] += u->attack;
            emit(log, EV_BITE, u->id, a->units[o].id, x, y, u->attack, acts[i].line);
        } else {
            gnaw[i] = true;
        }
    }
    hurt(a, damage, acts, log);
}

static void resolve_nest(Arena *a, const Intent *acts, const bool *gnaw, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->alive && acts[i].kind == ACT_DROP) {
            int amount = u->cargo;
            a->stored += amount;
            u->delivered += amount;
            u->cargo = 0;
            emit(log, EV_DELIVERED, u->id, -1, a->nest_x, a->nest_y, amount, acts[i].line);
        }
        if (u->alive && gnaw[i] && a->stored > 0) {
            a->stored--;
            a->eaten++;
            emit(log, EV_EATEN, u->id, -1, a->nest_x, a->nest_y, 1, 0);
        }
    }
}

/* Reports the bugs that came into sight this turn. */
static void spot_enemies(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->side != SIDE_BUGS) {
            continue;
        }
        bool now = u->alive && a->visible[u->y][u->x];
        if (now && !u->seen) {
            emit(log, EV_ENEMY_SEEN, -1, u->id, u->x, u->y, 0, 0);
        }
        u->seen = now;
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
    return a->stored;
}

static void decide_outcome(Arena *a, ArenaLog *log)
{
    if (arena_progress(a) >= a->goal) {
        a->outcome = OUTCOME_WON;
    } else if (arena_colony_alive(a) == 0) {
        a->outcome = OUTCOME_LOST_COLONY;
    } else if (a->turn >= a->max_turns) {
        a->outcome = OUTCOME_LOST_TIME;
    }
    if (a->outcome != OUTCOME_RUNNING) {
        emit(log, EV_OUTCOME, -1, -1, 0, 0, (int)a->outcome, 0);
    }
}

void arena_resolve(Arena *a, const Intent intents[ARENA_MAX_UNITS], ArenaLog *log)
{
    log->count = 0;
    log->dropped = 0;
    if (a->outcome != OUTCOME_RUNNING) {
        return;
    }
    a->turn++;
    Intent acts[ARENA_MAX_UNITS];
    bool gnaw[ARENA_MAX_UNITS] = {false};
    memcpy(acts, intents, sizeof acts);

    refuse_impossible(a, acts, log);
    resolve_bites(a, acts, gnaw, log);
    resolve_moves(a, acts, log);
    resolve_gathering(a, acts, log);
    resolve_nest(a, acts, gnaw, log);
    spawn_bugs(a, log);
    update_vision(a);
    spot_enemies(a, log);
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
    h = fnv(h, &a->stored, sizeof a->stored);
    h = fnv(h, &a->rng, sizeof a->rng);
    h = fnv(h, a->tile, sizeof a->tile);
    h = fnv(h, a->amount, sizeof a->amount);
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        int fields[] = {u->id, u->alive, u->x, u->y, u->hp, u->cargo, (int)u->side};
        h = fnv(h, fields, sizeof fields);
        h = fnv(h, u->memory, sizeof u->memory);
    }
    return h;
}

/* --- words ------------------------------------------------------------------- */

static void unit_name(const Arena *a, int id, char *out, size_t size)
{
    const Unit *u = arena_unit_by_id(a, id);
    if (u == NULL) {
        snprintf(out, size, "?");
        return;
    }
    snprintf(out, size, tr(u->side == SIDE_COLONY ? S_UNIT_RAT : S_UNIT_BUG), u->id);
}

void arena_refusal_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size)
{
    const Unit *u = arena_unit_by_id(a, ev->unit);
    int cargo = u != NULL ? u->cargo : 0;
    int cargo_max = u != NULL ? u->cargo_max : 0;
    switch ((ArenaRefusal)ev->value) {
    case REFUSE_BAD_DIR: snprintf(out, size, tr(S_REF_BAD_DIR), ev->other); break;
    case REFUSE_WALL: snprintf(out, size, tr(S_REF_WALL), ev->x, ev->y); break;
    case REFUSE_EDGE: snprintf(out, size, tr(S_REF_EDGE), ev->x, ev->y); break;
    case REFUSE_NOT_DEPOSIT: snprintf(out, size, tr(S_REF_NOT_DEPOSIT), ev->x, ev->y); break;
    case REFUSE_CARGO_FULL: snprintf(out, size, tr(S_REF_CARGO_FULL), cargo, cargo_max); break;
    case REFUSE_NOT_NEST: snprintf(out, size, tr(S_REF_NOT_NEST), ev->x, ev->y); break;
    case REFUSE_CARGO_EMPTY: snprintf(out, size, "%s", tr(S_REF_CARGO_EMPTY)); break;
    case REFUSE_NO_TARGET: snprintf(out, size, tr(S_REF_NO_TARGET), ev->x, ev->y); break;
    case REFUSE_FRIENDLY: snprintf(out, size, "%s", tr(S_REF_FRIENDLY)); break;
    case REFUSE_INTO_THING: snprintf(out, size, tr(S_REF_INTO_THING), ev->x, ev->y); break;
    default: snprintf(out, size, "?"); break;
    }
}

void arena_event_text(const Arena *a, const ArenaEvent *ev, char *out, size_t size)
{
    char who[32];
    char other[32];
    char why[160];
    unit_name(a, ev->unit, who, sizeof who);
    unit_name(a, ev->other, other, sizeof other);
    const Unit *u = arena_unit_by_id(a, ev->unit);
    switch (ev->kind) {
    case EV_MOVED: snprintf(out, size, tr(S_EV_MOVED), who, ev->x, ev->y); break;
    case EV_INVALID:
        arena_refusal_text(a, ev, why, sizeof why);
        snprintf(out, size, tr(S_EV_INVALID), who, ev->line, why);
        break;
    case EV_COLLISION: snprintf(out, size, tr(S_EV_COLLISION), who, other, ev->x, ev->y); break;
    case EV_BLOCKED: snprintf(out, size, tr(S_EV_BLOCKED), who, other, ev->x, ev->y); break;
    case EV_SWAP: snprintf(out, size, tr(S_EV_SWAP), who, other); break;
    case EV_GATHERED: snprintf(out, size, tr(S_EV_GATHERED), who, ev->x, ev->y, ev->value); break;
    case EV_CONTESTED: snprintf(out, size, tr(S_EV_CONTESTED), who, ev->x, ev->y); break;
    case EV_DEPLETED: snprintf(out, size, tr(S_EV_DEPLETED), ev->x, ev->y); break;
    case EV_INVENTORY_FULL: snprintf(out, size, tr(S_EV_FULL), who, ev->value, u != NULL ? u->cargo_max : 0); break;
    case EV_DELIVERED: snprintf(out, size, tr(S_EV_DELIVERED), who, ev->value); break;
    case EV_BITE: snprintf(out, size, tr(S_EV_BITE), who, other, ev->value); break;
    case EV_DIED: snprintf(out, size, tr(S_EV_DIED), who, ev->x, ev->y); break;
    case EV_EATEN: snprintf(out, size, tr(S_EV_EATEN), who, ev->value); break;
    case EV_SPAWNED: snprintf(out, size, tr(S_EV_SPAWNED), ev->x, ev->y); break;
    case EV_ENEMY_SEEN: snprintf(out, size, tr(S_EV_SEEN), other, ev->x, ev->y); break;
    case EV_SCRIPT_ERROR: snprintf(out, size, tr(S_EV_SCRIPT), who, ev->line); break;
    case EV_OUTCOME:
        if (ev->value == OUTCOME_WON) {
            static const StrId won[] = {S_EV_WON, S_EV_WON_REACH, S_EV_WON_DEFEAT}; /* like GoalKind */
            snprintf(out, size, "%s", tr(won[a->goal_kind]));
        } else if (ev->value == OUTCOME_LOST_TIME) {
            snprintf(out, size, tr(S_EV_LOST_TIME), arena_progress(a), a->goal);
        } else {
            snprintf(out, size, "%s", tr(S_EV_LOST_COLONY));
        }
        break;
    default:
        snprintf(out, size, "?");
        break;
    }
}

unsigned arena_log_triggers(const Arena *a, const ArenaLog *log)
{
    unsigned flags = 0;
    for (int i = 0; i < log->count; i++) {
        const ArenaEvent *ev = &log->events[i];
        const Unit *u = arena_unit_by_id(a, ev->unit);
        const Unit *o = arena_unit_by_id(a, ev->other);
        bool colony = u != NULL && u->side == SIDE_COLONY;
        switch (ev->kind) {
        case EV_BITE:
            if (o != NULL && o->side == SIDE_COLONY) {
                flags |= STOP_DAMAGE;
            }
            break;
        case EV_ENEMY_SEEN: flags |= STOP_ENEMY; break;
        case EV_INVALID: if (colony) flags |= STOP_REFUSED; break;
        case EV_SCRIPT_ERROR: flags |= STOP_ERROR; break;
        case EV_DEPLETED: flags |= STOP_DEPLETED; break;
        case EV_DELIVERED: flags |= STOP_DELIVERED; break;
        case EV_OUTCOME: flags |= STOP_END; break;
        default: break;
        }
    }
    return flags;
}
