#include "scenes/arena/ops.h"

#include <stdlib.h>
#include "core/saves.h"
#include "core/files.h"
#include "arena/match_save.h"
#include <stdio.h>

#include "scenes/arena/code.h"
#include "arena/fields.h"
#include "app/keys.h"
#include "core/difficulty.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/arena/bench_view.h"
#include "scenes/arena/board.h"
#include "scenes/arena/director.h"
#include "scenes/arena/replay.h"
#include "scenes/arena/report.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/setup.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/side_panels.h"
#include "scenes/arena/ui.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/split.h"

typedef struct {
    bool placed;        /* the cursor started on the nest */
    int field;          /* where it was placed */
    BoardLook look;
    int log_scroll, hint_scroll;
    int log_turn, log_count, log_rows;
    bool finished;
    bool wide;          /* the map takes the screen */
    bool picker;        /* independent Arena practice picker overlay (P) */
    int pick_row;
    SplitDrag side_split;
} OpsView;

static OpsView ops = {.look.cursor = true};

static int ops_side_w(const Grid *g)
{
    int def_w = SCREEN_COLS - BOARD_W;
    int max_w = g->cols - 34;
    if (max_w < 32) max_w = 32;
    return split_resolve(&ops.side_split, def_w, 32, max_w);
}

/* --- input ------------------------------------------------------------------ */

static void restart_match(ArenaSession *s, uint32_t seed)
{
    if (s->match.arena.outcome != OUTCOME_RUNNING && seed == s->match.start.seed) {
        session_again(s);
    } else {
        session_restart(s, seed);
        session_say(s, tr(S_AR_RESTARTED), s->match.start.seed);
    }
    ops.log_scroll = 0;
}

/* Ctrl and a letter belongs to the editor. */
static bool letter(int key)
{
    return IsKeyPressed(key) && !key_ctrl();
}

void ops_look_at_rat(const ArenaSession *s)
{
    ops.look.cur_x = s->match.arena.units[s->rat].x;
    ops.look.cur_y = s->match.arena.units[s->rat].y;
    ops.placed = true;
    ops.field = s->field;
}

static void look_keys(ArenaSession *s, App *app)
{
    if (letter(KEY_V)) {
        ops.look.view = (BoardView)((ops.look.view + 1) % VIEW_COUNT);
    }
    if (letter(KEY_Z)) {
        ops.look.zoom = (Zoom)((ops.look.zoom + 1) % ZOOM_COUNT);
    }
    if (key_focus()) {
        ops.wide = !ops.wide;
    }
    if (IsKeyPressed(KEY_TAB)) {
        session_next_rat(s);
        director_yield(s);
        ops_look_at_rat(s);
    }
    if (letter(KEY_H)) {
        session_replay(s, !s->replaying);
    }
    if (letter(KEY_P) && !tour_holds(app)) {
        ops.picker = !ops.picker;
        if (ops.picker) {
            s->play.running = false;
            ops.pick_row = 0;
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

/* What the semi-automatic mode may stop for, by the key that chooses it. */
enum { STOP_CHOICES = 6 };
static const unsigned stop_flags[STOP_CHOICES] = {STOP_ERROR, STOP_DAMAGE, STOP_ENEMY, STOP_REFUSED, STOP_DEPLETED, STOP_DELIVERED};

static void pace_keys(ArenaSession *s)
{
    int ch;
    while ((ch = key_char()) != 0) {
        if (ch == '+' || ch == '=') {
            playback_faster(&s->play);
        } else if (ch == '-') {
            playback_slower(&s->play);
        } else if (ch >= '1' && ch < '1' + STOP_CHOICES && s->play.mode == MODE_SEMI) {
            s->play.stops ^= stop_flags[ch - '1'];
        }
    }
}

/* Only an explicit reset replaces the project. F5 and retries keep edits. */
static void restart_field(ArenaSession *s, App *app)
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
    ops.log_scroll = 0;
    ops_look_at_rat(s);
    if (version) session_say(s, tr(S_AR_RESET_VERSION), version);
    else session_say(s, "%s", tr(S_AR_RESET_DONE));
    beeper_play(&app->beeper, BEEP_TICK);
}

static void turn_keys(ArenaSession *s, App *app)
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
            restart_match(s, s->match.start.seed);
        } else if (s->play.mode == MODE_MANUAL) {
            session_step(s, app);
        } else if (!session_go(s)) {
            beeper_play(&app->beeper, BEEP_FAULT);
        }
    }
    if (letter(KEY_M)) {
        s->play.mode = (Autonomy)((s->play.mode + 1) % MODE_COUNT);
        s->play.running = false;
    }
    if (letter(KEY_D) && !session_battle(s)) {
        ops.hint_scroll = 0;
        s->hint_level = hint_next(s->hint_level, level_now(), s->match.arena.run);
        s->play.running = false;
        ops.wide = false;
    }
    if (letter(KEY_R) && !desk_holds(s)) {
        if (session_battle(s) || s->by_hand || key_shift()) restart_match(s, s->match.start.seed);
        else restart_field(s, app);
    }
    if (letter(KEY_N) && !desk_holds(s)) {
        restart_match(s, s->match.start.seed + 1);
    }
}

