#include "arena/reactions.h"

#include <string.h>

enum { COLONY_NOTICES = 6 }; /* the first ones are news the whole colony should act on */

static const Callback notices[] = {
    CB_ROUND_STARTED, CB_RAT_LOST, CB_WORK_LOST, CB_NEST_HIT, CB_HUNGRY, CB_ENEMY_SPELL,
    CB_ENEMY_DETECTED, CB_UNIT_DAMAGED, CB_ROUTE_BLOCKED, CB_INVENTORY_FULL, CB_RESOURCE_DEPLETED, CB_ITEM_FOUND,
    CB_TRAP_FOUND, CB_SPECIES, CB_COMPONENT,
};

int notice_count(void)
{
    return (int)(sizeof notices / sizeof notices[0]);
}

Callback notice_at(int i)
{
    return notices[i];
}

Callback notice_of(const Arena *a, const ArenaEvent *ev, Side side)
{
    const Unit *hit = arena_unit_by_id(a, ev->other);
    const bool ours = ev->side == side;
    switch (ev->kind) {
    case EV_ROUND: return CB_ROUND_STARTED;
    case EV_DIED: return ours ? CB_RAT_LOST : CB_COUNT;
    case EV_RUINED: return ours && ev->other != KIND_NONE ? CB_WORK_LOST : CB_COUNT;
    case EV_HUNGRY: return ours ? CB_HUNGRY : CB_COUNT;
    case EV_CAST: return ours ? CB_COUNT : CB_ENEMY_SPELL;
    case EV_FIND: return ours ? CB_ITEM_FOUND : CB_COUNT;
    case EV_SPECIES: return ours ? CB_SPECIES : CB_COUNT;
    case EV_COMPONENT: return ours ? CB_COMPONENT : CB_COUNT;
    case EV_TRAP_SEEN: return ours ? CB_TRAP_FOUND : CB_COUNT;
    case EV_ENEMY_SEEN: return ours ? CB_ENEMY_DETECTED : CB_COUNT;
    case EV_BITE:
    case EV_SHOT: return hit != NULL && hit->side == side ? CB_UNIT_DAMAGED : CB_COUNT;
    default: return CB_COUNT;
    }
}

void reactions_start(Reactions *r)
{
    memset(r, 0, sizeof *r);
}

static void count(Told now[CB_COUNT], const BotReport *rep)
{
    for (int i = 0; i < notice_count(); i++) {
        Told *t = &now[notices[i]];
        const uint32_t bit = 1u << notices[i];
        t->heard = (uint16_t)(t->heard + ((rep->heard & bit) != 0));
        t->missed = (uint16_t)(t->missed + ((rep->missed & bit) != 0));
    }
}

void reactions_note(Reactions *r, const Match *m)
{
    const Arena *a = &m->arena;
    if (a->turn < 1 || a->turn > MATCH_MAX_TURNS) {
        return;
    }
    r->last = a->turn;
    memset(r->at[r->last], 0, sizeof r->at[r->last]);
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == SIDE_COLONY && !m->reports[i].ally) {
            count(r->at[r->last], &m->reports[i]);
        }
    }
    if (!m->minds[SIDE_COLONY].ally) {
        count(r->at[r->last], &m->minds[SIDE_COLONY]);
    }
}

void reactions_cut(Reactions *r, int turn)
{
    r->last = turn < r->last ? turn : r->last;
}

Told reactions_sum(const Reactions *r, Callback cb, int from, int to)
{
    Told sum = {0, 0};
    for (int t = from < 1 ? 1 : from; t <= to && t <= r->last; t++) {
        sum.heard = (uint16_t)(sum.heard + r->at[t][cb].heard);
        sum.missed = (uint16_t)(sum.missed + r->at[t][cb].missed);
    }
    return sum;
}

bool reactions_worst(const Reactions *r, int from, int to, Callback *cb, int *times)
{
    *times = 0;
    for (int i = 0; i < notice_count(); i++) {
        const Told t = reactions_sum(r, notices[i], from, to);
        if (i == COLONY_NOTICES && *times > 0) {
            break; /* the colony's losses come before a rat's bumps */
        }
        if (t.missed > *times) {
            *times = t.missed;
            *cb = notices[i];
        }
    }
    return *times > 0;
}
