#include "scenes/arena/replay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/keys.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "scenes/arena/ui.h"

/* --- walking the turns --------------------------------------------------------- */

/* Where to open: a lost battle, at the turn that decided it. */
static int first_shown(const ArenaSession *s)
{
    const bool lost = session_battle(s) && s->present.arena.outcome == OUTCOME_LOST_RIVAL;
    const int turning = lost ? chronicle_turning(&s->story) : 0;
    return turning > 0 ? turning : s->present.arena.turn;
}

void session_replay(ArenaSession *s, bool on)
{
    const Programs programs = session_programs(s);
    desk_rehearsal_end(s);
    if (on && !s->replaying && s->match.arena.turn == 0) {
        session_say(s, "%s", tr(S_BT_NO_REPLAY));
        return;
    }
    if (on && !s->replaying) {
        s->present = s->match;
        s->play.state = PLAY_PAUSED;
        s->replaying = true;
        rewind_enter(&s->rewind, &programs);
        session_replay_to(s, first_shown(s));
    } else if (!on && s->replaying) {
        s->match = s->present;
        s->replaying = false;
        s->status[0] = 0;
        rewind_leave(&s->rewind, &programs);
    }
}

void session_replay_to(ArenaSession *s, int turn)
{
    const int last = s->present.arena.turn;
    const Programs programs = session_programs(s);
    s->replay_turn = turn < 0 ? 0 : turn > last ? last : turn;
    rewind_to(&s->rewind, &s->present, s->replay_turn, &programs, &s->match);
    if (!s->match.arena.units[s->rat].alive) {
        session_next_rat(s);
    }
    s->turn_age = 0.0;
    session_say(s, tr(S_BT_REPLAY), s->replay_turn, last);
}

/* --- taking a round up again ------------------------------------------------------ */

static int round_start(const Arena *a, int turn)
{
    return a->round_every > 0 ? turn - turn % a->round_every : turn;
}

/* The match goes on from the start of the round being seen, with the code
 * as it is now. Beyond what the level allows, and after a win, it is
 * practice: nothing is recorded. */
