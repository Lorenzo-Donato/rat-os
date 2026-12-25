/* The session's turns: playing one, stopping when asked, and the end of a match. */
#include <stdio.h>
#include <time.h>

#include "core/i18n.h"
#include "core/play_clock.h"
#include "scenes/arena/director.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/session.h"
#include "scenes/arena/session_parts.h"

#define MAX_TURNS_PER_FRAME 8

/* Something to look at: only the autonomous mode goes on by itself. A
 * single step stays one. */
static void rest_unless_autonomous(ArenaSession *s)
{
    if (playback_runs(&s->play) && s->play.mode != MODE_AUTO) {
        s->play.state = PLAY_PAUSED;
    }
}

static const char *trigger_reason(unsigned t)
{
    if (t & STOP_END) return tr(S_AR_WHY_END);
    if (t & STOP_ERROR) return tr(S_AR_WHY_ERROR);
    if (t & STOP_DAMAGE) return tr(S_AR_WHY_DAMAGE);
    if (t & STOP_ENEMY) return tr(S_AR_WHY_ENEMY);
    if (t & STOP_REFUSED) return tr(S_AR_WHY_REFUSED);
    if (t & STOP_DEPLETED) return tr(S_AR_WHY_DEPLETED);
    return tr(S_AR_WHY_DELIVERED);
}

/* A watched region of memory was touched: follows its rat and says which. */
static bool stop_at_watch(ArenaSession *s)
{
    bool shared = false;
    int slot = 0, unit = -1;
    if (!bot_watch_hit(&shared, &slot, &unit)) {
        return false;
    }
    s->play.state = PLAY_PAUSED;
    if (unit >= 0 && unit < s->match.arena.unit_count) {
        s->rat = unit;
    }
    char where[48];
    snprintf(where, sizeof where, tr(S_AR_WATCH_AT), tr(shared ? S_AR_WATCH_BOARD : S_AR_WATCH_LOCAL), slot);
    session_say(s, tr(S_AR_WATCH_STOP), s->match.arena.turn, where);
    return true;
}

/* A marked line ran: follows its rat and says what it was holding. */
static bool stop_at_break(ArenaSession *s)
{
    BreakHit hit;
    s->stop_step = 0;
    if (!breaks_hit(&s->breaks, &s->bot, &s->match.arena, s->match.reports, &hit)) {
        return false;
    }
    s->play.state = PLAY_PAUSED;
    s->rat = hit.unit;
    s->stop_step = hit.step > 0 ? hit.step : 0;
    session_say(s, tr(hit.step >= 0 ? S_AR_BREAK : S_AR_BREAK_FAR), s->match.arena.turn, s->breaks.at[hit.which].path, s->breaks.at[hit.which].line,
                s->match.arena.units[hit.unit].id, hit.vars[0] != 0 ? hit.vars : tr(S_MEM_NONE));
    return true;
}

/* Something the player marked: a region of memory or a line. */
static bool stop_at_mark(ArenaSession *s)
{
    return stop_at_watch(s) || stop_at_break(s);
}

