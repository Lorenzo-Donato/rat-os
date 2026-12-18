#include "arena/match.h"

#include "arena/rules.h"
#include "arena/run_code.h"

#include <string.h>

static void begin(const MatchStart *start, Arena *a)
{
    if (start->scenario != NULL) {
        arena_load(a, start->scenario, start->seed);
    } else {
        arena_generate(a, &start->setup, start->seed);
        a->colony[SIDE_RIVAL].reaction = start->slips.reaction;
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
    case EV_ROUND:
    case EV_CAST: /* a spell is seen by everyone: that is how it can be answered */
    case EV_STUMBLED:
    case EV_SOLVED:
        return true;
    case EV_ENEMY_SEEN: /* the rival's scouts keep it to themselves */
    case EV_FIND:
    case EV_SPECIES:
    case EV_COMPONENT:
    case EV_SALVAGED_ITEM:
    case EV_HYBRID:
    case EV_CONTROL:
    case EV_TRAP_SEEN:
    case EV_TRAP_SET: /* a trap is hidden from whoever did not see it */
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

int match_steps(const Match *m, int unit)
{
    const int turn = m->arena.turn;
    return turn > 0 && turn <= MATCH_MAX_TURNS ? m->inputs[turn - 1].steps[unit] : 0;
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
        steps += m->arena.units[i].side == SIDE_COLONY ? match_steps(m, i) : 0;
    }
    m->steps += steps;
    TurnSummary *t = &m->turns[m->turn_count++ % MATCH_TURNS];
    t->turn = m->arena.turn;
    t->stored = m->arena.colony[SIDE_COLONY].stored;
    t->events = m->log.count;
    t->steps = steps;
    t->triggers = triggers;
}

void match_remember_positions(Match *m)
{
    for (int i = 0; i < ARENA_MAX_UNITS; i++) {
        m->from_x[i] = m->arena.units[i].x;
        m->from_y[i] = m->arena.units[i].y;
    }
}

static unsigned finish_turn(Match *m)
{
    unsigned triggers = arena_log_triggers(&m->arena, &m->log);
    const Arena *a = &m->arena;
    if (a->field.enabled && a->turn > 0 && a->turn <= MATCH_MAX_TURNS) {
        for (int i = 0; i < a->spawn_count; i++) {
            const Hive *h = &a->field.hive[i];
            m->hives[a->turn][i] = a->colony[SIDE_COLONY].visible[a->spawn_y[i]][a->spawn_x[i]]
                ? (struct HiveObservation){a->turn, h->level + 1, h->biomass, a->evolution.genes[i]} : m->hives[a->turn - 1][i];
        }
        for (int i = a->spawn_count; i < ARENA_MAX_SPAWNS; i++) {
            m->hives[a->turn][i] = (struct HiveObservation){0};
        }
    }
    record_turn(m, triggers);
    return triggers;
}

static void record_input(Match *m, const TurnInput *in)
{
    if (m->arena.turn < MATCH_MAX_TURNS) {
        m->inputs[m->arena.turn] = *in;
    }
}

void match_replay_turn(Match *m)
{
    match_remember_positions(m);
    m->before = m->log;
    arena_resolve_turn(&m->arena, &m->inputs[m->arena.turn], &m->log);
    finish_turn(m);
}

void match_walk(const Match *m, int turn, Arena *out, MatchWalkFn each, void *ctx)
{
    static ArenaLog log;
    begin(&m->start, out);
    for (int t = 0; t < turn && t < MATCH_MAX_TURNS; t++) {
        arena_resolve_turn(out, &m->inputs[t], &log);
        if (each != NULL) {
            each(ctx, out, &m->inputs[t], &log);
        }
    }
}

void match_state_at(const Match *m, int turn, Arena *out)
{
    match_walk(m, turn, out, NULL, NULL);
}

void match_forget_after(Match *m, int turn)
{
    static PastEvent kept[MATCH_EVENTS];
    static TurnSummary turns[MATCH_TURNS];
    int n = 0;
    for (int i = 0; i < match_events_kept(m); i++) {
        if (match_event(m, i)->turn <= turn) {
            kept[n++] = *match_event(m, i);
        }
    }
    memcpy(m->events, kept, sizeof kept[0] * (size_t)n);
    m->event_count = n;
    n = 0;
    for (int i = 0; i < match_turns_kept(m); i++) {
        if (match_turn(m, i)->turn <= turn) {
            turns[n++] = *match_turn(m, i);
        }
    }
    memcpy(m->turns, turns, sizeof turns[0] * (size_t)n);
    m->turn_count = n;
}

static void plan(Match *m, BotProgram *bot, Side side, int pilot, TurnInput *in)
{
    if (bot != NULL) {
        bot->earlier = pilot == EVERY_PILOT ? NULL : &m->before;
        bot_plan(bot, &m->arena, side, pilot, &m->log, in, m->reports, &m->minds[side]);
    }
}

static void turn_ended(Match *m, BotProgram *bot, Side side, int pilot)
{
    if (bot != NULL) {
        bot_turn_ended(bot, &m->arena, side, pilot, m->reports);
    }
}

/* --- the rival's operator ------------------------------------------------------ */

/* 0 to 99, the same for the same match, turn and rat. */
static int luck(const Match *m, int turn, int who)
{
    uint32_t h = (m->start.seed + (uint32_t)turn * 7919u + (uint32_t)(who + 2) * 104729u) * 2654435761u;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return (int)(h % 100u);
}

/* Slips of whoever runs the rival: a rat sent the wrong way or left
 * waiting, and now and then a rewrite for the new round that does not
 * build. What happened goes into the turn's input, so it is replayed. */
static void rival_slips(Match *m, TurnInput *in)
{
    const Arena *a = &m->arena;
    const RivalSlips *s = &m->start.slips;
    bool turned = a->round_every > 0 && a->turn > 0 && a->turn % a->round_every == 0;
    if (turned && luck(m, a->turn, -1) < s->broken) {
        in->stumbled = s->turns;
        m->rival_back = a->turn + s->turns;
    }
    bool stopped = a->turn < m->rival_back;
    if (stopped) {
        memset(&in->orders[SIDE_RIVAL], 0, sizeof in->orders[SIDE_RIVAL]);
    }
    for (int i = 0; i < a->unit_count; i++) {
        Intent *it = &in->intents[i];
        if (a->units[i].side != SIDE_RIVAL || it->kind == ACT_NONE) {
            continue;
        }
        int n = luck(m, a->turn, i);
        if (stopped || n < s->wrong / 2) {
            memset(it, 0, sizeof *it);
        } else if (n < s->wrong) {
            it->dir = (it->dir + 1 + n % 3) % DIR_COUNT;
        }
    }
}

/* --- between rounds of a run ----------------------------------------------------- */

bool match_pick(Match *m, int card)
{
    Arena *a = &m->arena;
    if (a->turn >= MATCH_MAX_TURNS || !run_pick(a, SIDE_COLONY, card)) {
        return false;
    }
    uint8_t *pick = m->inputs[a->turn].pick;
    pick[SIDE_COLONY] = (uint8_t)card;
    const int theirs = run_rival_card(m->start.rival, a, SIDE_RIVAL);
    if (run_pick(a, SIDE_RIVAL, theirs)) {
        pick[SIDE_RIVAL] = (uint8_t)theirs;
    }
    return true;
}

void match_forget_picks(Match *m, int turn)
{
    for (int t = turn; t < MATCH_MAX_TURNS; t++) {
        memset(m->inputs[t].pick, 0, sizeof m->inputs[t].pick);
    }
}

/* The cards that were taken before this turn, the first time it is played
 * or any other. */
static void settle_picks(Match *m, TurnInput *in)
{
    const int card = m->inputs[m->arena.turn].pick[SIDE_COLONY];
    if (run_offered(&m->arena, SIDE_COLONY)) {
        match_pick(m, card != 0 ? card : CARD_BYTES);
    }
    memcpy(in->pick, m->inputs[m->arena.turn].pick, sizeof in->pick);
}

/* The rival gets its module to work at once, and the task some turns
 * into the round, if it gets it at all. */
static void coach(const Match *m, const Programs *p)
{
    const Arena *a = &m->arena;
    const RivalSlips *s = &m->start.slips;
    if (a->run && p->ally != NULL) {
        /* it looks after the colony; the task is the player's to read. But
         * a tile on any rat counts: from those, it gets its own away */
        run_rival_adapt(p->ally, m->start.ally - 1, a, SIDE_COLONY, a->task.kind == TASK_RAIN);
    }
    if (a->run && p->rival != NULL) {
        const bool understands = luck(m, a->round * 1000, -7) >= s->lost;
        run_rival_adapt(p->rival, m->start.rival, a, SIDE_RIVAL, understands && a->turn % a->round_every >= s->writing);
    }
}

unsigned match_play_turn(Match *m, const Programs *p)
{
    if (m->arena.outcome != OUTCOME_RUNNING) {
        return 0;
    }
    match_remember_positions(m);
    Arena *a = &m->arena;
    TurnInput in;
    memset(&in, 0, sizeof in);
    if (a->run && a->turn < MATCH_MAX_TURNS) {
        settle_picks(m, &in);
    }
    coach(m, p);
    const int mine = p->ally != NULL ? 0 : EVERY_PILOT;
    plan(m, p->colony, SIDE_COLONY, mine, &in);
    plan(m, p->ally, SIDE_COLONY, 1, &in);
    plan(m, p->rival, SIDE_RIVAL, EVERY_PILOT, &in);
    rival_slips(m, &in);
    for (int c = 0; c < COLONIES; c++) {
        bot_note_thrift(a, (Side)c, m->reports, &m->minds[c], &in);
        in.orders[c].held = a->colony[c].held;
    }
    arena_bug_intents(a, in.intents);
    record_input(m, &in);
    m->before = m->log;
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
    for (int i = 0; i < m->arena.unit_count; i++) {
        in.takes[i] = m->arena.units[i].side == SIDE_COLONY && gear_wants(&m->arena, i);
    }
    match_remember_positions(m);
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
