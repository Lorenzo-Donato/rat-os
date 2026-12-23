/* Disarming and setting traps, and what a unit senses of them. */
#include <stdlib.h>

#include "arena/rules.h"
#include "arena/traps_parts.h"

static void refuse(Arena *a, Unit *u, int x, int y, ArenaRefusal why, int line, ArenaLog *log);

/* --- disarming and setting ------------------------------------------------------------ */

ArenaRefusal traps_check(const Arena *a, const Unit *u, const Intent *in, int x, int y)
{
    if (in->kind == ACT_DISARM) {
        return arena_trap_at(a, x, y) >= 0 && arena_trap_seen(a, u->side, x, y) != 0 ? REFUSE_NONE : REFUSE_NO_TRAP;
    }
    const TrapKind kind = (TrapKind)in->what;
    if (!arena_colony_rules(a)) {
        return REFUSE_NO_WORKS;
    }
    if (kind <= TRAP_NONE || kind >= TRAP_COUNT) {
        return REFUSE_BAD_KIND;
    }
    if (kind_facts(u->kind)->build == 0) {
        return REFUSE_CLASS;
    }
    if (!trap_free_cell(a, x, y)) {
        return REFUSE_OCCUPIED;
    }
    if (a->field.enabled) {
        const int last = a->field.side[u->side].last_trap;
        if (last > 0 && a->turn - last < 4) return REFUSE_BUSY;
        for (int i = 0; i < a->trap_count; i++) {
            const Trap *t = &a->traps[i];
            if (trap_ours(t, u->side) && !t->gone && abs(t->x - x) + abs(t->y - y) <= 1) return REFUSE_OCCUPIED;
        }
    }
    if (arena_traps_set(a, u->side) >= arena_traps_max(a)) {
        return REFUSE_TRAPS_MAX;
    }
    return arena_stock(a, u->side, MAT_SCRAP) >= trap_cost(kind) ? REFUSE_NONE : REFUSE_POOR;
}

/* An engineer or a miner takes it apart; anybody else, one time in three,
 * sets it off on itself. Either way it is gone, and its scrap is the
 * colony's. */
static void disarm(Arena *a, int index, const Intent *act, int x, int y, ArenaLog *log)
{
    Unit *u = &a->units[index];
    Trap *t = &a->traps[arena_trap_at(a, x, y)];
    const bool sure = u->kind == UNIT_ENGINEER || u->kind == UNIT_MINER || trap_ours(t, u->side);
    const bool slipped = !sure && trap_draw(a) % SLIPS == 0;
    if (slipped) {
        trap_strike(a, t, index, u->x, u->y, log);
    }
    t->uses = 0;
    t->gone = true;
    t->known[SIDE_COLONY] = t->known[SIDE_RIVAL] = false;
    a->colony[u->side].goods[MAT_SCRAP - 1] += 1;
    trap_tell(log, EV_DISARMED, u, t, slipped, act->line);
}

static void set(Arena *a, Unit *u, const Intent *act, int x, int y, ArenaLog *log)
{
    const TrapKind kind = (TrapKind)act->what;
    if (!trap_lay(a, kind, x, y, (int)u->side + 1)) {
        refuse(a, u, x, y, REFUSE_TRAPS_MAX, act->line, log);
        return;
    }
    FieldStats *f = &a->field.side[u->side];
    f->last_trap = a->turn;
    if (kind == TRAP_GLUE && f->reinforced > 0) {
        a->traps[arena_trap_at(a, x, y)].uses++;
        f->reinforced--;
    }
    material_spend(&a->colony[u->side], &(Price){{0, 0, 0, trap_cost(kind)}});
    trap_tell(log, EV_TRAP_SET, u, &a->traps[arena_trap_at(a, x, y)], 0, act->line);
}

static void refuse(Arena *a, Unit *u, int x, int y, ArenaRefusal why, int line, ArenaLog *log)
{
    u->invalid++;
    a->colony[u->side].stats.refused++;
    arena_emit(log, (ArenaEvent){.kind = EV_INVALID, .unit = u->id, .other = -1, .x = x, .y = y, .value = (int)why, .line = line, .side = u->side});
}

/* After the moves: a cell may have filled, or the trap gone off already. */
void traps_act(Arena *a, const Intent *acts, ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (!u->alive || (acts[i].kind != ACT_DISARM && acts[i].kind != ACT_SET_TRAP)) {
            continue;
        }
        const int x = u->x + dir_dx(acts[i].dir);
        const int y = u->y + dir_dy(acts[i].dir);
        const ArenaRefusal why = traps_check(a, u, &acts[i], x, y);
        if (why != REFUSE_NONE) {
            refuse(a, u, x, y, why, acts[i].line, log);
        } else if (acts[i].kind == ACT_DISARM) {
            disarm(a, i, &acts[i], x, y, log);
        } else {
            set(a, u, &acts[i], x, y, log);
        }
    }
}

int trap_sense(const Unit *u)
{
    if (u->jammed > 0) {
        return 0;
    }
    return (u->kind == UNIT_SCOUT ? 2 : 1) + (u->item == ITEM_LAMP ? 1 : 0);
}

static bool sensed(const Arena *a, Side side, int x, int y)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->alive && u->side == side && abs(u->x - x) + abs(u->y - y) <= trap_sense(u)) {
            return true;
        }
    }
    return false;
}

/* Who comes near enough learns what is there, and that a spent one is
 * gone; until then a colony goes by what it knew. */
void traps_spot(Arena *a, ArenaLog *log)
{
    for (int i = 0; i < a->trap_count; i++) {
        Trap *t = &a->traps[i];
        t->gone = t->gone || a->tile[t->y][t->x] != TILE_FLOOR;
        for (int c = 0; c < COLONIES; c++) {
            if (!t->gone && trap_ours(t, (Side)c)) {
                t->known[c] = true;
                continue;
            }
            if (!a->colony[c].playing || !sensed(a, (Side)c, t->x, t->y)) {
                continue;
            }
            if (!t->gone && !t->known[c] && log != NULL) {
                trap_tell_seen(log, t, (Side)c);
            }
            t->known[c] = !t->gone;
        }
    }
}
