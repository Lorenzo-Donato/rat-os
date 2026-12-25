#include "scenes/arena/run_desk.h"

#include <stdio.h>
#include <string.h>

#include "arena/run_files.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "scenes/arena/code_parts.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/session.h"
#include "scenes/arena/waste_view.h"

bool desk_run(const ArenaSession *s)
{
    return s->match.arena.run;
}

/* --- files ------------------------------------------------------------------------ */

void desk_sync(ArenaSession *s)
{
    RunFiles files;
    Worktree *wt = &s->project->wt;
    if (!session_sync(s)) {
        return;
    }
    const bool fits = run_files_sync(wt, &s->match.arena, level_rules(level_now())->code, &files);
    char shelved[WT_PATH_BYTES] = "";
    if (s->match.arena.turn == 0) {
        run_files_unlock(wt, &s->match.arena, &files);
        snprintf(shelved, sizeof shelved, "%s", files.shelved);
    }
    tabs_reload(&s->tabs, wt);
    s->desk.returned = files.returned;
    snprintf(s->desk.module_file, sizeof s->desk.module_file, "%.39s", files.opened[1]);
    s->unsaved = !project_save(s->project);
    session_build(s); /* so that nothing plays with words it no longer has */
    if (!fits) {
        session_say(s, "%s", tr(S_RN_NO_ROOM));
    } else if (shelved[0] != 0) {
        session_say(s, tr(S_RN_SHELVED), shelved);
    } else if (s->bot.ok) {
        s->status[0] = 0;
    }
}

bool desk_file_live(const ArenaSession *s, const char *file, LiveCode *out)
{
    static char given[LANG_COUNT][WT_FILE_MAX + 1];
    static char text[WT_FILE_MAX + 1];
    const Arena *a = &s->match.arena;
    const char *now = session_text(s, file);
    if (now == NULL) {
        return false;
    }
    snprintf(text, sizeof text, "%s", now);
    *out = (LiveCode){.text = text, .checked = true};
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        if (!run_file_given(a, level_rules(level_now())->code, file, (Lang)lang, given[lang], sizeof given[lang])) {
            return false;
        }
        out->starter[lang] = given[lang];
    }
    session_traced(s, file, session_stale(s), out);
    out->judged = strcmp(file, RUN_TASK_FILE) == 0;
    out->proved = &s->proved;
    if (out->judged && a->colony[SIDE_COLONY].run.solved > 0) {
        out->proof = PROOF_PASSED;
    }
    return true;
}

/* Adds the file if it still asks for something. */
static int add_pending(const ArenaSession *s, const char *file, DeskTodo out[DESK_FILES], int n)
{
    LiveCode live;
    Todo todos[TODO_MOST];
    const Todo *open = desk_file_live(s, file, &live) ? live_open(todos, live_todos(&live, todos)) : NULL;
    if (open == NULL || n >= DESK_FILES) {
        return n;
    }
    out[n] = (DeskTodo){file, *open};
    return n + 1;
}

int desk_pending(const ArenaSession *s, DeskTodo out[DESK_FILES])
{
    int n = add_pending(s, RUN_TASK_FILE, out, 0);
    for (int m = MOD_NONE + 1; m < MOD_COUNT && n < DESK_FILES - 1; m++) {
        if (module_owned(&s->match.arena, SIDE_COLONY, (Module)m)) {
            n = add_pending(s, module_file((Module)m), out, n);
        }
    }
    return add_pending(s, "bot.c", out, n);
}

bool desk_holds(ArenaSession *s)
{
    const int turn = s->match.arena.turn;
    if (s->desk.leaving == turn || !session_under_way(s)) { /* under way, turn is never 0 */
        return false;
    }
    s->desk.leaving = turn;
    session_say(s, tr(S_RN_GIVE_UP), turn);
    return true;
}

bool desk_warns(ArenaSession *s)
{
    DeskTodo files[DESK_FILES];
    const Arena *a = &s->match.arena;
    if (s->desk.warned || !desk_run(s) || a->turn % a->round_every != 0 || desk_pending(s, files) == 0) {
        return false;
    }
    s->desk.warned = true;
    session_say(s, tr(S_RN_STILL_TODO), files[0].path);
    return true;
}

