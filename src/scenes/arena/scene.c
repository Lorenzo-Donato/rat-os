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
    int key;
    void (*input)(ArenaSession *s, App *app);
    void (*draw)(ArenaSession *s, Grid *g);
} Workspace;

static const Workspace workspaces[] = {
    {S_AR_WS_OPS, KEY_F1, ops_input, ops_draw},
    {S_AR_WS_CODE, KEY_F2, code_input, code_draw},
    {S_AR_WS_DIAG, KEY_F3, diag_input, diag_draw},
    {S_AR_WS_DOCS, KEY_F4, docs_input, docs_draw},
};
enum { WS_OPS, WS_CODE, WS_DIAG, WS_DOCS, WS_COUNT };

static ArenaSession session;
static bool ready;
static int open_ws;
static double since_save;

/* --- scene ------------------------------------------------------------------ */

static void first_visit(App *app)
{
    session_init(&session, app->persist);
    code_open(&session, "bot.c");
    open_ws = app->arena_workspace;
    session_build(&session);
    session_say(&session, "%s", tr(session.project->from_backup ? S_AR_RECOVERED : S_AR_R07_INTRO));
    for (int t = 0; t < app->arena_turns; t++) {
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
    for (int i = 0; i < WS_COUNT && !key_ctrl(); i++) {
        if (IsKeyPressed(workspaces[i].key)) {
            open_ws = i;
        }
    }
    if (IsKeyPressed(KEY_F5)) {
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
        arena_leave(app);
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
    grid_print_n(g, 1, SCREEN_ROWS - 2, session.status, SCREEN_COLS - 2, st[ST_WARM]);
    grid_hline(g, 0, SCREEN_ROWS - 1, SCREEN_COLS, ' ', st[ST_BAR_DIM]);
    grid_print_n(g, 1, SCREEN_ROWS - 1, tr(help_line()), SCREEN_COLS - 2, st[ST_BAR_DIM]);
}

void arena_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, arena_styles()[ST_FRAME]);
    workspaces[open_ws].draw(&session, g);
    draw_bars(g);
    code_prompt_draw(&session, g);
}
