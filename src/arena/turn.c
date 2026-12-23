/* A turn resolved: every unit acts at once, one step at a time. */
#include <string.h>

#include "arena/rules.h"
#include "arena/turn.h"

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
void turn_emit(ArenaLog *log, EventKind kind, const Unit *u, int other, int x, int y, int value, int line)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = u->id, .other = other, .x = x, .y = y,
                                 .value = value, .line = line, .side = u->side});
}

/* An event of the world. */
void turn_emit_world(ArenaLog *log, EventKind kind, int other, int x, int y, int value)
{
    arena_emit(log, (ArenaEvent){.kind = kind, .unit = -1, .other = other, .x = x, .y = y,
                                 .value = value, .side = SIDE_BUGS});
}

static void turn_spawn_bugs(Arena *a, ArenaLog *log)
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
                turn_emit(log, EV_SPAWNED, &a->units[slot], -1, x, y, 0, 0);
            }
            return;
        }
    }
}

/* Cancels what cannot be done, and says why. */
static void turn_refuse(Arena *a, Intent *acts, ArenaLog *log)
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
            turn_emit(log, EV_INVALID, u, -1, x, y, (int)why, acts[i].line);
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

/* Reports the enemies that came into each colony's sight this turn. */
static void turn_spot_enemies(Arena *a, ArenaLog *log)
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

static void turn_outcome(Arena *a, ArenaLog *log)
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
        turn_emit_world(log, EV_OUTCOME, -1, 0, 0, (int)a->outcome);
    }
}

/* Whoever was stopped is a turn nearer to going on. */
static void turn_recover(Arena *a)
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

/* Who is on the map when the turn begins, for the field report. */
static void count_active(Arena *a)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && side_is_colony(u->side)) {
            FieldStats *f = &a->field.side[u->side];
            f->active++;
            f->worn += u->item != ITEM_NONE;
        }
    }
}

/* What the turn did, for the field report. */
static void count_events(Arena *a, const ArenaLog *log)
{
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
}

/* Traps spring under who arrived, so they need to know who moved. */
static void walk(Arena *a, const Intent *acts, ArenaLog *log)
{
    int from_x[ARENA_MAX_UNITS];
    int from_y[ARENA_MAX_UNITS];
    for (int i = 0; i < a->unit_count; i++) {
        from_x[i] = a->units[i].x;
        from_y[i] = a->units[i].y;
    }
    turn_moves(a, acts, log);
    traps_spring(a, from_x, from_y, log);
}

/* The rules of a battle: works, and what each colony ordered. */
static void run_colonies(Arena *a, const TurnInput *in, const Intent *acts, const WorkTarget *targets, ArenaLog *log)
{
    ColonyOrder orders[COLONIES];
    memcpy(orders, in->orders, sizeof orders);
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
    count_active(a);
    a->turn++;
    Intent acts[ARENA_MAX_UNITS];
    bool gnaw[ARENA_MAX_UNITS] = {false};
    bool battle = arena_colony_rules(a);
    memcpy(acts, in->intents, sizeof acts);

    thinking_begin(a, in);
    turn_refuse(a, acts, log);
    WorkTarget targets[ARENA_MAX_UNITS];
    if (battle && a->field.enabled >= 3) works_prepare(a, acts, targets);
    if (battle) {
        effort_spend(a, acts);
    }
    turn_recover(a);
    gear_take(a, in, log);
    if (a->faults) {
        faults_apply(a, in, log);
    }
    turn_bites(a, acts, gnaw, log);
    walk(a, acts, log);
    traps_act(a, acts, log);
    turn_gathering(a, acts, log);
    turn_nest(a, acts, gnaw, log);
    if (battle) {
        run_colonies(a, in, acts, targets, log);
    }
    /* A scenario may ask for rounds without the colony rules (a lesson):
     * it does nothing when the arena has none. */
    rounds_advance(a, log);
    if (a->faults) {
        faults_spread(a, log);
    }
    traps_tick(a, log);
    if (a->field.enabled) ecology_tick(a, log);
    turn_spawn_bugs(a, log);
    arena_update_vision(a);
    gear_spot(a, log);
    traps_spot(a, log);
    turn_spot_enemies(a, log);
    count_events(a, log);
    turn_outcome(a, log);
}