static void cursor_keys(const Arena *a)
{
    if (key_alt()) return; /* page keys */
    if (key_hit(KEY_LEFT) && ops.look.cur_x > 0) ops.look.cur_x--;
    if (key_hit(KEY_RIGHT) && ops.look.cur_x < a->w - 1) ops.look.cur_x++;
    if (key_hit(KEY_UP) && ops.look.cur_y > 0) ops.look.cur_y--;
    if (key_hit(KEY_DOWN) && ops.look.cur_y < a->h - 1) ops.look.cur_y++;
}

static void drive_keys(ArenaSession *s, App *app)
{
    static const int keys[DIR_COUNT] = {KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT}; /* like Dir */
    for (int d = 0; d < DIR_COUNT && !key_alt(); d++) {
        if (key_hit(keys[d])) {
            session_drive(s, app, d);
            return;
        }
    }
}

static void picker_input(ArenaSession *s, App *app)
{
    int total = 2 + field_count(); /* 0: free battle, 1: story mode, 2..: standalone tactical drills */
    if (IsKeyPressed(KEY_ESCAPE) || letter(KEY_P)) {
        ops.picker = false;
    } else if (key_hit(KEY_UP) && ops.pick_row > 0) {
        ops.pick_row--;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_hit(KEY_DOWN) && ops.pick_row + 1 < total) {
        ops.pick_row++;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        ops.picker = false;
        beeper_play(&app->beeper, BEEP_TICK);
        if (ops.pick_row == 0) {
            arena_open_practice(app);
        } else if (ops.pick_row == 1) {
            story_set_active(-1);
            app->next_scene = SCENE_STORY;
        } else {
            arena_open_field(app, ops.pick_row - 2);
        }
    }
    (void)s;
    key_discard_text();
}

