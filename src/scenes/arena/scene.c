#include <stdio.h>

#include "app/keys.h"
#include "arena/fields.h"
#include "arena/scenarios.h"
#include "core/battles.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/trail.h"
#include "scenes/arena/code.h"
#include "scenes/arena/diag.h"
#include "scenes/arena/docs.h"
#include "scenes/arena/ops.h"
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
    {S_AR_WS_DIAG, TE_NEVER, diag_input, diag_draw},
    {S_AR_WS_DOCS, TE_NEVER, docs_input, docs_draw},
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

static void first_visit(App *app)
{
    session_init(&session);
    code_open_task(&session);
    if (!visited) { /* the command line chooses only the first time */
        open_ws = app->start.arena_workspace;
        visited = true;
    }
    session_build(&session);
    session_restart(&session, session_battle(&session) ? session.battle.seed : ARENA_DEFAULT_SEED);
    if (session.project->from_backup) {
        session_say(&session, "%s", tr(S_AR_RECOVERED));
    } else if (session.project->lost) {
        session_say(&session, "%s", tr(S_AR_LOST));
    } else {
        session_say(&session, "%s", session_battle(&session) ? session.status : tr(S_AR_R07_INTRO));
    }
    for (; app->start.arena_turns > 0; app->start.arena_turns--) {
        session_play_turn(&session, app);
    }
    ready = true;
}

bool arena_shows_text(void)
{
    return open_ws != WS_OPS;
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
        open_ws = WS_OPS;
        setup_open(&session);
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

void arena_reset(void)
{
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

void arena_open_battle(App *app)
{
    arena_open_field(app, field_battle());
    if (session.field == field_battle() && ready) {
        open_ws = WS_OPS;
        setup_open(&session);
    } else {
        ask_setup = app->next_scene == SCENE_ARENA && progress()->field == field_battle();
    }
}

void arena_leave(App *app)
{
    (void)app;
    if (ready) {
        session_save(&session, true);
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
}

static void next_stage(App *app)
{
    if (tour_holds(app)) {
        session_say(&session, "%s", tr(S_TU_HOLDS));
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

void arena_update(App *app, double dt)
{
    if (code_prompt_open()) {
        code_prompt_input(&session);
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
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
        app->next_scene = SCENE_DESK;
        return;
    }
    if (key_f(8)) {
        next_stage(app);
        return;
    }
    shared_keys(app);
    workspaces[open_ws].input(&session, app);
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
    case WS_DIAG: return S_AR_HELP_DIAG;
    default: return S_AR_HELP_DOCS;
    }
}

static void draw_top_bar(Grid *g)
{
    const Style *st = arena_styles();
    grid_hline(g, 0, 0, SCREEN_COLS, ' ', st[ST_BAR]);
    int x = 1 + grid_print(g, 1, 0, tr(S_AR_TITLE), st[ST_BAR]) + 2;
    for (int i = 0; i < WS_COUNT; i++) {
        Style tab = i == open_ws ? st[ST_SEL] : st[ST_BAR_DIM];
        grid_print(g, x, 0, " ", tab);
        x += 1 + grid_print(g, x + 1, 0, tr(workspaces[i].name), tab);
        grid_print(g, x, 0, " ", tab);
        x += 2;
    }
    grid_print(g, SCREEN_COLS - 11, 0, tr(S_KEY_HANDBOOK), st[ST_BAR_DIM]);
    if (session.unsaved) {
        grid_print(g, SCREEN_COLS - 25, 0, tr(S_UNSAVED), st[ST_FAULT]);
    }
}

static void draw_bars(Grid *g)
{
    const Style *st = arena_styles();
    if (!(open_ws == WS_CODE && code_alone(&session))) {
        draw_top_bar(g);
    }
    bool typing = open_ws == WS_CODE && session.mistake[0] != 0;
    grid_print_n(g, 1, SCREEN_ROWS - 2, typing ? session.mistake : session.status, SCREEN_COLS - 2,
                 st[typing ? ST_FAULT : ST_WARM]);
    grid_hline(g, 0, SCREEN_ROWS - 1, SCREEN_COLS, ' ', st[ST_BAR_DIM]);
    grid_print_n(g, 1, SCREEN_ROWS - 1, tr(help_line()), SCREEN_COLS - 2, st[ST_BAR_DIM]);
}

void arena_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, arena_styles()[ST_FRAME]);
    session.bottom = tutorial_floor(&app->tutorial, AT_ARENA, SCREEN_ROWS - 2);
    workspaces[open_ws].draw(&session, g);
    draw_bars(g);
    code_prompt_draw(&session, g);
}