/* --- pages ------------------------------------------------------------------------- */

static void open_page(RunDesk *d, DeskPage page)
{
    d->page = page;
    d->card = 1;
    d->age = 0.0;
}

void desk_begin(ArenaSession *s)
{
    s->desk = (RunDesk){0};
    if (desk_run(s)) {
        run_forget(); /* the one before this, if it was left in the middle */
        desk_sync(s);
        desk_round(s);
    }
}

/* What to look at before writing again: where the last round was lost. */
static void tell_losses(ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    char text[200];
    if (a->turn > 0 && waste_worst(s, a->turn - a->round_every + 1, a->turn, text, sizeof text)) {
        session_say(s, tr(S_WV_LAST_ROUND), text);
    }
}

void desk_round(ArenaSession *s)
{
    RunDesk *d = &s->desk;
    d->warned = false;
    d->rehearsed = 0;
    s->status[0] = 0;
    if (s->match.arena.round > 0 && !run_offered(&s->match.arena, SIDE_COLONY)) {
        desk_sync(s); /* no cards this time, but another task */
    }
    d->read = s->match.arena.round;
    desk_waits(s);
    tell_losses(s);
}

bool desk_waits(ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    if (!desk_run(s) || a->outcome != OUTCOME_RUNNING || s->replaying || s->desk.trying > 0 || s->desk.tried) {
        return false;
    }
    if (run_offered(a, SIDE_COLONY)) {
        open_page(&s->desk, DESK_CARDS);
    } else if (s->desk.read <= a->round) {
        open_page(&s->desk, DESK_TASK);
    } else {
        return false;
    }
    s->play.state = PLAY_PAUSED;
    return true;
}

void desk_skip(ArenaSession *s)
{
    s->desk.page = DESK_CLOSED;
    s->desk.read = s->match.arena.round + 1;
}

bool desk_take(ArenaSession *s, int card)
{
    if (!match_pick(&s->match, card)) {
        return false;
    }
    desk_sync(s);
    open_page(&s->desk, DESK_TASK);
    return true;
}

void desk_read(ArenaSession *s)
{
    desk_skip(s);
    if (s->desk.module_file[0] != 0) {
        session_say(s, tr(s->desk.returned ? S_RN_WRITE_BOTH_AGAIN : S_RN_WRITE_BOTH), s->desk.module_file);
    } else {
        session_say(s, "%s", tr(S_RN_WRITE));
    }
}

/* --- rehearsing ---------------------------------------------------------------------- */

static Intent my_last[ARENA_MAX_UNITS];
static Intent their_last[ARENA_MAX_UNITS];
static Intent ally_last[ARENA_MAX_UNITS];

int desk_rehearsals_left(const ArenaSession *s)
{
    const int left = level_rules(level_now())->rehearsals - s->desk.rehearsed;
    return left > 0 ? left : 0;
}

int desk_rehearsal_turns(const ArenaSession *s)
{
    return s->match.arena.round_every * 3 / 4;
}