static void picker_draw(Grid *g)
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
    int first = ops.pick_row - rows / 2;
    if (first > total - rows) first = total - rows;
    if (first < 0) first = 0;
    for (int i = first; i < total && i < first + rows; i++) {
        int ry = y + 3 + (i - first);
        bool sel = (i == ops.pick_row);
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

void ops_input(ArenaSession *s, App *app)
{
    if (ops.picker) {
        picker_input(s, app);
        return;
    }
    if (setup_is_open()) {
        setup_input(s, app);
        return;
    }
    if (!ops.wide) {
        const Grid *g = &app->grid;
        int sw = ops_side_w(g);
        int max_w = g->cols - 34;
        if (split_v_update(&ops.side_split, &app->pointer, g->cols, g->cols - sw,
                           BOARD_Y, g->rows - 3, 32, max_w < 32 ? 32 : max_w, true)) {
            return;
        }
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
    look_keys(s, app);
    if (setup_is_open() || app->next_scene != app->scene) {
        return;
    }
    if (s->replaying) {
        replay_keys(s, app);
        pace_keys(s);
        return;
    }
    turn_keys(s, app);
    pace_keys(s);
    if (s->by_hand) {
        drive_keys(s, app);
    } else {
        cursor_keys(&s->match.arena);
    }
    if (s->hint_level && !session_battle(s) && !s->match.arena.run) {
        ops.hint_scroll += reading_delta(3);
        if (ops.hint_scroll < 0) ops.hint_scroll = 0;
    } else {
        ops.log_scroll -= reading_delta(ops.log_rows > 1 ? ops.log_rows - 1 : 1);
    }
}

/* --- drawing ---------------------------------------------------------------- */

enum { SIDE_W = SCREEN_COLS - BOARD_W, GOAL_H = 7, STATE_H = 8, LENS_H = 7 };

static void unit_label(const Unit *u, char *out, size_t size)
{
    snprintf(out, size, tr(u->side == SIDE_COLONY ? S_UNIT_RAT : u->side == SIDE_RIVAL ? S_UNIT_RIVAL : S_UNIT_BUG), u->id);
}

static void building_text(const Arena *a, int x, int y, char *out, size_t size)
{
    int b = arena_building_at(a, x, y);
    if (b < 0 || !a->colony[SIDE_COLONY].visible[y][x]) {
        snprintf(out, size, "%s", tr(S_AR_TILE_BUILDING_FAR));
    } else if (a->buildings[b].work > 0) {
        snprintf(out, size, tr(S_AR_TILE_SITE), kind_name(a->buildings[b].kind), a->buildings[b].work);
    } else {
        const Building *work = &a->buildings[b];
        int hp = arena_integrity(a, work);
        StrId state = hp > 100 ? S_BRACED : hp == 100 ? S_INTACT : hp <= 25 ? S_CRITICAL : S_DAMAGED;
        snprintf(out, size, tr(S_AR_TILE_BUILDING), kind_name(work->kind), work->level, work->hp, hp, tr(state));
    }
}

/* A mark of the round's task. */
static bool mark_text(const Arena *a, int x, int y, char *out, size_t size)
{
    const int i = a->run ? task_mark_at(a, SIDE_COLONY, x, y) : -1;
    if (i < 0) {
        return false;
    }
    const RunSide *r = &a->colony[SIDE_COLONY].run;
    const bool done = r->solved > 0 || (a->task.kind == TASK_SUPPLY ? r->lit[i] >= a->task.value[i] : r->lit[i] > 0);
    snprintf(out, size, tr(S_RN_MARK), i, a->task.value[i], tr(done ? S_RN_MARK_DONE : S_RN_MARK_OPEN));
    return true;
}

/* An object the colony knows of. */
static bool find_text(const Arena *a, int x, int y, char *out, size_t size)
{
    for (int i = 0; i < a->find_count; i++) {
        const Find *f = &a->finds[i];
        if (f->known[SIDE_COLONY] && f->x == x && f->y == y) {
            char item[48];
            item_label(f->item, f->quality, item, sizeof item);
            snprintf(out, size, tr(S_AR_TILE_FIND), item, item_effect(f->item, f->quality));
            return true;
        }
    }
    return false;
}

static void tile_text(const Arena *a, int x, int y, char *out, size_t size)
{
    const Colony *c = &a->colony[SIDE_COLONY];
    if (mark_text(a, x, y, out, size) || find_text(a, x, y, out, size)) {
        return;
    }
    switch (c->seen[y][x]) {
    case TILE_UNKNOWN: snprintf(out, size, "%s", tr(S_AR_TILE_UNKNOWN)); break;
    case TILE_WALL: snprintf(out, size, "%s", tr(S_AR_TILE_WALL)); break;
    case TILE_CRUMBS: snprintf(out, size, tr(S_AR_TILE_CRUMBS), a->amount[y][x]); break;
    case TILE_GROVE: snprintf(out, size, tr(S_AR_TILE_GROVE), a->amount[y][x]); break;
    case TILE_HEAP: snprintf(out, size, tr(S_AR_TILE_HEAP), a->amount[y][x]); break;
    case TILE_NEST: snprintf(out, size, tr(S_AR_TILE_NEST), c->stored); break;
    case TILE_RIVAL_NEST: snprintf(out, size, "%s", tr(S_AR_TILE_RIVAL_NEST)); break;
    case TILE_CORRUPT: snprintf(out, size, tr(S_AR_TILE_CORRUPT), a->amount[y][x]); break;
    case TILE_BUILDING: building_text(a, x, y, out, size); break;
    default: snprintf(out, size, "%s", tr(S_AR_TILE_FLOOR)); break;
    }
}

/* The call that would act on the cell, if it is beside the rat followed. */
static bool call_for_cell(const ArenaSession *s, int x, int y, char *out, size_t size)
{
    const Arena *a = &s->match.arena;
    const Unit *rat = &a->units[s->rat];
    for (int d = 0; d < DIR_COUNT && rat->alive; d++) {
        if (rat->x + dir_dx(d) == x && rat->y + dir_dy(d) == y) {
            char call[40];
            Intent in = {session_natural_action(a, x, y), d, 0, 0};
            arena_intent_text(&in, call, sizeof call);
            snprintf(out, size, "r%d: %s", rat->id, call);
            return true;
        }
    }
    return false;
}

/* A rat of a battle in two lines: what it can still take, and what it
 * still has. How tired a rival is stays its own business. */
static void draw_fighter(const Unit *u, Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    char line[96];
    snprintf(line, sizeof line, tr(S_ST_HEALTH), kind_name(u->kind), u->id, u->hp, u->max_hp);
    grid_print_n(g, x, y, line, w, st[ST_TEXT]);
    int at = x;
    if (u->cargo_max > 0) {
        snprintf(line, sizeof line, tr(S_ST_LOAD), u->cargo, u->cargo_max, "");
        at += grid_print(g, at, y + 1, line, st[ST_TEXT]);
        grid_put(g, at, y + 1, u->cargo > 0 ? stock_mark(u->load) : ' ', st[ST_WARM]);
        at += 2;
    }
    if (u->side == SIDE_COLONY) {
        bool tired = u->breath * 4 < arena_breath_max(u);
        snprintf(line, sizeof line, tr(S_ST_BREATH), u->breath, arena_breath_max(u));
        grid_print_n(g, at, y + 1, line, x + w - at, st[tired ? ST_FAULT : ST_TEXT]);
    }
}

static void draw_cell_info(const ArenaSession *s, Grid *g, int x0, int y0, int w)
{
    const Arena *a = &s->match.arena;
    const Style *st = arena_styles();
    grid_window(g, x0, y0, w, 6, tr(S_AR_WIN_CELL), BOX_SINGLE, st[ST_FRAME]);
    int x = ops.look.cur_x;
    int y = ops.look.cur_y;
    char line[128];
    snprintf(line, sizeof line, tr(S_AR_CELL_POS), x, y, x, y, a->colony[SIDE_COLONY].seen[y][x]);
    grid_print_n(g, x0 + 2, y0 + 1, line, w - 4, st[ST_TEXT]);
    const Unit *un = board_unit(a, x, y);
    const bool fighter = un != NULL && session_battle(s) && un->side != SIDE_BUGS;
    if (fighter) {
        stock_wears(un, line, sizeof line); /* it says more than the floor */
    } else {
        tile_text(a, x, y, line, sizeof line);
    }
    grid_print_n(g, x0 + 2, y0 + 2, line, w - 4, st[ST_WARM]);
    if (fighter) {
        draw_fighter(un, g, x0 + 2, y0 + 3, w - 4);
    } else if (un != NULL) {
        char name[32];
        unit_label(un, name, sizeof name);
        snprintf(line, sizeof line, tr(S_AR_UNIT_LINE), name, un->hp, un->max_hp, un->cargo, un->cargo_max);
        grid_print_wrapped(g, x0 + 2, y0 + 3, w - 4, 2, line, st[ST_TEXT]);
    } else if (call_for_cell(s, x, y, line, sizeof line)) {
        grid_print_n(g, x0 + 2, y0 + 3, line, w - 4, st[ST_TEXT]);
    } else {
        grid_print_wrapped(g, x0 + 2, y0 + 3, w - 4, 2, tr(a->colony[SIDE_COLONY].visible[y][x] ? S_AR_NOBODY : S_AR_HIDDEN), st[ST_DIM]);
    }
}

/* "1 erro  2 dano ...", the chosen ones bright. Returns the rows used. */
static int draw_stops(const Playback *p, Grid *g, int x, int y)
{
    static const StrId names[STOP_CHOICES] = {S_AR_STOP_ERROR, S_AR_STOP_DAMAGE, S_AR_STOP_ENEMY,
                                              S_AR_STOP_REFUSED, S_AR_STOP_DEPLETED, S_AR_STOP_DELIVERED};
    const Style *st = arena_styles();
    int at = x;
    for (int i = 0; i < STOP_CHOICES; i++) {
        char label[24];
        snprintf(label, sizeof label, "%d %s ", i + 1, tr(names[i]));
        at = i == STOP_CHOICES / 2 ? x : at;
        at += grid_print(g, at, y + i / (STOP_CHOICES / 2), label, (p->stops & stop_flags[i]) != 0 ? st[ST_WARM] : st[ST_DIM]);
    }
    return 2;
}

static void draw_control(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const int width = g->cols - ops_side_w(g);
    const int y0 = g->rows - 8;
    int h = g->rows - 2 - y0;
    grid_window(g, BOARD_X, y0, width, h, tr(S_AR_WIN_CONTROL), BOX_SINGLE, st[ST_FRAME]);
    const StrId modes[] = {S_AR_MODE_MANUAL, s->match.arena.round_every > 0 ? S_AR_MODE_SEMI_ROUNDS : S_AR_MODE_SEMI,
                           desk_run(s) ? S_RN_MODE_AUTO : S_AR_MODE_AUTO};
    int y = y0 + 1;
    y += grid_print_wrapped(g, BOARD_X + 2, y, width - 4, 2, tr(modes[s->play.mode]), st[ST_TEXT]);
    if (s->play.mode == MODE_SEMI) {
        y += draw_stops(&s->play, g, BOARD_X + 2, y);
    }
    char line[128];
    snprintf(line, sizeof line, tr(s->play.running ? S_AR_RUNNING : S_AR_PAUSED), session_rate(s));
    grid_print_n(g, BOARD_X + 2, y++, line, width - 4, s->play.running ? st[ST_WARM] : st[ST_DIM]);
    if (y >= y0 + h - 1) {
        return; /* the stops took the room */
    }
    if (session_sealed(s)) {
        grid_print_n(g, BOARD_X + 2, y++, tr(session_stale(s) ? S_AU_SEALED_OTHER : S_AU_SEALED), width - 4, st[ST_WARM]);
    } else if (s->build_number > 0 && session_stale(s)) {
        grid_print_n(g, BOARD_X + 2, y++, tr(S_AR_BUILD_OLD), width - 4, st[ST_WARM]);
    } else if (s->bot.ok) {
        snprintf(line, sizeof line, tr(S_AR_BUILD_SHORT), s->build_number, s->bot.result.warning_count);
        grid_print_n(g, BOARD_X + 2, y++, line, width - 4, s->bot.result.warning_count > 0 ? st[ST_WARM] : st[ST_DIM]);
    } else {
        grid_print_n(g, BOARD_X + 2, y++, tr(s->build_number == 0 ? S_AR_BUILD_NONE : S_AR_BUILD_FAIL),
                     width - 4, s->build_number == 0 ? st[ST_DIM] : st[ST_FAULT]);
    }
    snprintf(line, sizeof line, "seed %u", s->match.start.seed);
    if (y < y0 + h - 1) {
        grid_print_n(g, BOARD_X + 2, y, line, width - 4, st[ST_DIM]);
    }
}

/* What the rat did last: an action with its line, an error, or nothing. */
static void doing_text(const Unit *u, const BotReport *r, char *out, size_t size)
{
    if (!u->alive) {
        snprintf(out, size, "%s", tr(S_AR_FALLEN));
    } else if (r->failed) {
        snprintf(out, size, tr(S_AR_ERR_AT), r->error.line);
    } else {
        char act[32];
        arena_intent_text(&r->intent, act, sizeof act);
        if (r->intent.kind == ACT_NONE || r->intent.line == 0) {
            snprintf(out, size, "%s", act);
        } else {
            snprintf(out, size, "%s l.%d", act, r->intent.line);
        }
    }
}

/* How hot its head is, in six marks. Only a battle heats anyone. */
static void draw_heat(const Unit *u, Grid *g, int x, int y)
{
    enum { MARKS = 6 };
    const int lit = (u->heat * MARKS + HEAT_MAX / 2) / HEAT_MAX;
    const PaletteIndex color = u->heat * 10 >= HEAT_MAX * 7 ? PAL_FAULT : u->heat * 10 >= HEAT_MAX * 4 ? PAL_AMBER : PAL_PHOSPHOR;
    for (int i = 0; i < MARKS; i++) {
        grid_put(g, x + i, y, i < lit ? 0x2588 : 0xB7, arena_ink(i < lit ? color : PAL_DIM));
    }
}

static void draw_rat_row(const ArenaSession *s, Grid *g, int i, int y)
{
    const Style *st = arena_styles();
    const Unit *u = &s->match.arena.units[i];
    const BotReport *r = &s->match.reports[i];
    char act[48];
    char line[160];
    if (session_runs(s, i)) {
        doing_text(u, r, act, sizeof act);
    } else {
        snprintf(act, sizeof act, "%s", tr(S_BT_ALLY_RAT));
    }
    snprintf(line, sizeof line, "%c%-5d %d/%-3d %d/%-4d (%2d,%2d)  %-22.22s %5d", kind_letter(u->kind), u->id, u->hp, u->max_hp,
             u->cargo, u->cargo_max, u->x, u->y, act, r->steps);
    Style row = i == s->rat && u->alive ? st[ST_SEL] : !u->alive ? st[ST_DIM] : r->failed ? st[ST_FAULT] : st[ST_TEXT];
    int sw = ops_side_w(g);
    grid_print_n(g, g->cols - sw + 2, y, line, sw - 4, row);
    if (session_battle(s)) {
        if (sw >= 24) grid_put(g, g->cols - sw + 20, y, u->cargo > 0 ? stock_mark(u->load) : ' ', row);
        draw_heat(u, g, g->cols - 9, y);
    }
}

/* The rats, with the one followed always in the window. A big colony
 * leaves the fallen out. Returns the height it took. */
static int draw_colony(const ArenaSession *s, Grid *g)
{
    const int most = session_battle(s) ? 5 : 6;
    const Arena *a = &s->match.arena;
    const Style *st = arena_styles();
    int shown[ARENA_MAX_UNITS];
    int count = 0;
    int at = 0;
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == SIDE_COLONY && (a->units[i].alive || !session_battle(s))) {
            at = i == s->rat ? count : at;
            shown[count++] = i;
        }
    }
    int rows = count < most ? count : most;
    int first = at >= rows ? at - rows + 1 : 0;
    int h = 3 + rows;
    int sw = ops_side_w(g);
    char title[120];
    snprintf(title, sizeof title, tr(S_AR_WIN_COLONY), arena_colony_alive(a));
    grid_window(g, g->cols - sw, BOARD_Y, sw, h, title, BOX_SINGLE, st[ST_FRAME]);
    grid_print_n(g, g->cols - sw + 2, BOARD_Y + 1, tr(S_AR_COL_HEADER), sw - 4, st[ST_DIM]);
    if (session_battle(s)) {
        grid_print(g, g->cols - 9, BOARD_Y + 1, tr(S_AR_COL_HEAT), st[ST_DIM]);
    }
    for (int k = 0; k < rows; k++) {
        draw_rat_row(s, g, shown[first + k], BOARD_Y + 2 + k);
    }
    return h;
}

