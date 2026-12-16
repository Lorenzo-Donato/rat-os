#include "arena/match.h"

#include <string.h>

static void begin(const MatchStart *start, Arena *a)
{
    if (start->scenario != NULL) {
        arena_load(a, start->scenario, start->seed);
    } else {
        arena_generate(a, &start->setup, start->seed);
    }
}

void match_restart(Match *m, const MatchStart *start, int build)
{
    MatchStart from = *start; /* it may point into m */
    MatchSummary before = match_summary(m, build);
    if (!before.valid) {
        before = m->previous;
    }
    memset(m, 0, sizeof *m);
    m->previous = before;
    m->start = from;
    begin(&from, &m->arena);
}

/* The operator reads what the colony could know: a bug's doings show
 * only where a rat sees them. Bites on rats and bytes eaten from the
 * nest are always felt. */
static bool colony_knows(const Arena *a, const ArenaEvent *ev)
{
    if (ev->side == SIDE_COLONY) {
        return true;
    }
    const Unit *hit = arena_unit_by_id(a, ev->other);
    switch (ev->kind) {
    case EV_BITE:
    case EV_SHOT:
        return (hit != NULL && hit->side == SIDE_COLONY) || a->goal_kind != GOAL_RIVAL;
    case EV_DIED:
    case EV_EATEN:
    case EV_DEPLETED:
        if (a->goal_kind != GOAL_RIVAL) {
            return true;
        }
        break;
    case EV_OUTCOME:
        return true;
    case EV_ENEMY_SEEN: /* the rival's scouts keep it to themselves */
    case EV_INVALID:
    case EV_ORDER_REFUSED:
    case EV_SCRIPT_ERROR:
    case EV_FAULT:
    case EV_HUNGRY:
    case EV_RESEARCHED:
        return false;
    default:
        break;
    }
    return arena_in_bounds(a, ev->x, ev->y) && a->colony[SIDE_COLONY].visible[ev->y][ev->x];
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
        steps += m->arena.units[i].side == SIDE_COLONY ? m->reports[i].steps : 0;
    }
    m->steps += steps;
    TurnSummary *t = &m->turns[m->turn_count++ % MATCH_TURNS];
    t->turn = m->arena.turn;
    t->stored = m->arena.colony[SIDE_COLONY].stored;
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

static void record_input(Match *m, const TurnInput *in)
{
    if (m->arena.turn < MATCH_MAX_TURNS) {
        m->inputs[m->arena.turn] = *in;
    }
}

void match_state_at(const Match *m, int turn, Arena *out)
{
    static ArenaLog log;
    begin(&m->start, out);
    for (int t = 0; t < turn && t < MATCH_MAX_TURNS; t++) {
        arena_resolve_turn(out, &m->inputs[t], &log);
    }
}

static void plan(Match *m, BotProgram *bot, Side side, int pilot, TurnInput *in)
{
    if (bot != NULL) {
        bot_plan(bot, &m->arena, side, pilot, &m->log, in, m->reports, &m->minds[side]);
    }
}

static void turn_ended(Match *m, BotProgram *bot, Side side, int pilot)
{
    if (bot != NULL) {
        bot_turn_ended(bot, &m->arena, side, pilot, m->reports);
    }
}

unsigned match_play_turn(Match *m, const Programs *p)
{
    if (m->arena.outcome != OUTCOME_RUNNING) {
        return 0;
    }
    remember_positions(m);
    Arena *a = &m->arena;
    TurnInput in;
    memset(&in, 0, sizeof in);
    const int mine = p->ally != NULL ? 0 : EVERY_PILOT;
    plan(m, p->colony, SIDE_COLONY, mine, &in);
    plan(m, p->ally, SIDE_COLONY, 1, &in);
    plan(m, p->rival, SIDE_RIVAL, EVERY_PILOT, &in);
    arena_bug_intents(a, in.intents);
    record_input(m, &in);
    arena_resolve_turn(a, &in, &m->log);
    bot_report_errors(a, m->reports, &m->log);
    turn_ended(m, p->colony, SIDE_COLONY, mine);
    turn_ended(m, p->ally, SIDE_COLONY, 1);
    turn_ended(m, p->rival, SIDE_RIVAL, EVERY_PILOT);
    return finish_turn(m);
}

unsigned match_play_by_hand(Match *m, int unit, Intent intent)
{
    if (m->arena.outcome != OUTCOME_RUNNING) {
        return 0;
    }
    TurnInput in;
    memset(&in, 0, sizeof in);
    memset(m->reports, 0, sizeof m->reports);
    in.intents[unit] = intent;
    m->reports[unit].unit_id = m->arena.units[unit].id;
    m->reports[unit].intent = intent;
    m->by_hand = true;
    remember_positions(m);
    arena_bug_intents(&m->arena, in.intents);
    record_input(m, &in);
    arena_resolve_turn(&m->arena, &in, &m->log);
    return finish_turn(m);
}

MatchSummary match_summary(const Match *m, int build)
{
    MatchSummary s = {m->arena.turn > 0, build, m->arena.turn, m->arena.colony[SIDE_COLONY].stored, m->steps, 0,
                      arena_score(&m->arena, SIDE_COLONY), m->arena.colony[SIDE_COLONY].stats};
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
