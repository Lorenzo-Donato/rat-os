#include "arena/ledger.h"

#include <string.h>

static LedgerTurn now_of(const Arena *a)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    LedgerTurn t = {.stored = c->stored, .produced = c->stats.produced,
                    .spent = c->stats.spent, .rats = arena_colony_alive(a)};
    memcpy(t.goods, c->goods, sizeof t.goods);
    for (int m = 0; m < MAT_COUNT; m++) {
        t.hauled += c->stats.hauled[m];
    }
    for (int i = 0; i < a->building_count; i++) {
        t.works += a->buildings[i].kind != KIND_NONE && a->buildings[i].side == SIDE_COLONY && a->buildings[i].work == 0;
    }
    return t;
}

static int held(const LedgerTurn *t)
{
    int all = t->stored;
    for (int g = 0; g < GOODS; g++) {
        all += t->goods[g];
    }
    return all;
}

int ledger_income(const Ledger *l, int from, int to)
{
    const LedgerTurn *was = &l->at[from];
    const LedgerTurn *now = &l->at[to];
    return held(now) - held(was) + now->spent - was->spent;
}

static int index_of(const Ledger *l, int id)
{
    for (int i = l->rat_count - 1; i >= 0; i--) {
        if (l->rats[i].id == id) {
            return i;
        }
    }
    return -1;
}

const RatTally *ledger_rat(const Ledger *l, int id)
{
    const int i = index_of(l, id);
    return i >= 0 ? &l->rats[i] : NULL;
}

static RatTally *tally_of(Ledger *l, int id)
{
    const int i = index_of(l, id);
    return i >= 0 ? &l->rats[i] : NULL;
}

/* The rats there are, the new ones added. */
static void update_rats(Ledger *l, const Arena *a)
{
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->side != SIDE_COLONY) {
            continue;
        }
        RatTally *r = tally_of(l, u->id);
        if (r == NULL && l->rat_count < LEDGER_RATS) {
            r = &l->rats[l->rat_count++];
            *r = (RatTally){.id = u->id, .born = a->turn};
        }
        if (r != NULL) {
            r->kind = u->kind;
            r->alive = u->alive;
            r->gathered = u->gathered;
            r->delivered = u->delivered;
            r->hurt = u->damage_taken;
        }
    }
}

void ledger_start(Ledger *l, const Arena *a)
{
    memset(l, 0, sizeof *l);
    l->at[0] = now_of(a);
    update_rats(l, a);
}

static Did did_of(ActionKind kind)
{
    switch (kind) {
    case ACT_MOVE: return DID_WALK;
    case ACT_GATHER:
    case ACT_DROP: return DID_HAUL;
    case ACT_ATTACK: return DID_FIGHT;
    case ACT_STAY: return DID_REST;
    case ACT_NONE: return DID_NOTHING;
    default: return DID_WORK;
    }
}

/* The turn came to nothing, whatever was asked. */
static bool in_vain(const ArenaLog *log, int id)
{
    for (int i = 0; i < log->count; i++) {
        const EventKind k = log->events[i].kind;
        if (log->events[i].unit == id && (k == EV_INVALID || k == EV_BLOCKED || k == EV_COLLISION || k == EV_SWAP || k == EV_CONTESTED)) {
            return true;
        }
    }
    return false;
}

/* a after the turn that in decided and log tells. */
static void note(Ledger *l, const Arena *a, const TurnInput *in, const ArenaLog *log)
{
    if (a->turn != l->last + 1 || a->turn > MATCH_MAX_TURNS) {
        return;
    }
    l->last = a->turn;
    l->at[l->last] = now_of(a);
    l->at[l->last].steps = l->at[l->last - 1].steps;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        l->at[l->last].steps += u->side == SIDE_COLONY ? in->steps[i] : 0; /* the inputs have it, so a replay does too */
        RatTally *r = u->side == SIDE_COLONY ? tally_of(l, u->id) : NULL; /* not whoever was born just now */
        if (r != NULL && r->alive) {
            r->turns++;
            r->did[in_vain(log, u->id) ? DID_NOTHING : did_of(in->intents[i].kind)]++;
        }
    }
    update_rats(l, a);
}

void ledger_note(Ledger *l, const Match *m)
{
    if (m->arena.turn > 0) {
        note(l, &m->arena, &m->inputs[m->arena.turn - 1], &m->log);
    }
}

static void note_again(void *ctx, const Arena *a, const TurnInput *in, const ArenaLog *log)
{
    note(ctx, a, in, log);
}

void ledger_rebuild(Ledger *l, const Match *m)
{
    static Arena a;
    match_state_at(m, 0, &a);
    ledger_start(l, &a);
    match_walk(m, m->arena.turn, &a, note_again, l);
}

int ledger_busy(const RatTally *r)
{
    const int idle = r->did[DID_REST] + r->did[DID_NOTHING];
    return r->turns > 0 ? 100 * (r->turns - idle) / r->turns : 0;
}
