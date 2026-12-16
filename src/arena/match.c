#include "arena/match.h"

#include <string.h>

void match_restart(Match *m, const ArenaScenario *sc, uint32_t seed, int build)
{
    MatchSummary before = match_summary(m, build);
    if (!before.valid) {
        before = m->previous;
    }
    memset(m, 0, sizeof *m);
    m->previous = before;
    m->seed = seed;
    arena_load(&m->arena, sc, seed);
}

/* The operator reads what the colony could know: a bug's doings show
 * only where a rat sees them. Bites on rats and bytes eaten from the
 * nest are always felt. */
static bool colony_knows(const Arena *a, const ArenaEvent *ev)
{
    const Unit *u = arena_unit_by_id(a, ev->unit);
    if (u == NULL || u->side == SIDE_COLONY) {
        return true;
    }
    switch (ev->kind) {
    case EV_BITE:
    case EV_EATEN:
    case EV_DIED:
        return true;
    case EV_INVALID:
        return false;
    default:
        return arena_in_bounds(a, ev->x, ev->y) && a->visible[ev->y][ev->x];
    }
}

static void record_turn(Match *m, unsigned triggers)
{
    for (int i = 0; i < m->log.count; i++) {
        if (!colony_knows(&m->arena, &m->log.events[i])) {
            continue;
        }
        PastEvent *p = &m->events[m->event_count++ % MATCH_EVENTS];
        p->turn = m->arena.turn;
        p->ev = m->log.events[i];
    }
    int steps = 0;
    for (int i = 0; i < m->arena.unit_count; i++) {
        steps += m->reports[i].steps;
    }
    m->steps += steps;
    TurnSummary *t = &m->turns[m->turn_count++ % MATCH_TURNS];
    t->turn = m->arena.turn;
    t->stored = m->arena.stored;
    t->events = m->log.count;
    t->steps = steps;
    t->triggers = triggers;
}

static void remember_positions(Match *m)
{
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        m->from_x[i] = m->arena.units[i].x;
        m->from_y[i] = m->arena.units[i].y;
    }
}

static unsigned finish_turn(Match *m)
{
    unsigned triggers = arena_log_triggers(&m->arena, &m->log);
    record_turn(m, triggers);
    return triggers;
}

unsigned match_play_turn(Match *m, BotProgram *bot)
{
    if (m->arena.outcome != OUTCOME_RUNNING) {
        return 0;
    }
    remember_positions(m);
    bot_play_turn(bot, &m->arena, &m->log, m->reports);
    return finish_turn(m);
}

unsigned match_play_by_hand(Match *m, int unit, Intent intent)
{
    if (m->arena.outcome != OUTCOME_RUNNING) {
        return 0;
    }
    Intent intents[ARENA_MAX_UNITS];
    memset(intents, 0, sizeof intents);
    memset(m->reports, 0, sizeof m->reports);
    intents[unit] = intent;
    m->reports[unit].unit_id = m->arena.units[unit].id;
    m->reports[unit].intent = intent;
    m->by_hand = true;
    remember_positions(m);
    arena_bug_intents(&m->arena, intents);
    arena_resolve(&m->arena, intents, &m->log);
    return finish_turn(m);
}

MatchSummary match_summary(const Match *m, int build)
{
    MatchSummary s = {m->arena.turn > 0, build, m->arena.turn, m->arena.stored, m->steps, 0};
    for (int i = 0; i < m->arena.unit_count; i++) {
        if (m->arena.units[i].side == SIDE_COLONY) {
            s.refused += m->arena.units[i].invalid;
        }
    }
    return s;
}

int match_events_kept(const Match *m)
{
    return m->event_count < MATCH_EVENTS ? m->event_count : MATCH_EVENTS;
}

const PastEvent *match_event(const Match *m, int i)
{
    return &m->events[(m->event_count - match_events_kept(m) + i) % MATCH_EVENTS];
}

int match_turns_kept(const Match *m)
{
    return m->turn_count < MATCH_TURNS ? m->turn_count : MATCH_TURNS;
}

const TurnSummary *match_turn(const Match *m, int i)
{
    return &m->turns[(m->turn_count - match_turns_kept(m) + i) % MATCH_TURNS];
}
