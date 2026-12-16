#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/arena/code.h"
#include "scenes/arena/diag.h"
#include "scenes/arena/docs.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/ui.h"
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
    {S_AR_WS_DIAG, TE_WS_DIAG, diag_input, diag_draw},
    {S_AR_WS_DOCS, TE_WS_DOCS, docs_input, docs_draw},
};
enum { WS_OPS, WS_CODE, WS_DIAG, WS_DOCS, WS_COUNT };

static ArenaSession session;
static bool ready;
static int open_ws;
static double since_save;

/* --- scene ------------------------------------------------------------------ */

static void first_visit(App *app)
{
    session_init(&session);
    code_open(&session, "bot.c");
    open_ws = app->start.arena_workspace;
    session_build(&session);
    session_say(&session, "%s", tr(session.project->from_backup ? S_AR_RECOVERED : S_AR_R07_INTRO));
    for (int t = 0; t < app->start.arena_turns; t++) {
        session_play_turn(&session, app);
    }
    ready = true;
}

void arena_enter(App *app)
{
    if (ready) {
        tabs_reload(&session.tabs, &session.project->wt); /* the shell may have changed files */
    } else {
        first_visit(app);
    }
}

void arena_reset(void)
{
    if (ready) {
        session_free(&session);
        ready = false;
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
        tutorial_event(&app->tutorial, TE_BUILD);
        beeper_play(&app->beeper, session_build(&session) ? BEEP_TICK : BEEP_FAULT);
    }
}

static void autosave(double dt)
{
    since_save += dt;
    if (since_save >= AUTOSAVE_SECONDS) {
        since_save = 0.0;
        if (tabs_dirty(&session.tabs)) {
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
        app->next_scene = SCENE_DESK;
        return;
    }
    shared_keys(app);
    workspaces[open_ws].input(&session, app);
    session_tick(&session, app, dt); /* whatever workspace is open */
    autosave(dt);
}

/* --- drawing ---------------------------------------------------------------- */

static StrId help_line(void)
{
    switch (open_ws) {
    case WS_OPS: return S_AR_HELP_OPS;
    case WS_CODE: return code_help(&session);
    case WS_DIAG: return S_AR_HELP_DIAG;
    default: return S_AR_HELP_DOCS;
    }
}

static void draw_bars(Grid *g)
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
    grid_print_n(g, 1, SCREEN_ROWS - 2, session.status, SCREEN_COLS - 2, st[ST_WARM]);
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
