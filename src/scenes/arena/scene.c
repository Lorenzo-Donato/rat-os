#include <stdio.h>
#include <stdlib.h>

#include "app/keys.h"
#include "arena/fields.h"
#include "arena/scenarios.h"
#include "battle/battles.h"
#include "core/i18n.h"
#include "core/radio.h"
#include "guide/knowledge.h"
#include "guide/trail.h"
#include "progress/progress.h"
#include "scenes/arena/code.h"
#include "scenes/arena/docs.h"
#include "scenes/arena/draft.h"
#include "scenes/arena/monitor.h"
#include "scenes/arena/ops.h"
#include "scenes/arena/play_hint.h"
#include "scenes/arena/run_keep.h"
#include "scenes/arena/scene_parts.h"
#include "scenes/arena/setup.h"
#include "scenes/arena/ui.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "story/story.h"
#include "term/utf8.h"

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

ArenaSession arena_session;
static bool ready;
static bool visited;
static int arena_workspace_open;
static char asked_file[WT_PATH_BYTES]; /* to open on arrival */
static double since_save;
static bool ask_setup; /* the battle's panel, on arrival */

/* --- scene ------------------------------------------------------------------ */

bool arena_in_battle(void)
{
    return session_battle(&arena_session);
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
    const Arena *a = &arena_session.match.arena;
    if (a->outcome == OUTCOME_WON) {
        return RADIO_CTX_VICTORY;
    }
    if (a->outcome != OUTCOME_RUNNING && a->outcome != OUTCOME_DRAW) {
        return RADIO_CTX_DEFEAT;
    }
    if (session_battle(&arena_session)) {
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
    session_init(&arena_session);
    code_open_task(&arena_session, "bot.c");
    if (!visited) { /* the command line chooses only the first time */
        arena_workspace_open = app->start.arena_workspace;
        visited = true;
    }
    if (desk_run(&arena_session)) {
        code_open_round(&arena_session);
    } else {
        session_build(&arena_session);
    }
    if (!session_battle(&arena_session)) {
        session_restart(&arena_session, ARENA_DEFAULT_SEED);
    }
    if (arena_session.project->from_backup) {
        session_say(&arena_session, "%s", tr(S_AR_RECOVERED));
    } else if (arena_session.project->lost) {
        session_say(&arena_session, "%s", tr(S_AR_LOST));
    } else if (!session_battle(&arena_session)) {
        session_say(&arena_session, "%s", tr(S_AR_R07_INTRO));
    }
    for (; app->start.arena_turns > 0; app->start.arena_turns--) {
        desk_skip(&arena_session);
        session_play_turn(&arena_session, app);
    }
    ready = true;
    if (story_active() >= 0) {
        knowledge_present(ACTIVITY_CHAPTER, story_active());
    } else {
        knowledge_present(ACTIVITY_FIELD, arena_session.field);
    }
}

bool arena_shows_text(void)
{
    return arena_workspace_open != WS_OPS;
}

/* The panel of the next battle, unless there is a run to go on with. */
static void show_battle(void)
{
    arena_workspace_open = WS_OPS;
    if (!session_under_way(&arena_session)) {
        setup_open(&arena_session);
    }
}

void arena_enter(App *app)
{
    if (ready) {
        tabs_reload(&arena_session.tabs, &arena_session.project->wt); /* the shell may have changed files */
    } else {
        first_visit(app);
    }
    if (ask_setup) {
        ask_setup = false;
        show_battle();
    }
    if (asked_file[0] != 0) {
        arena_workspace_open = WS_CODE;
        code_open(&arena_session, asked_file);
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
    viewer_close();
    if (ready) {
        session_free(&arena_session);
        ready = false;
        arena_workspace_open = WS_OPS;
    }
}

/* Leaving a field throws its tabs away. If they cannot be saved, says so
 * and stays; asking again for the same field goes on without saving. */
static bool may_leave_field(App *app, int field)
{
    static int insisted = -1;
    /* from outside, the tabs are already in the project, and the terminal
     * may have changed it since: writing them again would undo that */
    bool tabs_rule = app->scene == SCENE_ARENA || arena_session.unsaved;
    if (!ready || (tabs_rule ? session_save(&arena_session, true) : project_save(arena_session.project)) || insisted == field) {
        insisted = -1;
        return true;
    }
    insisted = field;
    session_say(&arena_session, "%s", tr(S_AR_LEAVE_UNSAVED));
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
    if (ready && arena_session.field == field) {
        show_battle();
    } else {
        ask_setup = app->next_scene == SCENE_ARENA && progress()->field == field;
    }
}

void arena_leave(App *app)
{
    viewer_close();
    (void)app;
    if (ready) {
        session_save(&arena_session, true);
        run_keep(&arena_session);
    }
}

/* --- update ----------------------------------------------------------------- */

/* Ctrl+P, wherever the player is: the turns go on by themselves, or stop. */
static void play_or_pause(App *app)
{
    ArenaSession *s = &arena_session;
    code_show_board();
    if (s->match.arena.outcome != OUTCOME_RUNNING && !s->replaying && !s->desk.tried) {
        if (session_battle(s)) {
            arena_workspace_open = WS_OPS; /* the report */
            return;
        }
        session_again(s);
    }
    if (s->play.mode == MODE_MANUAL && !playback_runs(&s->play)) {
        s->play.mode = MODE_AUTO; /* the manual one never goes on by itself */
    }
    if (!session_go(s)) {
        beeper_play(&app->beeper, BEEP_FAULT);
    }
}

static void shared_keys(App *app)
{
    for (int i = 0; i < WS_COUNT; i++) {
        if (key_f(i + 1)) {
            arena_workspace_open = i;
            tutorial_event(&app->tutorial, workspaces[i].event);
        }
    }
    if (key_run()) {
        bool built = session_build(&arena_session);
        beeper_play(&app->beeper, built ? BEEP_TICK : BEEP_FAULT);
        tutorial_event(&app->tutorial, built ? TE_NEVER : TE_BUILD_FAIL);
    }
    if (key_f(6) && arena_workspace_open == WS_OPS) {
        arena_workspace_open = WS_CODE;
        code_go_to_error(&arena_session);
        return;
    }
    if (key_f(7)) {
        code_show_board(); /* a turn is worth watching */
        session_step(&arena_session, app);
    }
    if (desk_run(&arena_session) && key_ctrl() && IsKeyPressed(KEY_E)) {
        code_show_board();
        desk_rehearse(&arena_session, app);
    }
    if (key_ctrl() && IsKeyPressed(KEY_P)) {
        play_or_pause(app);
    }
}

static void next_stage(App *app)
{
    if (tour_holds(app)) {
        session_say(&arena_session, "%s", tr(S_TU_HOLDS));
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
    if (session_battle(&arena_session)) {
        setup_open(&arena_session);
        arena_workspace_open = WS_OPS;
        return;
    }
    int next = trail_of(STAGE_FIELD, arena_session.field) + 1;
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
        if (tabs_dirty(&arena_session.tabs) || arena_session.unsaved) {
            session_save(&arena_session, true);
        }
    }
}

/* What helps to decide, with the cards on the table: the list of words
 * and what went wrong in the last round. */
static bool consulting(void)
{
    return arena_workspace_open == WS_DOCS || arena_workspace_open == WS_DIAG;
}

/* The cards and the task are over everything else. */
static bool table_input(App *app)
{
    if (!draft_is_open(&arena_session) || setup_is_open()) {
        return false;
    }
    if (consulting()) {
        const bool back = IsKeyPressed(KEY_ESCAPE);
        arena_workspace_open = back ? WS_OPS : arena_workspace_open;
        return back;
    }
    if (key_f(3) || key_f(4)) {
        arena_workspace_open = key_f(3) ? WS_DIAG : WS_DOCS;
        monitor_open_losses(); /* what to fix in the round about to be written */
        return true;
    }
    switch (draft_input(&arena_session, app)) {
    case DRAFT_WRITE:
        arena_workspace_open = WS_CODE;
        code_open_round(&arena_session);
        break;
    case DRAFT_LOOK: arena_workspace_open = WS_OPS; break;
    default: break;
    }
    return true;
}

void arena_update(App *app, double dt)
{
    if (arena_viewer) {
        viewer_update(dt);
        return;
    }
    if (arena_workspace_open == WS_OPS && !setup_is_open() && !draft_is_open(&arena_session) &&
        !arena_session.desk.trying && !arena_session.desk.tried && !arena_session.match.arena.run &&
        key_ctrl() && IsKeyPressed(KEY_I)) {
        viewer_load();
        return;
    }
    if (code_prompt_open()) {
        code_prompt_input(&arena_session);
        return;
    }
    if (table_input(app)) {
        session_tick(&arena_session, app, dt);
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (arena_workspace_open == WS_DOCS && docs_clear()) return;
        if (arena_workspace_open == WS_CODE && code_escape(&arena_session)) {
            return;
        }
        if (arena_workspace_open == WS_CODE && code_alone(&arena_session)) {
            code_show_board();
            return;
        }
        if (arena_workspace_open == WS_OPS && ops_escape(&arena_session)) {
            return;
        }
        if (story_active() >= 0) {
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
    workspaces[arena_workspace_open].input(&arena_session, app);
    if (arena_session.go_to > 0) {
        arena_workspace_open = arena_session.go_to - 1;
        arena_session.go_to = 0;
    }
    session_tick(&arena_session, app, dt); /* whatever workspace is open */
    code_check(&arena_session, dt);
    autosave(dt);
}

/* --- drawing ---------------------------------------------------------------- */

static StrId help_line(void)
{
    switch (arena_workspace_open) {
    case WS_OPS: return ops_help(&arena_session);
    case WS_CODE: return code_help(&arena_session);
    case WS_DIAG: return monitor_help(&arena_session);
    default: return S_AR_HELP_DOCS;
    }
}

static void draw_top_bar(Grid *g)
{
    const Style *st = arena_styles();
    grid_hline(g, 0, 0, g->cols, ' ', st[ST_BAR]);
    int x = 1 + grid_print(g, 1, 0, tr(S_AR_TITLE), st[ST_BAR]) + 2;
    for (int i = 0; i < WS_COUNT; i++) {
        Style tab = i == arena_workspace_open ? st[ST_SEL] : st[ST_BAR_DIM];
        grid_print(g, x, 0, " ", tab);
        x += 1 + grid_print(g, x + 1, 0, tr(workspaces[i].name), tab);
        grid_print(g, x, 0, " ", tab);
        x += 2;
    }
    grid_print(g, g->cols - 11, 0, tr(S_KEY_HANDBOOK), st[ST_BAR_DIM]);
    if (arena_session.unsaved) {
        grid_print(g, g->cols - 25, 0, tr(S_UNSAVED), st[ST_FAULT]);
    }
}

/* The lower border of the panels, over the message, is free for the keys of
 * the turns: except under the tutorial's card, or where Ctrl+P would play
 * a match that is not on the screen. */
static bool shows_play_keys(const Grid *g, bool table)
{
    const bool covered = arena_workspace_open == WS_OPS && ops_covered();
    const bool report = session_over(&arena_session) && !arena_session.replaying;
    return !table && !covered && !report && arena_session.bottom == g->rows - 2;
}

/* One row above the keys. A long message also takes the row over it, the
 * lower border of the panels, so that its end is read too; the tutorial's
 * card, when it is there, keeps that row. */
static void draw_message(Grid *g, const char *text, Style ink)
{
    const int w = g->cols - 2;
    if ((int)utf8_length(text) <= w || arena_session.bottom < g->rows - 2) {
        grid_print_n(g, 1, g->rows - 2, text, w, ink);
        return;
    }
    grid_hline(g, 0, g->rows - 3, g->cols, ' ', ink);
    grid_print_wrapped(g, 1, g->rows - 3, w, 2, text, ink);
}

static void draw_bars(Grid *g, bool table)
{
    const Style *st = arena_styles();
    if (table || !(arena_workspace_open == WS_CODE && code_alone(&arena_session))) {
        draw_top_bar(g);
    }
    if (shows_play_keys(g, table)) {
        play_hint_draw(&arena_session, g, g->rows - 3); /* a long message goes over it */
    }
    bool typing = arena_workspace_open == WS_CODE && arena_session.mistake[0] != 0;
    draw_message(g, typing ? arena_session.mistake : arena_session.status, st[typing ? ST_FAULT : ST_WARM]);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', st[ST_BAR_DIM]);
    grid_print_n(g, 1, g->rows - 1, tr(table ? draft_help(&arena_session) : help_line()), g->cols - 2, st[ST_BAR_DIM]);
}

void arena_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, arena_styles()[ST_FRAME]);
    if (arena_viewer) { viewer_draw(g); return; }
    arena_session.bottom = tutorial_floor(&app->tutorial, AT_ARENA, g->rows - 2);
    const bool table = draft_is_open(&arena_session) && !consulting() && !setup_is_open();
    if (table) {
        draft_draw(&arena_session, g);
    } else {
        workspaces[arena_workspace_open].draw(&arena_session, g);
    }
    draw_bars(g, table);
    code_prompt_draw(&arena_session, g);
}
