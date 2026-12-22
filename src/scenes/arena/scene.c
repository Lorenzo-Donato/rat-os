#include <stdlib.h>
#include <string.h>
#include "arena/match_save.h"
#include "core/files.h"
#include "core/saves.h"
#include "core/play_clock.h"
#include "scenes/arena/board.h"
#include <stdio.h>

#include "app/keys.h"
#include "arena/fields.h"
#include "arena/scenarios.h"
#include "core/battles.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/radio.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/arena/code.h"
#include "scenes/arena/monitor.h"
#include "scenes/arena/docs.h"
#include "scenes/arena/draft.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/setup.h"
#include "scenes/arena/ui.h"
#include "scenes/game.h"
#include "scenes/scenes.h"

/* Rats: Arena. Four workspaces share one session, so switching never
 * loses the open file, the cursor, the board position or the running
 * match. This file only routes: keys to the open workspace, time to the
 * session. The rules live in arena/, the files in the shared project. */

#define AUTOSAVE_SECONDS 30.0

typedef struct {
    StrId name;
    TutorialEvent event;
    void (*input)(ArenaSession *s, App *app);
    void (*draw)(ArenaSession *s, Grid *g);
} Workspace;

static const Workspace workspaces[] = {
    {S_AR_WS_OPS, TE_NEVER, ops_input, ops_draw},
    {S_AR_WS_CODE, TE_WS_CODE, code_input, code_draw},
    {S_AR_WS_DIAG, TE_WS_DIAG, monitor_input, monitor_draw},
    {S_AR_WS_DOCS, TE_WS_DOCS, docs_input, docs_draw},
};
enum { WS_OPS, WS_CODE, WS_DIAG, WS_DOCS, WS_COUNT };

static ArenaSession session;
static bool ready;
static bool visited;
static int open_ws;
static char asked_file[WT_PATH_BYTES]; /* to open on arrival */
static double since_save;
static bool ask_setup; /* the battle's panel, on arrival */

/* --- scene ------------------------------------------------------------------ */

bool arena_in_battle(void)
{
    return session_battle(&session);
}

bool arena_in_story(void)
{
    return story_active() >= 0;
}

bool arena_has_session(void)
{
    return ready;
}

int arena_music_context(void)
{
    if (!ready) {
        return RADIO_CTX_ARENA_PREP;
    }
    if (setup_is_open()) {
        return RADIO_CTX_ARENA_PREP;
    }
    const Arena *a = &session.match.arena;
    if (a->outcome == OUTCOME_WON) {
        return RADIO_CTX_VICTORY;
    }
    if (a->outcome != OUTCOME_RUNNING && a->outcome != OUTCOME_DRAW) {
        return RADIO_CTX_DEFEAT;
    }
    if (session_battle(&session)) {
        const Colony *us = &a->colony[SIDE_COLONY];
        if (us->nest_hp > 0 && us->nest_hp <= NEST_HP / 3) {
            return RADIO_CTX_CRITICAL;
        }
        return RADIO_CTX_BATTLE;
    }
    return story_active() >= 0 ? RADIO_CTX_STORY : RADIO_CTX_ARENA;
}

static void first_visit(App *app)
{
    docs_clear();
    session_init(&session);
    code_open_task(&session, "bot.c");
    if (!visited) { /* the command line chooses only the first time */
        open_ws = app->start.arena_workspace;
        visited = true;
    }
    if (desk_run(&session)) {
        code_open_round(&session);
    } else {
        session_build(&session);
    }
    if (!session_battle(&session)) {
        session_restart(&session, ARENA_DEFAULT_SEED);
    }
    if (session.project->from_backup) {
        session_say(&session, "%s", tr(S_AR_RECOVERED));
    } else if (session.project->lost) {
        session_say(&session, "%s", tr(S_AR_LOST));
    } else if (!session_battle(&session)) {
        session_say(&session, "%s", tr(S_AR_R07_INTRO));
    }
    for (; app->start.arena_turns > 0; app->start.arena_turns--) {
        desk_skip(&session);
        session_play_turn(&session, app);
    }
    ready = true;
}

bool arena_shows_text(void)
{
    return open_ws != WS_OPS;
}

/* The panel of the next battle, unless there is a run to go on with. */
static void show_battle(void)
{
    open_ws = WS_OPS;
    if (!session_under_way(&session)) {
        setup_open(&session);
    }
}

void arena_enter(App *app)
{
    if (ready) {
        tabs_reload(&session.tabs, &session.project->wt); /* the shell may have changed files */
    } else {
        first_visit(app);
    }
    if (ask_setup) {
        ask_setup = false;
        show_battle();
    }
    if (asked_file[0] != 0) {
        open_ws = WS_CODE;
        code_open(&session, asked_file);
        asked_file[0] = 0;
    }
}