static void draw_events(const Match *m, Grid *g, int y0)
{
    const Style *st = arena_styles();
    int h = g->rows - 2 - y0;
    if (h < 3) {
        return;
    }
    int sw = ops_side_w(g);
    grid_window(g, g->cols - sw, y0, sw, h, tr(S_AR_WIN_EVENTS), BOX_SINGLE, st[ST_FRAME]);
    int rows = h - 2;
    int kept = match_events_kept(m);
    ops.log_rows = rows;
    int limit = kept > rows ? kept - rows : 0;
    ops.log_scroll = ops.log_scroll < 0 ? 0 : ops.log_scroll > limit ? limit : ops.log_scroll;
    if (ops.log_scroll < limit) grid_put(g, g->cols - 2, y0 + 1, 0x2191, st[ST_FRAME]);
    if (ops.log_scroll > 0) grid_put(g, g->cols - 2, y0 + rows, 0x2193, st[ST_FRAME]);
    int last = kept - 1 - ops.log_scroll;
    int first = last - rows + 1;
    if (first < 0) {
        first = 0;
    }
    int y = y0 + 1;
    for (int k = first; k <= last; k++) {
        const PastEvent *p = match_event(m, k);
        char text[220];
        char line[240];
        arena_event_text(&m->arena, &p->ev, text, sizeof text);
        snprintf(line, sizeof line, "%3d %s", p->turn, text);
        grid_print_n(g, g->cols - sw + 2, y++, line, sw - 4, arena_event_style(p->ev.kind));
    }
}