static void take_up(ArenaSession *s, App *app)
{
    if (session_solo(s)) { /* the program is on its own */
        session_say(s, "%s", tr(S_AU_NO_RETAKE));
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    const int at = round_start(&s->match.arena, s->replay_turn);
    const int allowed = level_rules(level_now())->retakes;
    if (!session_refresh(s)) {
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    const bool won = s->present.arena.outcome == OUTCOME_WON;
    session_replay_to(s, at);
    memcpy(s->bot.last, s->rewind.bot.last, sizeof s->bot.last);
    s->replaying = false; /* the past is the present now: nothing to put back */
    match_forget_picks(&s->match, at);
    rewind_cut(&s->rewind, at);
    chronicle_cut(&s->story, at);
    waste_cut(&s->waste, &s->match.arena);
    reactions_cut(&s->told, at);
    ledger_rebuild(&s->ledger, &s->match);
    s->practice = s->practice || won || s->retakes >= allowed;
    s->retakes++;
    s->turn_age = 1000.0;
    s->play.state = PLAY_PAUSED;
    if (s->practice) {
        session_say(s, tr(S_RW_PRACTICE), at);
    } else {
        session_say(s, tr(S_RW_TAKEN), at, allowed - s->retakes);
    }
    beeper_play(&app->beeper, BEEP_TICK);
    if (desk_run(s)) {
        desk_sync(s);
        desk_round(s);
    }
}

/* --- input -------------------------------------------------------------------------- */

void replay_keys(ArenaSession *s, App *app)
{
    const int turns = (key_hit(KEY_RIGHT) && !key_alt()) - (key_hit(KEY_LEFT) && !key_alt()) + 10 * key_page();
    const int moments = (key_hit(KEY_DOWN) && !key_alt()) - (key_hit(KEY_UP) && !key_alt());
    if (turns != 0) {
        session_replay_to(s, s->replay_turn + turns);
    } else if (moments != 0) {
        session_replay_to(s, chronicle_moment(&s->story, s->replay_turn, moments));
    }
    if (IsKeyPressed(KEY_HOME)) session_replay_to(s, 0);
    if (IsKeyPressed(KEY_END)) session_replay_to(s, s->present.arena.turn);
    if (IsKeyPressed(KEY_SPACE)) {
        s->play.state = !playback_runs(&s->play) && s->replay_turn < s->present.arena.turn ? PLAY_RUNNING : PLAY_PAUSED;
        s->play.clock = 0.0;
    }
    if (IsKeyPressed(KEY_R) && !key_ctrl() && session_battle(s)) {
        take_up(s, app);
    }
}

/* --- the panel ----------------------------------------------------------------------- */

/* The turn a column of the curve stands for: the last of its share. */
static int turn_at(const Chronicle *c, int column, int columns)
{
    return c->last * (column + 1) / columns;
}

static int column_of(const Chronicle *c, int turn, int columns)
{
    for (int k = 0; k < columns; k++) {
        if (turn_at(c, k, columns) >= turn) {
            return k;
        }
    }
    return columns - 1;
}

/* Ahead goes up and behind goes down, in two heights each. */
static void draw_curve(const Chronicle *c, Grid *g, int x, int y, int columns)
{
    int most = 1;
    for (int t = 0; t <= c->last; t++) {
        most = abs(chronicle_lead(c, t)) > most ? abs(chronicle_lead(c, t)) : most;
    }
    for (int k = 0; k < columns; k++) {
        const int lead = chronicle_lead(c, turn_at(c, k, columns));
        const bool tall = abs(lead) * 2 > most;
        grid_put(g, x + k, y, lead > 0 ? (tall ? 0x2588 : 0x2584) : ' ', arena_ink(PAL_AMBER));
        grid_put(g, x + k, y + 1, lead < 0 ? (tall ? 0x2588 : 0x2580) : 0xB7, arena_ink(lead < 0 ? PAL_FAULT : PAL_DIM));
    }
}

static uint32_t mark_glyph(unsigned marks, PaletteIndex *color)
{
    *color = PAL_FAULT;
    if (marks & MARK_FAULT) return '!';
    if (marks & MARK_RUIN) return '#';
    if (marks & MARK_LOSS) return 0x2020; /* † */
    *color = PAL_AMBER;
    if (marks & MARK_HEAT) return 0x2248; /* ≈ */
    *color = PAL_SIGNAL;
    if (marks & MARK_STRIKE) return '*';
    *color = PAL_PHOSPHOR;
    return marks & MARK_ROUND ? 0x2502 : ' ';
}

static void draw_marks(const ArenaSession *s, Grid *g, int x, int y, int columns)
{
    const Chronicle *c = &s->story;
    int t = 0;
    for (int k = 0; k < columns; k++) {
        unsigned marks = 0;
        for (; t <= turn_at(c, k, columns); t++) {
            marks |= c->at[t].marks;
        }
        PaletteIndex color;
        uint32_t glyph = mark_glyph(marks, &color);
        grid_put(g, x + k, y, glyph, arena_ink(color));
    }
    const int here = x + column_of(c, s->replay_turn, columns);
    const Cell *under = grid_at(g, here, y);
    grid_put(g, here, y, under != NULL && under->cp != ' ' ? under->cp : 0x2502, arena_stamp(PAL_SIGNAL));
}

/* What makes this turn one to stop at. */
static const char *moment_text(const ArenaSession *s)
{
    const unsigned marks = s->story.at[s->replay_turn].marks;
    if (session_over(s) && s->replay_turn > 0 && s->replay_turn == chronicle_turning(&s->story)) return tr(S_RW_TURNING);
    if (marks & MARK_FAULT) return tr(S_RW_FAULT);
    if (marks & MARK_RUIN) return tr(S_RW_RUIN);
    if (marks & MARK_LOSS) return tr(S_RW_LOSS);
    if (marks & MARK_HEAT) return tr(S_RW_HEAT);
    if (marks & MARK_ROUND) return tr(S_RW_ROUND);
    return "";
}

static void reason_text(const Reason *r, char *out, size_t size)
{
    static const StrId behind[WHY_EVEN] = {S_WHY_FAULTS, S_WHY_LOSSES, S_WHY_PRODUCED, S_WHY_GATHERED, S_WHY_WASTED};
    static const StrId ahead[WHY_EVEN] = {S_WHY_FAULTS_OK, S_WHY_LOSSES_OK, S_WHY_PRODUCED_OK, S_WHY_GATHERED_OK, S_WHY_WASTED_OK};
    if (r->why == WHY_EVEN) {
        snprintf(out, size, "%s", tr(S_WHY_EVEN));
    } else {
        snprintf(out, size, tr(r->ahead ? ahead[r->why] : behind[r->why]), r->mine, r->theirs);
    }
}

void replay_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Chronicle *c = &s->story;
    const Arena *a = &s->match.arena;
    const int every = a->round_every;
    const int turn = s->replay_turn;
    const int from = turn > 0 ? round_start(a, turn - 1) : 0; /* the turn that ends a round belongs to it */
    const int to = every > 0 && from + every < c->last ? from + every : c->last;
    char line[240];
    snprintf(line, sizeof line, tr(S_RW_TITLE), turn, c->last, every > 0 ? from / every + 1 : 1,
             desk_run(s) ? task_name(a->task.kind) : round_name(c->at[from].round));
    grid_window(g, x, y, w, h, line, BOX_SINGLE, st[ST_WARM]);
    const int inner = w - 4;
    if (session_over(s)) {
        draw_curve(c, g, x + 2, y + 1, inner);
    } else {
        grid_print_wrapped(g, x + 2, y + 1, inner, 2, tr(S_RW_NO_CURVE), st[ST_DIM]);
    }
    draw_marks(s, g, x + 2, y + 3, inner);
    if (session_over(s)) {
        const Standing *now = c->at[turn].side;
        snprintf(line, sizeof line, tr(S_RW_SCORE), now[SIDE_COLONY].score, now[SIDE_RIVAL].score, chronicle_lead(c, turn), moment_text(s));
        grid_print_n(g, x + 2, y + 4, line, inner, st[ST_TEXT]);
        const Reason r = chronicle_reason(c, from, to);
        char why[160];
        reason_text(&r, why, sizeof why);
        snprintf(line, sizeof line, tr(S_RW_REASON), from, to, r.lead, why);
        grid_print_wrapped(g, x + 2, y + 5, inner, h - 6, line, st[r.ahead ? ST_WARM : ST_FAULT]);
    } else {
        grid_print_n(g, x + 2, y + 4, moment_text(s), inner, st[ST_TEXT]);
    }
}