void arena_open_file(App *app, const char *path)
{
    snprintf(asked_file, sizeof asked_file, "%s", path);
    app->next_scene = SCENE_ARENA;
}

/* A transcript is data, never a live run. Keep the active session (including
 * code, rewind checkpoints and progression) completely outside the viewer. */
typedef struct {
    Match record;
    Arena frame;
    Playback play;
} Viewer;

static Viewer *viewer;

static void close_viewer(void)
{
    free(viewer);
    viewer = NULL;
}

static bool read_viewer(void *ctx, char *text)
{
    Viewer *v = ctx;
    if (strncmp(text, "#sealed\n", 8)) return false;
    char *end = strstr(text, "\nend ");
    if (!end) return false;
    end[1] = 0;
    return match_import(&v->record, text + 8) && v->record.arena.outcome != OUTCOME_RUNNING;
}

static void load_viewer(void)
{
    enum { CAP = 4 * 1024 * 1024 };
    char path[SAVE_PATH_BYTES];
    char *data = malloc(CAP);
    Viewer *v = calloc(1, sizeof *v);
    bool ok = v && data && save_file_path("replay.txt", path, sizeof path) &&
              file_load_record(path, data, CAP, read_viewer, v);
    free(data);
    if (!ok) {
        free(v);
        session_say(&session, "%s", tr(S_IMPORT_FAIL));
        return;
    }
    viewer = v;
    v->play.speed = session.play.speed;
    match_state_at(&v->record, 0, &v->frame);
}

static void viewer_update(double dt)
{
    if (IsKeyPressed(KEY_ESCAPE) || (key_ctrl() && IsKeyPressed(KEY_I))) {
        close_viewer();
        return;
    }
    Viewer *v = viewer;
    int last = v->record.arena.turn;
    int turn = v->frame.turn;
    if (IsKeyPressed(KEY_HOME)) turn = 0;
    if (IsKeyPressed(KEY_END)) turn = last;
    turn += key_hit(KEY_RIGHT) - key_hit(KEY_LEFT) + 10 * key_page();
    if (turn != v->frame.turn) {
        v->play.running = false;
        match_state_at(&v->record, turn < 0 ? 0 : turn > last ? last : turn, &v->frame);
    }
    if (IsKeyPressed(KEY_SPACE)) {
        v->play.clock = 0;
        v->play.running = !v->play.running;
        if (v->play.running && v->frame.turn == last) match_state_at(&v->record, 0, &v->frame);
    }
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) playback_faster(&v->play);
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) playback_slower(&v->play);
    if (v->play.running) {
        int due = replay_due(&v->play.clock, dt, playback_rate(&v->play), last - v->frame.turn);
        while (due-- > 0) arena_resolve_turn(&v->frame, &v->record.inputs[v->frame.turn], &v->record.log);
        if (v->frame.turn == last) v->play.running = false;
    }
}

static void viewer_draw(Grid *g)
{
    const Style *st = arena_styles();
    char title[160];
    const Arena *a = &viewer->frame;
    snprintf(title, sizeof title, tr(S_IMPORT_TITLE), a->turn, viewer->record.arena.turn,
             playback_rate(&viewer->play), a->colony[0].stored, a->colony[1].stored);
    grid_print_n(g, 1, 0, title, SCREEN_COLS - 2, st[ST_TEXT]);
    board_draw_preview(a, g, 0, 1, SCREEN_COLS, SCREEN_ROWS - 2);
    grid_print_n(g, 1, SCREEN_ROWS - 1, tr(S_IMPORT_KEYS), SCREEN_COLS - 2, st[ST_BAR_DIM]);
}

void arena_reset(void)
{
    close_viewer();
    if (ready) {
        session_free(&session);
        ready = false;
        open_ws = WS_OPS;
    }
}

/* Leaving a field throws its tabs away. If they cannot be saved, says so
 * and stays; asking again for the same field goes on without saving. */
static bool may_leave_field(App *app, int field)
{
    static int insisted = -1;
    /* from outside, the tabs are already in the project, and the terminal
     * may have changed it since: writing them again would undo that */
    bool tabs_rule = app->scene == SCENE_ARENA || session.unsaved;
    if (!ready || (tabs_rule ? session_save(&session, true) : project_save(session.project)) || insisted == field) {
        insisted = -1;
        return true;
    }
    insisted = field;
    session_say(&session, "%s", tr(S_AR_LEAVE_UNSAVED));
    beeper_play(&app->beeper, BEEP_FAULT);
    app->next_scene = SCENE_ARENA;
    return false;
}