/* The map on the whole screen, with the little one beside it. */
static void draw_wide(const ArenaSession *s, Grid *g)
{
    const int side = 28;
    const int x = g->cols - side;
    board_draw_in(s, g, &ops.look, 0, 1, x, g->rows - 3);
    const int below = session_battle(s) ? 19 : 21;
    board_draw_minimap(s, g, &ops.look, x, 1, side, below - 7);
    draw_cell_info(s, g, x, below - 6, side);
    if (session_battle(s)) {
        battle_small_draw(s, g, x, below, side, g->rows - 2 - below);
    } else {
        ops.hint_scroll = objective_draw(s, g, x, below, side, g->rows - 2 - below, ops.hint_scroll);
    }
}

static void draw_panels(ArenaSession *s, Grid *g)
{
    const int sw = ops_side_w(g);
    const int side_x = g->cols - sw;
    const int board_h = BOARD_H + g->rows - SCREEN_ROWS;
    board_draw(s, g, &ops.look, side_x, board_h);
    draw_cell_info(s, g, BOARD_X, BOARD_Y + board_h, side_x);
    draw_control(s, g);
    if (session_battle(s) && !s->replaying && s->match.arena.outcome != OUTCOME_RUNNING) {
        report_draw(s, g, side_x, BOARD_Y, sw, g->rows - 2 - BOARD_Y);
        split_v_draw(&ops.side_split, g, side_x, BOARD_Y, g->rows - 3);
        return;
    }
    int y = BOARD_Y + draw_colony(s, g);
    if (session_battle(s) && s->replaying) {
        replay_draw(s, g, side_x, y, sw, STATE_H);
        y += STATE_H;
    } else if (session_battle(s)) {
        battle_state_draw(s, g, side_x, y, sw, STATE_H);
        y += STATE_H;
    } else {
        ops.hint_scroll = objective_draw(s, g, side_x, y, sw, GOAL_H, ops.hint_scroll);
        y += GOAL_H;
    }
    if (round_is_new(s) && desk_run(s)) {
        run_draw(s, g, side_x, y, sw, g->rows - 2 - y);
        split_v_draw(&ops.side_split, g, side_x, BOARD_Y, g->rows - 3);
        return;
    }
    if (round_is_new(s)) {
        round_draw(s, g, side_x, y, sw, g->rows - 2 - y);
        split_v_draw(&ops.side_split, g, side_x, BOARD_Y, g->rows - 3);
        return;
    }
    lens_draw(s, g, side_x, y, sw, LENS_H);
    draw_events(&s->match, g, y + LENS_H);
    split_v_draw(&ops.side_split, g, side_x, BOARD_Y, g->rows - 3);
}

