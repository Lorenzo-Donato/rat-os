/* F1 Operations: the keys. */
#include <stdio.h>
#include <stdlib.h>

#include "app/keys.h"
#include "arena/fields.h"
#include "arena/match_save.h"
#include "battle/difficulty.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "guide/guide.h"
#include "guide/trail.h"
#include "scenes/arena/board.h"
#include "scenes/arena/code.h"
#include "scenes/arena/director.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/ops_parts.h"
#include "scenes/arena/replay.h"
#include "scenes/arena/setup.h"
#include "scenes/arena/ui.h"
#include "scenes/game.h"
#include "scenes/mentor_view.h"
#include "scenes/scenes.h"
#include "story/story.h"
#include "term/split.h"

/* --- input ------------------------------------------------------------------ */

static void ops_restart_match(ArenaSession *s, uint32_t seed)
{
    if (s->match.arena.outcome != OUTCOME_RUNNING && seed == s->match.start.seed) {
        session_again(s);
    } else {
        session_restart(s, seed);
        session_say(s, tr(S_AR_RESTARTED), s->match.start.seed);
    }
    ops_view.log_scroll = 0;
}

/* Ctrl and a letter belongs to the editor. */
static bool letter(int key)
{
    return IsKeyPressed(key) && !key_ctrl();
}

void ops_look_at_rat(const ArenaSession *s)
{
    ops_view.look.cur_x = s->match.arena.units[s->rat].x;
    ops_view.look.cur_y = s->match.arena.units[s->rat].y;
    ops_view.placed = true;
    ops_view.field = s->field;
}

static void ops_look_keys(ArenaSession *s, App *app)
{
    if (letter(KEY_V)) {
        ops_view.look.view = (BoardView)((ops_view.look.view + 1) % VIEW_COUNT);
    }
    if (letter(KEY_Z)) {
        ops_view.look.zoom = (Zoom)((ops_view.look.zoom + 1) % ZOOM_COUNT);
    }
    if (key_focus()) {
        ops_view.wide = !ops_view.wide;
        ops_view.legend = false;
    }
    if (IsKeyPressed(KEY_TAB)) {
        session_next_rat(s);
        director_yield(s);
        ops_look_at_rat(s);
    }
    if (letter(KEY_H)) {
        session_replay(s, !s->replaying);
    }
    if (letter(KEY_L)) {
        ops_view.legend = !ops_view.legend;
        ops_view.wide = ops_view.wide && !ops_view.legend;
    }
    if (letter(KEY_P) && !tour_holds(app)) {
        ops_view.picker = !ops_view.picker;
        if (ops_view.picker) {
            s->play.state = PLAY_PAUSED;
            ops_view.pick_row = 0;
            tutorial_event(&app->tutorial, TE_ARENA_PICKER);
        }
        return;
    }
    if (letter(KEY_G) && !tour_holds(app)) {
        beeper_play(&app->beeper, BEEP_TICK);
        guide_open(app, GUIDE_MOD_ARENA, false);
        return;
    }
    if (letter(KEY_B) && !tour_holds(app)) {
        if (story_active() >= 0) {
            story_set_active(-1);
            arena_open_battle(app);
        } else if (session_battle(s)) {
            setup_open(s);
        } else {
            arena_open_battle(app);
        }
    }
}

const unsigned ops_stop_flags[STOP_CHOICES] = {STOP_ERROR, STOP_DAMAGE, STOP_ENEMY, STOP_REFUSED, STOP_DEPLETED, STOP_DELIVERED};

static void ops_pace_keys(ArenaSession *s)
{
    int ch;
    while ((ch = key_char()) != 0) {
        if (ch == '+' || ch == '=') {
            playback_faster(&s->play);
        } else if (ch == '-') {
            playback_slower(&s->play);
        } else if (ch >= '1' && ch < '1' + STOP_CHOICES && s->play.mode == MODE_SEMI) {
            s->play.stops ^= ops_stop_flags[ch - '1'];
        }
    }
}