void arena_open_field(App *app, int field)
{
    if (!may_leave_field(app, field)) {
        return;
    }
    story_set_active(-1);
    arena_reset();
    project_forget();
    progress()->field = field;
    progress_save();
    if (app->scene == SCENE_ARENA) {
        first_visit(app); /* already here */
    } else {
        app->next_scene = SCENE_ARENA;
    }
}

void arena_open_practice(App *app)
{
    story_set_active(-1);
    Battles *b = battles();
    b->free = true;
    b->sealed = false;
    b->conquest = false;
    battles_save();
    arena_open_field(app, field_battle());
}

void arena_open_story(App *app, int chapter)
{
    if (chapter < 0 || chapter >= story_count()) {
        return;
    }
    if (!may_leave_field(app, -100 - chapter)) {
        return;
    }
    arena_reset();
    project_forget();
    story_set_active(chapter);
    story_progress()->selected = chapter;
    story_save();
    if (app->scene == SCENE_ARENA) {
        first_visit(app);
    } else {
        app->next_scene = SCENE_ARENA;
    }
}

void arena_open_battle(App *app)
{
    story_set_active(-1);
    const int field = battles()->free ? field_battle() : field_run();
    arena_open_field(app, field);
    if (ready && session.field == field) {
        show_battle();
    } else {
        ask_setup = app->next_scene == SCENE_ARENA && progress()->field == field;
    }
}

void arena_leave(App *app)
{
    close_viewer();
    (void)app;
    if (ready) {
        session_save(&session, true);
        run_keep(&session);
    }
}

/* --- update ----------------------------------------------------------------- */

static void shared_keys(App *app)
{
    for (int i = 0; i < WS_COUNT; i++) {
        if (key_f(i + 1)) {
            open_ws = i;
            tutorial_event(&app->tutorial, workspaces[i].event);
        }
    }
    if (key_run()) {
        bool built = session_build(&session);
        beeper_play(&app->beeper, built ? BEEP_TICK : BEEP_FAULT);
        tutorial_event(&app->tutorial, built ? TE_NEVER : TE_BUILD_FAIL);
    }
    if (key_f(6) && open_ws == WS_OPS) {
        open_ws = WS_CODE;
        code_go_to_error(&session);
        return;
    }
    if (key_f(7)) {
        code_show_board(); /* a turn is worth watching */
        session_step(&session, app);
    }
    if (desk_run(&session) && key_ctrl() && IsKeyPressed(KEY_E)) {
        code_show_board();
        desk_rehearse(&session, app);
    }
    if (session_battle(&session) && key_ctrl() && IsKeyPressed(KEY_P)) {
        code_show_board();
        if (session.match.arena.outcome != OUTCOME_RUNNING && !session.desk.tried) {
            open_ws = WS_OPS; /* the report */
        } else if (!session_go(&session)) {
            beeper_play(&app->beeper, BEEP_FAULT);
        }
    }
}

static void next_stage(App *app)
{
    if (tour_holds(app)) {
        session_say(&session, "%s", tr(S_TU_HOLDS));
        return;
    }
    int chap = story_active();
    if (chap >= 0) {
        if (chap + 1 < story_count() && story_is_unlocked(story_progress(), chap + 1)) {
            arena_open_story(app, chap + 1);
        } else {
            story_set_active(-1);
            arena_reset();
            project_forget();
            app->next_scene = SCENE_STORY;
        }
        return;
    }
    if (session_battle(&session)) {
        setup_open(&session);
        open_ws = WS_OPS;
        return;
    }
    int next = trail_of(STAGE_FIELD, session.field) + 1;
    if (next >= trail_count()) {
        studio_open_trail(app, next - 1);
        return;
    }
    Stage s = trail_at(next);
    if (s.kind == STAGE_FIELD) {
        arena_open_field(app, s.index);
    } else {
        studio_open_mission(app, s.index);
    }
}

/* Also tries again, now and then, what failed to save. */
static void autosave(double dt)
{
    since_save += dt;
    if (since_save >= AUTOSAVE_SECONDS) {
        since_save = 0.0;
        if (tabs_dirty(&session.tabs) || session.unsaved) {
            session_save(&session, true);
        }
    }
}

/* What helps to decide, with the cards on the table: the list of words
 * and what went wrong in the last round. */
static bool consulting(void)
{
    return open_ws == WS_DOCS || open_ws == WS_DIAG;
}

bool arena_flexible(void)
{
    if (viewer || open_ws == WS_DIAG || setup_is_open()) return false;
    return !draft_is_open(&session) || consulting();
}