void session_play_turn(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (s->desk.trying > 0) {
        desk_rehearsal_turn(s, app);
        return;
    }
    session_replay(s, false);
    if (a->outcome != OUTCOME_RUNNING || desk_waits(s)) {
        s->play.state = PLAY_PAUSED;
        return;
    }
    if (!s->bot.ok && !session_build(s)) {
        s->play.state = PLAY_PAUSED;
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    const Programs programs = session_programs(s);
    rewind_note(&s->rewind, &s->match, &programs);
    bot_watch_reset();
    for (int i = 0; i < s->breaks.watch_count; i++) {
        bot_watch_add(s->breaks.watch[i].shared, s->breaks.watch[i].from, s->breaks.watch[i].to);
    }
    s->waste.memory.turn = a->turn + 1;
    s->bot.history = &s->waste.memory;
    unsigned t = match_play_turn(&s->match, &programs);
    s->bot.history = NULL;
    chronicle_note(&s->story, &s->match);
    waste_note(&s->waste, &s->match, &s->bot);
    trace_note(&s->trace, &s->match, &s->bot);
    const bool proved = session_prove(s);
    ledger_note(&s->ledger, &s->match);
    reactions_note(&s->told, &s->match);
    tutorial_event(&app->tutorial, (t & STOP_REFUSED) != 0 ? TE_REFUSED : TE_NEVER);
    s->turn_age = 0.0;
    if (!a->units[s->rat].alive) {
        session_next_rat(s);
    }
    if (a->outcome != OUTCOME_RUNNING) {
        session_finish_match(s, app);
    } else if (s->match.minds[SIDE_COLONY].failed) {
        const VmDiag *d = &s->match.minds[SIDE_COLONY].error;
        rest_unless_autonomous(s);
        session_say(s, tr(S_BT_COLONY_FAILED), d->line, d->msg);
    } else if (session_solo(s) && playback_runs(&s->play)) {
        director_note(s);
    } else if (desk_run(s) && desk_tell(s, app, t) && s->play.mode != MODE_AUTO) {
        s->play.state = PLAY_PAUSED;
    } else if (stop_at_mark(s)) {
        beeper_play(&app->beeper, BEEP_TICK);
    } else if ((t & STOP_ROUND) != 0 && desk_run(s)) {
        s->play.state = PLAY_PAUSED; /* in any mode: there is something to write */
        beeper_play(&app->beeper, BEEP_CARD);
        desk_round(s);
        if (!run_keep(s)) session_say(s, "%s", tr(S_SV_FAILED));
    } else if (proved) {
        rest_unless_autonomous(s); /* there is something new to do */
        session_tell_proved(s);
        beeper_play(&app->beeper, BEEP_CARD);
    } else if ((t & STOP_ROUND) != 0) {
        rest_unless_autonomous(s); /* time to rewrite */
        round_tell(s);
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (!playback_runs(&s->play)) {
        if (!s->desk.told) {
            session_tell_turn(s);
        }
    } else if (s->play.mode == MODE_SEMI && (t & s->play.stops & ~(unsigned)STOP_SLIP) != 0) {
        s->play.state = PLAY_PAUSED;
        session_say(s, tr(S_AR_PAUSED_BY), a->turn, trigger_reason(t & s->play.stops));
        beeper_play(&app->beeper, BEEP_TICK);
    }
}

void session_step(ArenaSession *s, App *app)
{
    const bool rehearsing = s->desk.trying > 0 || s->desk.tried;
    s->play.state = PLAY_PAUSED;
    desk_rehearsal_end(s);
    session_replay(s, false);
    if (rehearsing || desk_waits(s)) {
        return;
    }
    if (s->by_hand) {
        session_rehearse(s, false);
    }
    if (!session_refresh(s)) {
        tutorial_event(&app->tutorial, TE_BUILD_FAIL);
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    if (s->match.arena.outcome != OUTCOME_RUNNING) {
        session_again(s); /* again, from the start */
    }
    if (desk_waits(s) || desk_warns(s)) {
        return;
    }
    s->play.state = PLAY_STEPPING;
    session_play_turn(s, app);
}

/* The playback of a turn never outlasts the turn. */
static void play_back(ArenaSession *s, const App *app, double dt)
{
    double length = playback_runs(&s->play) ? 0.8 / session_rate(s) : 1.1;
    s->turn_age += dt;
    s->turn_progress = app->settings.reduce_motion || s->turn_age > length ? 1.0 : s->turn_age / length;
}

static void replay_tick(ArenaSession *s, double dt)
{
    int left = s->present.arena.turn - s->replay_turn;
    int due = replay_due(&s->play.clock, dt, session_rate(s), left);
    if (due) session_replay_to(s, s->replay_turn + due);
    s->play.state = due < left ? PLAY_RUNNING : PLAY_PAUSED;
    if (!playback_runs(&s->play)) s->play.clock = 0.0;
}

bool session_go(ArenaSession *s)
{
    if (s->desk.tried) {
        desk_rehearsal_end(s); /* and now for real */
    }
    if (playback_runs(&s->play)) {
        s->play.state = PLAY_PAUSED;
        session_say(s, tr(S_AR_PAUSED_AT), s->match.arena.turn);
        return true;
    }
    if (s->by_hand) {
        session_rehearse(s, false); /* the program takes over */
    }
    if (desk_waits(s) || desk_warns(s)) {
        return true;
    }
    const bool ready = session_refresh(s);
    s->play.state = ready ? PLAY_RUNNING : PLAY_PAUSED;
    s->play.clock = 0.0;
    if (ready && s->play.mode != MODE_MANUAL) {
        session_say(s, "%s", tr(s->play.mode == MODE_AUTO ? S_AR_GOES_ALONE : S_AR_GOES_SEMI));
    }
    return ready;
}

bool session_next_mode(ArenaSession *s)
{
    s->play.mode = (Autonomy)((s->play.mode + 1) % MODE_COUNT);
    s->play.state = PLAY_PAUSED;
    return s->play.mode != MODE_AUTO || s->match.arena.outcome != OUTCOME_RUNNING || session_go(s);
}

void session_tick(ArenaSession *s, App *app, double dt)
{
    s->desk.age += dt;
    play_back(s, app, dt);
    if (!playback_runs(&s->play)) {
        return;
    }
    if (s->replaying) {
        replay_tick(s, dt);
        return;
    }
    s->play.clock += dt;
    for (int k = 0; k < MAX_TURNS_PER_FRAME && playback_runs(&s->play) && live_due(&s->play.clock, session_rate(s)); k++) {
        session_play_turn(s, app);
    }
    live_settle(&s->play.clock, session_rate(s));
}