void desk_rehearse(ArenaSession *s, App *app)
{
    if (!desk_run(s) || s->replaying || s->match.arena.outcome != OUTCOME_RUNNING || desk_waits(s)) {
        return;
    }
    desk_rehearsal_end(s);
    if (desk_rehearsals_left(s) == 0) {
        session_say(s, "%s", tr(S_RN_NO_REHEARSAL));
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    if (!session_refresh(s)) {
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    s->present = s->match;
    memcpy(my_last, s->bot.last, sizeof my_last);
    memcpy(their_last, s->foe.last, sizeof their_last);
    memcpy(ally_last, s->ally.last, sizeof ally_last);
    s->desk.rehearsed++;
    s->desk.trying = desk_rehearsal_turns(s);
    s->play.state = PLAY_RUNNING;
    s->play.clock = 0.0;
    session_say(s, tr(S_RN_REHEARSING), s->desk.trying);
}

static void tell_result(ArenaSession *s)
{
    const Arena *a = &s->match.arena;
    const RunSide *us = &a->colony[SIDE_COLONY].run;
    const RunSide *before = &s->present.arena.colony[SIDE_COLONY].run;
    const int turns = a->turn - s->present.arena.turn;
    const int bytes = a->colony[SIDE_COLONY].stored - s->present.arena.colony[SIDE_COLONY].stored;
    int of;
    const int done = task_progress(a, SIDE_COLONY, &of);
    if (us->rounds != before->rounds) {
        session_say(s, tr(S_RN_REHEARSED_SOLVED), turns, bytes, s->present.arena.turn);
    } else if (a->task.kind == TASK_RAIN) {
        session_say(s, tr(S_RN_REHEARSED_RAIN), turns, us->slips - before->slips, bytes, s->present.arena.turn);
    } else {
        session_say(s, tr(S_RN_REHEARSED), turns, done, of, us->slips - before->slips, bytes, s->present.arena.turn);
    }
}

void desk_rehearsal_turn(ArenaSession *s, App *app)
{
    const Programs programs = session_programs(s);
    const unsigned t = match_play_turn(&s->match, &programs);
    s->turn_age = 0.0;
    if (!s->match.arena.units[s->rat].alive) {
        session_next_rat(s);
    }
    if ((t & STOP_SLIP) != 0) {
        beeper_play(&app->beeper, BEEP_FAULT);
    } else if ((t & STOP_SOLVED) != 0) {
        beeper_play(&app->beeper, BEEP_SEAL);
    }
    s->desk.trying--;
    if (s->desk.trying == 0 || (t & (STOP_END | STOP_ROUND | STOP_SOLVED)) != 0) {
        s->desk.trying = 0;
        s->desk.tried = true;
        s->play.state = PLAY_PAUSED;
        tell_result(s);
    }
}

void desk_rehearsal_end(ArenaSession *s)
{
    if (s->desk.trying == 0 && !s->desk.tried) {
        return;
    }
    s->desk.trying = 0;
    s->desk.tried = false;
    s->match = s->present;
    memcpy(s->bot.last, my_last, sizeof my_last);
    memcpy(s->foe.last, their_last, sizeof their_last);
    memcpy(s->ally.last, ally_last, sizeof ally_last);
    s->play.state = PLAY_PAUSED;
    s->turn_age = 1000.0;
    session_say(s, tr(S_RN_BACK), s->match.arena.turn);
}

/* --- telling ---------------------------------------------------------------------------- */

static const ArenaEvent *event_of(const Match *m, EventKind kind, Side side)
{
    for (int i = 0; i < m->log.count; i++) {
        if (m->log.events[i].kind == kind && m->log.events[i].side == side) {
            return &m->log.events[i];
        }
    }
    return NULL;
}

bool desk_tell(ArenaSession *s, App *app, unsigned triggers)
{
    const Match *m = &s->match;
    char text[220];
    const ArenaEvent *theirs = event_of(m, EV_SOLVED, SIDE_RIVAL);
    const ArenaEvent *ours = event_of(m, EV_SOLVED, SIDE_COLONY);
    const ArenaEvent *slip = event_of(m, EV_SLIP, SIDE_COLONY);
    s->desk.told = ours != NULL || slip != NULL || theirs != NULL;
    if (ours != NULL) {
        session_say(s, tr(S_RN_SOLVED), ours->value);
        beeper_play(&app->beeper, BEEP_SEAL);
    } else if (slip != NULL) {
        arena_event_text(&m->arena, slip, text, sizeof text);
        session_say(s, tr(S_RN_SLIPPED), m->arena.turn, text);
        beeper_play(&app->beeper, BEEP_FAULT);
    } else if (theirs != NULL) {
        session_say(s, tr(S_RN_THEY_SOLVED), s->foe_name);
        beeper_play(&app->beeper, BEEP_BOOT);
    } else if (event_of(m, EV_MARK, SIDE_COLONY) != NULL || event_of(m, EV_PROOF, SIDE_COLONY) != NULL) {
        beeper_play(&app->beeper, BEEP_TICK);
    }
    return slip != NULL && (triggers & s->play.stops & STOP_SLIP) != 0;
}
