/* Following a rat, and driving one by hand in a rehearsal. */
#include <stdio.h>

#include "arena/fields.h"
#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "core/battles.h"
#include "core/bench.h"
#include "core/conquest.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/story.h"
#include "scenes/arena/director.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/session.h"
#include "scenes/arena/session_parts.h"
#include "scenes/arena/ui.h"

/* --- following and driving ------------------------------------------------------ */

void session_next_rat(ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    for (int k = 1; k <= a->unit_count; k++) {
        int i = (s->rat + k) % a->unit_count;
        if (session_runs(s, i) && a->units[i].alive) {
            s->rat = i;
            return;
        }
    }
}

void session_rehearse(ArenaSession *s, bool on)
{
    if (on && session_battle(s)) {
        return; /* a colony is run by code */
    }
    int rat = s->rat;
    session_restart(s, s->match.start.seed);
    s->rat = rat;
    s->by_hand = on;
    session_say(s, "%s", tr(on ? S_AR_HAND_ON : S_AR_HAND_OFF));
}

/* What walking into a cell means: the key works like a person would. */
ActionKind session_natural_action(const Arena *a, int x, int y)
{
    int u = arena_unit_at(a, x, y);
    if (u >= 0 && a->units[u].side != SIDE_COLONY) {
        return ACT_ATTACK;
    }
    Tile t = arena_in_bounds(a, x, y) ? (Tile)a->tile[y][x] : TILE_WALL;
    const bool edge = x <= 0 || y <= 0 || x >= a->w - 1 || y >= a->h - 1;
    switch (t) {
    case TILE_CRUMBS:
    case TILE_GROVE:
    case TILE_HEAP: return ACT_GATHER;
    case TILE_NEST: return ACT_DROP;
    case TILE_WALL: return a->goal_kind == GOAL_RIVAL && !edge ? ACT_DIG : ACT_MOVE;
    default: return ACT_MOVE;
    }
}

/* First visible event of highest priority for this rat, or NULL. */
static const ArenaEvent *event_of(const Match *m, int unit_id)
{
    const ArenaEvent *best = NULL;
    int priority = -1;
    for (int i = 0; i < m->log.count; i++) {
        const ArenaEvent *ev = &m->log.events[i];
        if (ev->unit != unit_id || !feedback_visible(&m->arena, ev)) continue;
        int weight = feedback_priority(&m->arena, ev);
        if (weight > priority) {
            best = ev;
            priority = weight;
        }
    }
    return best;
}

/* "Turn 3: move(EAST), at bot.c:4. rat 1 moved to (4,1)." */
void session_tell_turn(ArenaSession *s)
{
    const Match *m = &s->match;
    const BotReport *r = &m->reports[s->rat];
    const ArenaEvent *ev = event_of(m, m->arena.units[s->rat].id);
    char call[40];
    char what[200];
    arena_intent_text(&r->intent, call, sizeof call);
    if (ev && ev->kind == EV_INVALID && ev->value == REFUSE_BAD_DIR && ev->other == -1) {
        session_say(s, tr(S_AR_DIR_TRACE), call, r->intent.line, r->seen);
        return;
    }
    if (r->ignored > 0 && r->intent.kind != ACT_NONE && (!ev || ev->kind != EV_INVALID)) {
        session_say(s, tr(S_AR_BUDGET), call, r->ignored_line);
        return;
    }
    if (ev && (ev->kind == EV_COLLISION || ev->kind == EV_BLOCKED || ev->kind == EV_SWAP)) {
        session_say(s, "%s", tr(S_AR_TRAFFIC));
        return;
    }
    StrId result = S_AR_STOOD;
    if (r->ran && !r->failed && r->intent.kind == ACT_NONE) result = S_AR_NO_REQUEST;
    if (r->intent.kind == ACT_STAY) result = S_AR_REST_REQUEST;
    snprintf(what, sizeof what, "%s", tr(result));
    if (ev != NULL && ev->kind == EV_INVALID) {
        char why[160];
        arena_refusal_text(&m->arena, ev, why, sizeof why);
        snprintf(what, sizeof what, tr(S_AR_REFUSED), why);
    } else if (ev != NULL) {
        arena_event_text(&m->arena, ev, what, sizeof what);
    }
    if (r->intent.line > 0) {
        char where[WT_PATH_BYTES + 12];
        bot_acted_at(&s->bot, r, where, sizeof where);
        session_say(s, tr(S_AR_STORY), m->arena.turn, call, where, what);
    } else {
        session_say(s, tr(S_AR_STORY_HAND), m->arena.turn, call, what);
    }
}

void session_drive(ArenaSession *s, App *app, int dir)
{
    const Arena *a = &s->match.arena;
    if (a->outcome != OUTCOME_RUNNING) {
        session_rehearse(s, true);
        return;
    }
    const Unit *u = &a->units[s->rat];
    Intent in = {ACT_NONE, 0, 0, 0};
    if (dir >= 0) {
        in = (Intent){session_natural_action(a, u->x + dir_dx(dir), u->y + dir_dy(dir)), dir, 0, 0};
    }
    unsigned t = match_play_by_hand(&s->match, s->rat, in);
    chronicle_note(&s->story, &s->match);
    waste_note(&s->waste, &s->match, &s->bot);
    ledger_note(&s->ledger, &s->match);
    s->hand[s->hand_count++ % HAND_CALLS] = in;
    s->turn_age = 0.0;
    session_tell_turn(s);
    if (a->outcome != OUTCOME_RUNNING) {
        session_say(s, "%s", tr(a->outcome == OUTCOME_WON ? S_AR_HAND_WON : S_AR_HAND_LOST));
    } else if (!u->alive) {
        session_next_rat(s);
    }
    beeper_play(&app->beeper, (t & (STOP_REFUSED | STOP_DAMAGE)) != 0 ? BEEP_FAULT : BEEP_TICK);
    tutorial_event(&app->tutorial, TE_BY_HAND);
}