void ops_draw(ArenaSession *s, Grid *g)
{
    const Match *m = &s->match;
    bool finished = session_battle(s) && !s->replaying && m->arena.outcome != OUTCOME_RUNNING;
    if (finished && !ops.finished) ops.wide = false; /* show the result once, then allow zoom again */
    ops.finished = finished;
    if (!ops.placed || ops.field != s->field) {
        ops.log_scroll = 0;
        ops.placed = true;
        ops.field = s->field;
        ops.look.cur_x = m->arena.colony[SIDE_COLONY].nest_x;
        ops.look.cur_y = m->arena.colony[SIDE_COLONY].nest_y;
    }
    if (ops.log_turn > m->arena.turn || m->event_count < ops.log_count) {
        ops.log_scroll = 0;
    } else if (ops.log_scroll > 0) {
        ops.log_scroll += m->event_count - ops.log_count;
    }
    ops.log_count = m->event_count;
    ops.log_turn = m->arena.turn;
    ops.look.cursor = !s->by_hand;
    if (ops.picker) {
        picker_draw(g);
    } else if (setup_is_open()) {
        setup_draw(s, g);
    } else if (ops.wide) {
        draw_wide(s, g);
    } else {
        draw_panels(s, g);
    }
}

bool ops_escape(ArenaSession *s)
{
    if (ops.picker) {
        ops.picker = false;
    } else if (setup_is_open() && setup_escape()) {
        s->status[0] = 0;
    } else if (setup_is_open()) {
        setup_close(s);
    } else if (s->desk.trying > 0 || s->desk.tried) {
        desk_rehearsal_end(s);
    } else if (s->replaying) {
        session_replay(s, false);
    } else if (ops.wide) {
        ops.wide = false;
    } else {
        return false;
    }
    return true;
}

StrId ops_help(const ArenaSession *s)
{
    if (ops.picker) {
        return S_PR_HELP;
    }
    if (setup_is_open()) {
        return bench_view_open() ? S_BN_HELP : battles()->free ? S_BT_HELP : S_BT_HELP_RUN;
    }
    if (desk_run(s) && !s->replaying && session_battle(s)) {
        return S_RN_HELP_OPS;
    }
    return s->replaying ? (session_battle(s) ? S_RW_HELP : S_RW_HELP_FIELD) : session_battle(s) ? S_BT_HELP_OPS : s->by_hand ? S_AR_HELP_HAND : S_AR_HELP_OPS;
}
