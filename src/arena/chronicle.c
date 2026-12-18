#include "arena/chronicle.h"

#include <stdlib.h>
#include <string.h>

/* In points of the score, more or less. */
enum { RAT_WORTH = 6, FAULT_WORTH = 4, WASTED_PER_POINT = 4, TOO_CLOSE = 2 };

static void stand(Standing *s, const Arena *a, Side side)
{
    const ColonyStats *st = &a->colony[side].stats;
    *s = (Standing){.score = arena_score(a, side), .gathered = st->gathered, .produced = st->produced, .lost = st->lost,
                    .wasted = st->refused + st->blocked + st->overheated, .faults = st->faults};
}

static unsigned marks_of(const Match *m, BattleFeedback *feedback)
{
    const Arena *a = &m->arena;
    unsigned marks = 0;
    for (int i = 0; i < m->log.count; i++) {
        const ArenaEvent *ev = &m->log.events[i];
        feedback_record(feedback, a, ev);
        bool mine = ev->side == SIDE_COLONY;
        bool seen = arena_in_bounds(a, ev->x, ev->y) && a->colony[SIDE_COLONY].visible[ev->y][ev->x];
        switch (ev->kind) {
        case EV_DIED: marks |= mine ? MARK_LOSS : ev->side == SIDE_RIVAL && seen ? MARK_STRIKE : 0; break;
        case EV_RUINED: marks |= mine ? MARK_RUIN : seen ? MARK_STRIKE : 0; break;
        case EV_SCRIPT_ERROR: marks |= mine ? MARK_FAULT : 0; break;
        case EV_OVERHEATED: marks |= mine ? MARK_HEAT : 0; break;
        case EV_BUILT: marks |= mine ? MARK_BUILT : 0; break;
        case EV_ROUND: marks |= MARK_ROUND; break;
        default: break;
        }
    }
    return marks;
}

void chronicle_start(Chronicle *c, const Arena *a)
{
    memset(c, 0, sizeof *c);
    c->at[0].round = a->now;
    for (int side = 0; side < COLONIES; side++) {
        stand(&c->at[0].side[side], a, (Side)side);
    }
}

void chronicle_note(Chronicle *c, const Match *m)
{
    const int turn = m->arena.turn;
    if (turn < 1 || turn > MATCH_MAX_TURNS) {
        return;
    }
    TurnNote *n = &c->at[turn];
    n->round = m->arena.now;
    n->feedback = c->at[turn - 1].feedback;
    n->marks = marks_of(m, &n->feedback);
    for (int side = 0; side < COLONIES; side++) {
        stand(&n->side[side], &m->arena, (Side)side);
    }
    c->last = turn;
}

void chronicle_cut(Chronicle *c, int turn)
{
    c->last = turn < c->last ? turn : c->last;
}

int chronicle_lead(const Chronicle *c, int turn)
{
    return c->at[turn].side[SIDE_COLONY].score - c->at[turn].side[SIDE_RIVAL].score;
}

int chronicle_turning(const Chronicle *c)
{
    int t = c->last;
    while (t > 0 && chronicle_lead(c, t) < 0) {
        t--;
    }
    return t > 0 && t < c->last ? t + 1 : 0;
}

int chronicle_moment(const Chronicle *c, int turn, int dir)
{
    const unsigned matters = MARK_LOSS | MARK_RUIN | MARK_FAULT | MARK_HEAT | MARK_ROUND;
    const int turning = chronicle_turning(c);
    for (int t = turn + dir; t >= 0 && t <= c->last; t += dir) {
        if ((c->at[t].marks & matters) != 0 || t == turning || t == 0 || t == c->last) {
            return t;
        }
    }
    return turn;
}

Reason chronicle_reason(const Chronicle *c, int from, int to)
{
    const Standing *a = c->at[from].side;
    const Standing *b = c->at[to].side;
#define GREW(field, s) (b[s].field - a[s].field)
    const struct {
        int mine, theirs, points;
    } gaps[WHY_EVEN] = {
        [WHY_FAULTS] = {GREW(faults, 0), GREW(faults, 1), (GREW(faults, 1) - GREW(faults, 0)) * FAULT_WORTH},
        [WHY_LOSSES] = {GREW(lost, 0), GREW(lost, 1), (GREW(lost, 1) - GREW(lost, 0)) * RAT_WORTH},
        [WHY_PRODUCED] = {GREW(produced, 0), GREW(produced, 1), GREW(produced, 0) - GREW(produced, 1)},
        [WHY_GATHERED] = {GREW(gathered, 0), GREW(gathered, 1), GREW(gathered, 0) - GREW(gathered, 1)},
        [WHY_WASTED] = {GREW(wasted, 0), GREW(wasted, 1), (GREW(wasted, 1) - GREW(wasted, 0)) / WASTED_PER_POINT},
    };
#undef GREW
    Reason r = {.why = WHY_EVEN, .lead = chronicle_lead(c, to) - chronicle_lead(c, from)};
    r.ahead = r.lead >= 0;
    int most = 0;
    for (int i = 0; i < WHY_EVEN; i++) {
        int weight = r.ahead ? gaps[i].points : -gaps[i].points; /* only what pulled that way */
        if (abs(r.lead) >= TOO_CLOSE && weight > most) {
            most = weight;
            r.why = (Why)i;
            r.mine = gaps[i].mine;
            r.theirs = gaps[i].theirs;
        }
    }
    return r;
}
