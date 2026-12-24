/* The task that asks for the module a colony took last: which acts are a
 * use of it, and the count of the turns in which it was used. */
#include "arena/rules.h"
#include "arena/tasks_parts.h"

typedef enum { USE_NONE, USE_HELPS, USE_COUNTS } Use;

Module task_module(const Arena *a, Side side)
{
    const RunSide *r = &a->colony[side].run;
    for (int k = a->round < RUN_ROUNDS ? a->round : RUN_ROUNDS - 1; k > 0; k--) {
        if (r->took[k] != MOD_NONE) {
            return (Module)r->took[k];
        }
    }
    return MOD_NONE;
}

/* What a rat did. A colony that only ever took bytes is asked for a work,
 * of any kind. The monument is too dear for a round: the goods that go
 * into it help, and never spoil the count, since farms take them too. */
static Use act_use(const Unit *u, const Intent *act, Module m)
{
    switch (act->kind) {
    case ACT_BUILD: return m == MOD_NONE || module_of_kind((Kind)act->what) == m ? USE_COUNTS : USE_NONE;
    case ACT_DIG: return m == MOD_TUNNELS ? USE_COUNTS : USE_NONE;
    case ACT_TRAIN: return m == MOD_SCHOOL ? USE_COUNTS : USE_NONE;
    case ACT_DROP: return m == MOD_MONUMENT && u->load != MAT_BYTES ? USE_HELPS : USE_NONE;
    default: return USE_NONE;
    }
}

/* What the colony did, that no rat did for it. */
static Use event_use(const ArenaEvent *ev, Module m)
{
    switch (ev->kind) {
    case EV_RECRUITED: return m != MOD_NONE && module_of_kind((Kind)ev->other) == m ? USE_COUNTS : USE_NONE;
    case EV_RESEARCHED: return m == MOD_LIBRARY ? USE_COUNTS : USE_NONE;
    case EV_CAST: return m == MOD_SPELLS ? USE_COUNTS : USE_NONE;
    case EV_CRAFT_STARTED: return m == MOD_WORKSHOP ? USE_COUNTS : USE_NONE;
    default: return USE_NONE;
    }
}

static Use used(const Arena *a, Side side, const Intent *acts, const ArenaLog *log)
{
    const Module m = task_module(a, side);
    Use most = USE_NONE;
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == side) {
            const Use use = act_use(&a->units[i], &acts[i], m);
            most = use > most ? use : most;
        }
    }
    for (int i = 0; i < log->count; i++) {
        if (log->events[i].side == side) {
            const Use use = event_use(&log->events[i], m);
            most = use > most ? use : most;
        }
    }
    return most;
}

bool task_proof(Arena *a, Side side, const Intent *acts, ArenaLog *log)
{
    const Task *t = &a->task;
    Colony *c = &a->colony[side];
    RunSide *r = &c->run;
    const Use use = used(a, side, acts, log);
    const bool now = a->turn % t->every == t->rest;
    ArenaEvent ev = {.kind = EV_PROOF, .unit = -1, .other = -1, .x = c->nest_x, .y = c->nest_y, .side = side};
    if (now && use != USE_NONE) {
        ev.value = ++r->lit[0];
        arena_emit(log, ev);
    } else if (use == USE_COUNTS && r->lit[0] > 0) {
        r->lit[0] = 0;
        r->slips++;
        ev.kind = EV_SLIP;
        ev.value = SLIP_MODULE;
        arena_emit(log, ev);
    }
    return r->lit[0] >= t->goods;
}
