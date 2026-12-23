/* The step where the units walk: who goes, who is stopped and by what. */
#include <string.h>

#include "arena/rules.h"
#include "arena/turn.h"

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
            turn_emit(log, EV_COLLISION, &a->units[j], a->units[group[0]].id, p->x[j], p->y[j], 0, acts[j].line);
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
                turn_emit(log, EV_SWAP, ui, uj->id, ui->x, ui->y, 0, acts[i].line);
                turn_emit(log, EV_SWAP, uj, ui->id, uj->x, uj->y, 0, acts[j].line);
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
                turn_emit(log, EV_BLOCKED, &a->units[i], a->units[o].id, p->x[i], p->y[i], 0, acts[i].line);
            }
        }
    }
}

void turn_moves(Arena *a, const Intent *acts, ArenaLog *log)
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
        turn_emit(log, EV_MOVED, u, -1, u->x, u->y, 0, acts[i].line);
    }
}
