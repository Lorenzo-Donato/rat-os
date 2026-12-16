#include "scenes/arena/session.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "arena/scenarios.h"
#include "core/i18n.h"

#define STOP_SEMI (STOP_DAMAGE | STOP_ENEMY | STOP_ERROR | STOP_END)
#define MAX_TURNS_PER_FRAME 8

static const int speeds[] = {1, 2, 4, 8, 20};
#define SPEED_COUNT ((int)(sizeof speeds / sizeof speeds[0]))

void session_init(ArenaSession *s)
{
    memset(s, 0, sizeof *s);
    bot_init(&s->bot);
    s->project = project_arena();
    s->play.speed = 1;
    s->play.mode = MODE_MANUAL;
    session_restart(s, ARENA_DEFAULT_SEED);
}

void session_free(ArenaSession *s)
{
    tabs_free(&s->tabs);
    bot_free(&s->bot);
}

void session_say(ArenaSession *s, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s->status, sizeof s->status, fmt, ap);
    va_end(ap);
}

bool session_sync(ArenaSession *s)
{
    const Tab *failed = NULL;
    WtError e = tabs_sync(&s->tabs, &s->project->wt, &failed);
    if (e != WT_OK) {
        session_say(s, "%s: %s", failed->path, wt_error_text(e));
    }
    return e == WT_OK;
}

bool session_save(ArenaSession *s, bool quiet)
{
    if (!session_sync(s)) {
        return false;
    }
    if (!project_save(s->project)) {
        session_say(s, "%s", tr(S_AR_SAVE_FAIL));
        return false;
    }
    if (!quiet) {
        session_say(s, "%s", tr(S_AR_SAVED));
    }
    return true;
}

bool session_build(ArenaSession *s)
{
    session_sync(s);
    project_save(s->project);
    bool ok = bot_build(&s->bot, &s->project->wt);
    s->build_number++;
    if (ok) {
        session_say(s, tr(S_AR_NEW_BUILD), s->build_number, s->match.arena.turn + 1);
    } else {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&s->bot.result.diag, "arena", line, sizeof line);
        session_say(s, "%s", line);
    }
    return ok;
}

void session_restart(ArenaSession *s, uint32_t seed)
{
    match_restart(&s->match, &scenario_migalhas, seed, s->build_number);
    s->play.running = false;
    s->play.clock = 0.0;
}

int playback_rate(const Playback *p)
{
    return speeds[p->speed];
}

void playback_faster(Playback *p)
{
    if (p->speed + 1 < SPEED_COUNT) {
        p->speed++;
    }
}

void playback_slower(Playback *p)
{
    if (p->speed > 0) {
        p->speed--;
    }
}

static const char *trigger_reason(unsigned t)
{
    if (t & STOP_END) return tr(S_AR_WHY_END);
    if (t & STOP_ERROR) return tr(S_AR_WHY_ERROR);
    if (t & STOP_DAMAGE) return tr(S_AR_WHY_DAMAGE);
    return tr(S_AR_WHY_ENEMY);
}

void session_play_turn(ArenaSession *s, App *app)
{
    const Arena *a = &s->match.arena;
    if (a->outcome != OUTCOME_RUNNING) {
        s->play.running = false;
        return;
    }
    if (!s->bot.ok && !session_build(s)) {
        s->play.running = false;
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    unsigned t = match_play_turn(&s->match, &s->bot);
    tutorial_event(&app->tutorial, TE_TURN);
    if (a->outcome != OUTCOME_RUNNING) {
        bool won = a->outcome == OUTCOME_WON;
        s->play.running = false;
        session_say(s, "%s", tr(won ? S_AR_R07_WON : S_AR_R07_LOST));
        beeper_play(&app->beeper, won ? BEEP_TICK : BEEP_FAULT);
    } else if (s->play.mode == MODE_SEMI && (t & STOP_SEMI) != 0) {
        s->play.running = false;
        session_say(s, tr(S_AR_PAUSED_BY), a->turn, trigger_reason(t));
        beeper_play(&app->beeper, BEEP_TICK);
    }
}

void session_tick(ArenaSession *s, App *app, double dt)
{
    if (!s->play.running) {
        return;
    }
    s->play.clock += dt;
    double interval = 1.0 / playback_rate(&s->play);
    for (int k = 0; k < MAX_TURNS_PER_FRAME && s->play.running && s->play.clock >= interval; k++) {
        s->play.clock -= interval;
        session_play_turn(s, app);
    }
}