/* Only an explicit reset replaces the project. F5 and retries keep edits. */
static void ops_restart_field(ArenaSession *s, App *app)
{
    if (!session_sync(s)) {
        s->unsaved = true;
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    int version = project_restart_field(s->project, s->field);
    if (version < 0) {
        session_say(s, "%s", tr(S_AR_RESET_FAIL));
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    tabs_free(&s->tabs);
    s->breaks = (Breaks){0};
    s->stop_step = 0;
    s->hint_level = 0;
    code_open_task(s, "bot.c");
    if (!session_build(s)) return;
    if (!field_at(s->field)->lesson) session_restart(s, s->match.start.seed);
    ops_view.log_scroll = 0;
    ops_look_at_rat(s);
    if (version) session_say(s, tr(S_AR_RESET_VERSION), version);
    else session_say(s, "%s", tr(S_AR_RESET_DONE));
    beeper_play(&app->beeper, BEEP_TICK);
}

/* In a lesson the hint shows in the objective's panel. A battle has no room
 * there, and its hints change with the round: R-07's screen has them. */
static void more_help(ArenaSession *s, App *app)
{
    s->play.state = PLAY_PAUSED;
    if (session_battle(s)) {
        mentor_open(app, MENTOR_HINT);
        return;
    }
    s->hint_level = mentor_more(session_subject(s), s->hint_level);
    ops_view.hint_scroll = 0;
    ops_view.wide = false;
}

static void ops_turn_keys(ArenaSession *s, App *app)
{
    if (letter(KEY_E)) {
        if (desk_run(s)) {
            desk_rehearse(s, app);
        } else {
            session_rehearse(s, !s->by_hand);
        }
    }
    if (letter(KEY_C) && !tour_holds(app)) {
        studio_open_trail(app, trail_of(STAGE_FIELD, s->field));
    }
    if (s->by_hand) {
        if (IsKeyPressed(KEY_SPACE)) {
            session_drive(s, app, -1);
        }
    } else if (IsKeyPressed(KEY_SPACE) || key_enter()) {
        if (s->match.arena.outcome != OUTCOME_RUNNING && !s->desk.tried) {
            ops_restart_match(s, s->match.start.seed);
        } else if (s->play.mode == MODE_MANUAL) {
            session_step(s, app);
        } else if (!session_go(s)) {
            beeper_play(&app->beeper, BEEP_FAULT);
        }
    }
    if (letter(KEY_M)) {
        if (!session_next_mode(s)) {
            beeper_play(&app->beeper, BEEP_FAULT);
        }
    }
    if (letter(KEY_D)) {
        more_help(s, app);
    }
    if (letter(KEY_R) && !desk_holds(s)) {
        if (session_battle(s) || s->by_hand || key_shift()) ops_restart_match(s, s->match.start.seed);
        else ops_restart_field(s, app);
    }
    if (letter(KEY_N) && !desk_holds(s)) {
        ops_restart_match(s, s->match.start.seed + 1);
    }
}

static void ops_cursor_keys(const Arena *a)
{
    if (key_alt()) return; /* page keys */
    if (key_hit(KEY_LEFT) && ops_view.look.cur_x > 0) ops_view.look.cur_x--;
    if (key_hit(KEY_RIGHT) && ops_view.look.cur_x < a->w - 1) ops_view.look.cur_x++;
    if (key_hit(KEY_UP) && ops_view.look.cur_y > 0) ops_view.look.cur_y--;
    if (key_hit(KEY_DOWN) && ops_view.look.cur_y < a->h - 1) ops_view.look.cur_y++;
}

static void ops_drive_keys(ArenaSession *s, App *app)
{
    static const int keys[DIR_COUNT] = {KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT}; /* like Dir */
    for (int d = 0; d < DIR_COUNT && !key_alt(); d++) {
        if (key_hit(keys[d])) {
            session_drive(s, app, d);
            return;
        }
    }
}

static void ops_picker_input(ArenaSession *s, App *app)
{
    int total = 2 + field_count(); /* 0: free battle, 1: story mode, 2..: standalone tactical drills */
    if (IsKeyPressed(KEY_ESCAPE) || letter(KEY_P)) {
        ops_view.picker = false;
    } else if (key_hit(KEY_UP) && ops_view.pick_row > 0) {
        ops_view.pick_row--;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_hit(KEY_DOWN) && ops_view.pick_row + 1 < total) {
        ops_view.pick_row++;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        ops_view.picker = false;
        beeper_play(&app->beeper, BEEP_TICK);
        if (ops_view.pick_row == 0) {
            arena_open_practice(app);
        } else if (ops_view.pick_row == 1) {
            story_set_active(-1);
            app->next_scene = SCENE_STORY;
        } else {
            arena_open_field(app, ops_view.pick_row - 2);
        }
    }
    (void)s;
    key_discard_text();
}

void ops_picker_draw(Grid *g)
{
    const Style *st = arena_styles();
    Lang lang = i18n_lang();
    int total = 2 + field_count();
    int w = g->cols - 8;
    int h = g->rows - 4;
    int x = 4, y = 2;
    grid_window(g, x, y, w, h, tr(S_PR_TITLE), BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, x + 2, y + 1, tr(S_PR_INTRO), w - 4, st[ST_WARM]);
    int rows = h - 4;
    int first = ops_view.pick_row - rows / 2;
    if (first > total - rows) first = total - rows;
    if (first < 0) first = 0;
    for (int i = first; i < total && i < first + rows; i++) {
        int ry = y + 3 + (i - first);
        bool sel = (i == ops_view.pick_row);
        Style row_st = sel ? st[ST_SEL] : (i < 2 ? st[ST_TEXT] : st[ST_FRAME]);
        grid_hline(g, x + 2, ry, w - 4, ' ', row_st);
        char line[160];
        if (i == 0) {
            snprintf(line, sizeof line, " [A] %s", tr(S_PR_FREE_BATTLE));
        } else if (i == 1) {
            snprintf(line, sizeof line, " [H] %s", tr(S_PR_STORY_MODE));
        } else {
            const ArenaField *f = field_at(i - 2);
            snprintf(line, sizeof line, " %2d. %s — %s", i - 1, f->title[lang], f->brief[lang]);
        }
        grid_print_n(g, x + 2, ry, line, w - 4, row_st);
    }
}

/* The page keys turn what does not fit: the objective of a field first, and
 * the events with Shift or in a battle. */
static void page_keys(const ArenaSession *s)
{
    const bool field = !session_battle(s) && !s->match.arena.run;
    if (field && ops_view.hint_more && !key_shift()) {
        ops_view.hint_scroll += reading_delta(3);
        if (ops_view.hint_scroll < 0) ops_view.hint_scroll = 0;
    } else {
        ops_view.log_scroll -= reading_delta(ops_view.log_rows > 1 ? ops_view.log_rows - 1 : 1);
    }
}

void ops_input(ArenaSession *s, App *app)
{
    if (ops_view.picker) {
        ops_picker_input(s, app);
        return;
    }
    if (setup_is_open()) {
        setup_input(s, app);
        return;
    }
    if (key_ctrl() && IsKeyPressed(KEY_J)) {
        const Match *game = s->replaying ? &s->present : &s->match;
        if (game->arena.outcome == OUTCOME_RUNNING || s->desk.tried) {
            session_say(s, "%s", tr(S_EXPORT_WAIT));
            return;
        }
        char path[SAVE_PATH_BYTES];
        size_t bytes = match_export(game, NULL, 0);
        char *text = bytes ? malloc(bytes + 1) : NULL;
        bool ok = text && save_file_path("replay.txt", path, sizeof path) &&
                  match_export(game, text, bytes + 1) == bytes && file_write_record(path, text);
        free(text);
        session_say(s, "%s", tr(ok ? S_EXPORT_OK : S_EXPORT_FAIL));
        return;
    }
    ops_look_keys(s, app);
    if (setup_is_open() || app->next_scene != app->scene) {
        return;
    }
    if (s->replaying) {
        replay_keys(s, app);
        ops_pace_keys(s);
        return;
    }
    ops_turn_keys(s, app);
    ops_pace_keys(s);
    if (s->by_hand) {
        ops_drive_keys(s, app);
    } else {
        ops_cursor_keys(&s->match.arena);
    }
    page_keys(s);
}