/* The cards and the task are over everything else. */
static bool table_input(App *app)
{
    if (!draft_is_open(&session) || setup_is_open()) {
        return false;
    }
    if (consulting()) {
        const bool back = IsKeyPressed(KEY_ESCAPE);
        open_ws = back ? WS_OPS : open_ws;
        return back;
    }
    if (key_f(3) || key_f(4)) {
        open_ws = key_f(3) ? WS_DIAG : WS_DOCS;
        monitor_open_losses(); /* what to fix in the round about to be written */
        return true;
    }
    switch (draft_input(&session, app)) {
    case DRAFT_WRITE:
        open_ws = WS_CODE;
        code_open_round(&session);
        break;
    case DRAFT_LOOK: open_ws = WS_OPS; break;
    default: break;
    }
    return true;
}

void arena_update(App *app, double dt)
{
    if (viewer) {
        viewer_update(dt);
        return;
    }
    if (open_ws == WS_OPS && !setup_is_open() && !draft_is_open(&session) &&
        !session.desk.trying && !session.desk.tried && !session.match.arena.run &&
        key_ctrl() && IsKeyPressed(KEY_I)) {
        load_viewer();
        return;
    }
    if (code_prompt_open()) {
        code_prompt_input(&session);
        return;
    }
    if (table_input(app)) {
        session_tick(&session, app, dt);
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (open_ws == WS_DOCS && docs_clear()) return;
        if (open_ws == WS_CODE && code_escape(&session)) {
            return;
        }
        if (open_ws == WS_CODE && code_alone(&session)) {
            code_show_board();
            return;
        }
        if (open_ws == WS_OPS && ops_escape(&session)) {
            return;
        }
        if (story_active() >= 0) {
            story_set_active(-1);
            app->next_scene = SCENE_STORY;
            return;
        }
        app->next_scene = SCENE_DESK;
        return;
    }
    if (key_f(8)) {
        next_stage(app);
        return;
    }
    shared_keys(app);
    workspaces[open_ws].input(&session, app);
    if (session.go_to > 0) {
        open_ws = session.go_to - 1;
        session.go_to = 0;
    }
    session_tick(&session, app, dt); /* whatever workspace is open */
    code_check(&session, dt);
    autosave(dt);
}

/* --- drawing ---------------------------------------------------------------- */

static StrId help_line(void)
{
    switch (open_ws) {
    case WS_OPS: return ops_help(&session);
    case WS_CODE: return code_help(&session);
    case WS_DIAG: return monitor_help(&session);
    default: return S_AR_HELP_DOCS;
    }
}

static void draw_top_bar(Grid *g)
{
    const Style *st = arena_styles();
    grid_hline(g, 0, 0, g->cols, ' ', st[ST_BAR]);
    int x = 1 + grid_print(g, 1, 0, tr(S_AR_TITLE), st[ST_BAR]) + 2;
    for (int i = 0; i < WS_COUNT; i++) {
        Style tab = i == open_ws ? st[ST_SEL] : st[ST_BAR_DIM];
        grid_print(g, x, 0, " ", tab);
        x += 1 + grid_print(g, x + 1, 0, tr(workspaces[i].name), tab);
        grid_print(g, x, 0, " ", tab);
        x += 2;
    }
    grid_print(g, g->cols - 11, 0, tr(S_KEY_HANDBOOK), st[ST_BAR_DIM]);
    if (session.unsaved) {
        grid_print(g, g->cols - 25, 0, tr(S_UNSAVED), st[ST_FAULT]);
    }
}

static void draw_bars(Grid *g, bool table)
{
    const Style *st = arena_styles();
    if (table || !(open_ws == WS_CODE && code_alone(&session))) {
        draw_top_bar(g);
    }
    bool typing = open_ws == WS_CODE && session.mistake[0] != 0;
    grid_print_n(g, 1, g->rows - 2, typing ? session.mistake : session.status, g->cols - 2,
                 st[typing ? ST_FAULT : ST_WARM]);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', st[ST_BAR_DIM]);
    grid_print_n(g, 1, g->rows - 1, tr(table ? draft_help(&session) : help_line()), g->cols - 2, st[ST_BAR_DIM]);
}

void arena_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, arena_styles()[ST_FRAME]);
    if (viewer) { viewer_draw(g); return; }
    session.bottom = tutorial_floor(&app->tutorial, AT_ARENA, g->rows - 2);
    const bool table = draft_is_open(&session) && !consulting() && !setup_is_open();
    if (table) {
        draft_draw(&session, g);
    } else {
        workspaces[open_ws].draw(&session, g);
    }
    draw_bars(g, table);
    code_prompt_draw(&session, g);
}
