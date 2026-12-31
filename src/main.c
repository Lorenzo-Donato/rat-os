/* RatOS: learn C inside an old computer inhabited by rats.
 *
 * Frame pipeline:
 *   scene -> Grid (cells: glyph + palette + attributes)
 *         -> TermRenderer draws it crisp into an offscreen texture
 *         -> optional CRT passes (persistence, glow, scanlines, curvature)
 *         -> scaled into the window, letterboxed.
 * Information lives only in the grid; the CRT only decorates. */
#include <math.h>
#include <stdio.h>

#include "app/app.h"
#include "app/display.h"
#include "app/icon_data.h"
#include "app/keys.h"
#include "app/pace.h"
#include "app/record.h"
#include "app/script.h"
#include "app/startup.h"
#include "app/window.h"
#include "guide/handbook.h"
#include "core/i18n.h"
#include "guide/knowledge.h"
#include "core/prefs.h"
#include "core/radio.h"
#include "core/saves.h"
#include "raylib.h"
#include "scenes/game.h"
#include "scenes/handbook_view.h"
#include "scenes/leave_box.h"
#include "scenes/mentor_view.h"
#include "scenes/notice.h"
#include "scenes/scenes.h"
#include "scenes/next_step.h"
#include "scenes/tutorial_view.h"
#include "term/font.h"
#include "term/split.h"

static void update(App *app, double dt);
static void draw(App *app);

/* A stall (window drag, breakpoint) should not skip the story. */
#define MAX_FRAME_SECONDS 0.1

typedef struct {
    void (*enter)(App *app);
    void (*update)(App *app, double dt);
    void (*draw)(App *app);
    void (*leave)(App *app);  /* NULL if there is nothing to save */
} Scene;

static const Scene scenes[] = {
    [SCENE_BOOT] = {boot_enter, boot_update, boot_draw, NULL},
    [SCENE_TITLE] = {title_enter, title_update, title_draw, NULL},
    [SCENE_DESK] = {desk_enter, desk_update, desk_draw, NULL},
    [SCENE_STUDIO] = {studio_enter, studio_update, studio_draw, studio_leave},
    [SCENE_ARENA] = {arena_enter, arena_update, arena_draw, arena_leave},
    [SCENE_STORY] = {story_enter, story_update, story_draw, NULL},
    [SCENE_GUIDE] = {guide_enter, guide_update, guide_draw, NULL},
    [SCENE_CATALOG] = {catalog_enter, catalog_update, catalog_draw, NULL},
    [SCENE_MEMORIES] = {memories_enter, memories_update, memories_draw, memories_leave},
    [SCENE_API] = {drill_enter, drill_update, drill_draw, drill_leave},
};

static bool playing(const App *app)
{
    return app->scene != SCENE_BOOT && app->scene != SCENE_TITLE;
}

static void enter_scene(App *app, SceneId scene)
{
    app->scene = scene;
    app->next_scene = scene;
    app->back.on = app->back.on && scene == SCENE_STUDIO;
    scenes[scene].enter(app);
    if (scene == SCENE_ARENA) {
        tutorial_event(&app->tutorial, TE_ENTER_ARENA);
    }
}

static void leave_scene(App *app)
{
    if (scenes[app->scene].leave != NULL) {
        scenes[app->scene].leave(app);
    }
    if (playing(app)) {
        game_keep(app);
    }
}

/* F1-F4 switch language, CRT, motion and contrast. The Arena and Rat
 * Memories use them for their own views, so there Ctrl+F1-F4 do it. */
static bool display_key(const App *app, int n)
{
    bool with_ctrl = key_ctrl() && IsKeyPressed(KEY_F1 + n - 1);
    const bool taken = app->scene == SCENE_ARENA || app->scene == SCENE_MEMORIES;
    return with_ctrl || (!taken && key_f(n));
}

/* Alt+N, P and M: the radio. With Option, a Mac also types a symbol. */
static void radio_keys(App *app)
{
    const bool next = IsKeyPressed(KEY_N);
    const bool prev = IsKeyPressed(KEY_P);
    const bool mode = IsKeyPressed(KEY_M);
    if (!key_alt() || !(next || prev || mode)) {
        return;
    }
    if (next) soundtrack_next(&app->soundtrack);
    if (prev) soundtrack_prev(&app->soundtrack);
    if (mode) {
        app->settings.music_mode = (app->settings.music_mode + 1) % MUSIC_MODES;
        snprintf(app->notice, sizeof app->notice, tr(S_RADIO_MODE_SET),
                 radio_mode_name((RadioMode)app->settings.music_mode, i18n_lang()));
        app->notice_until = app->time + 2.0;
    }
    key_discard_text();
}

static void handle_global_keys(App *app)
{
    if (display_key(app, 1)) {
        i18n_set_lang(i18n_lang() == LANG_PT ? LANG_EN : LANG_PT);
        snprintf(app->notice, sizeof app->notice, "%s: %s", tr(S_OPT_LANG), tr(S_OPT_LANG_NAME));
        app->notice_until = app->time + 1.6;
    }
    if (display_key(app, 2)) {
        app->settings.crt = !app->settings.crt;
        notice_say(app, S_OPT_CRT, app->settings.crt);
    }
    if (display_key(app, 3)) {
        app->settings.reduce_motion = !app->settings.reduce_motion;
        notice_say(app, S_OPT_MOTION, app->settings.reduce_motion);
    }
    if (display_key(app, 4)) {
        app->settings.high_contrast = !app->settings.high_contrast;
        notice_say(app, S_OPT_CONTRAST, app->settings.high_contrast);
    }
    radio_keys(app);
    if (IsKeyPressed(KEY_F11) || (key_alt() && IsKeyPressed(KEY_ENTER))) {
        ToggleBorderlessWindowed();
    }
    if (WindowShouldClose()) {
        app->quit = true;
    }
}

/* The handbook opens on the page that matches the screen. */
static void open_handbook(App *app)
{
    static const char *const page[] = {
        [SCENE_BOOT] = "travou",        [SCENE_TITLE] = "ratos",
        [SCENE_DESK] = "terminal",      [SCENE_STUDIO] = "travou",
        [SCENE_ARENA] = "arena",        [SCENE_STORY] = "guia-historia",
        [SCENE_GUIDE] = "programacao",  [SCENE_CATALOG] = "programacao",
        [SCENE_MEMORIES] = "heap",
        [SCENE_API] = "guia-arena",
    };
    const char *lesson = mentor_page(app);
    handbook_open(app, lesson != NULL ? lesson : page[app->scene]);
    tutorial_event(&app->tutorial, TE_HANDBOOK);
}

/* Says once, in a moment's line, which page an activity just revealed. */
static void tell_news(App *app)
{
    const char *page = knowledge_news();
    if (page != NULL && !app->tutorial.on) {
        snprintf(app->notice, sizeof app->notice, tr(S_HB_NEWS), handbook_page(handbook_index(page))->title[i18n_lang()]);
        app->notice_until = app->time + 3.0;
    }
}

static bool open_window(const StartOptions *start, int scale)
{
    bool hidden = start->dump_grid != NULL || start->script != NULL;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | (hidden ? FLAG_WINDOW_HIDDEN : 0));
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(LOGICAL_W * 2, LOGICAL_H * 2, "RatOS");
    if (!IsWindowReady()) {
        fprintf(stderr, "RatOS: could not open a window\n");
        return false;
    }
    if (start->frames == 0) {
        window_set_scale(scale);
    }
    Image icon = {(void *)icon_rgba, ICON_SIZE, ICON_SIZE, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    SetWindowIcon(icon); /* raylib copies it */
    SetWindowMinSize(80 * FONT_CELL_W, LOGICAL_H);
    SetExitKey(KEY_NULL);
    SetTargetFPS(start->script != NULL ? 0 : 60); /* a script runs as fast as it can */
    return true;
}

/* Adaptive musical context for the RAT-FM Radio Engine. */
static RadioContext radio_context_of(const App *app)
{
    switch (app->scene) {
    case SCENE_BOOT: return RADIO_CTX_BOOT;
    case SCENE_TITLE: return RADIO_CTX_TITLE;
    case SCENE_DESK: return RADIO_CTX_DESK;
    case SCENE_STUDIO: return RADIO_CTX_STUDIO;
    case SCENE_STORY: return RADIO_CTX_STORY;
    case SCENE_GUIDE: return RADIO_CTX_DESK;
    case SCENE_CATALOG: return RADIO_CTX_STUDIO;
    case SCENE_MEMORIES: return RADIO_CTX_STUDIO;
    case SCENE_API: return RADIO_CTX_STUDIO;
    case SCENE_ARENA: return (RadioContext)arena_music_context();
    default: return RADIO_CTX_DESK;
    }
}

static void show_cursor(SplitHold hold)
{
    static const int cursors[] = {
        [SPLIT_NONE] = MOUSE_CURSOR_DEFAULT,   [SPLIT_SIDEWAYS] = MOUSE_CURSOR_RESIZE_EW,
        [SPLIT_UPDOWN] = MOUSE_CURSOR_RESIZE_NS, [SPLIT_BOTH] = MOUSE_CURSOR_RESIZE_ALL,
    };
    static SplitHold shown = SPLIT_NONE;
    if (hold != shown) {
        SetMouseCursor(cursors[hold]);
        shown = hold;
    }
}

/* What covers the scene has the keys: the question before leaving, the
 * Handbook and R-07, and the keys that open them. */
static bool overlay_input(App *app)
{
    if (app->confirm_exit) {
        leave_box_input(app);
    } else if (handbook_is_open()) {
        handbook_input(app);
    } else if (mentor_is_open()) {
        mentor_input(app);
    } else if (key_mentor() && playing(app)) {
        mentor_open(app, MENTOR_TASKS);
    } else if (key_f(9) && app->scene != SCENE_BOOT) {
        open_handbook(app);
    } else {
        return false;
    }
    return true;
}

static void update_scene(App *app, double dt)
{
    const SceneId before = app->scene;
    const bool returning = app->back.on; /* a step aside, not a way out */
    const bool esc_hit = IsKeyPressed(KEY_ESCAPE);
    scenes[app->scene].update(app, dt);
    if (app->tutorial.on && app->tutorial.track == TRACK_CLASSIC && app->next_scene == SCENE_DESK) {
        app->next_scene = app->scene; /* the classic tour has no desk: leave it? */
        app->tutorial.leaving = true;
    } else if (esc_hit && app->next_scene != before && !returning && app->start.script == NULL &&
               before != SCENE_BOOT && before != SCENE_TITLE && !app->tutorial.leaving) {
        /* Ask the player to confirm before backing out of a scene via ESC. */
        app->confirm_exit = true;
        app->confirm_target = app->next_scene;
        app->confirm_sel = 0;
        app->next_scene = before;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

static void update(App *app, double dt)
{
    app->time += dt;
    if (app->confirm_exit) {
        split_release();
    } else {
        split_input(&app->pointer, app->time);
    }
    handle_global_keys(app);
    app->beeper.enabled = app->settings.audio;
    SetMasterVolume(app->settings.audio ? (float)app->settings.volume / VOLUME_STEPS : 0.0f);
    beeper_set_volume(&app->beeper, (float)app->settings.sfx_volume / VOLUME_STEPS);
    bool music_on = app->settings.audio && app->settings.music;
    soundtrack_update(&app->soundtrack, music_on, radio_context_of(app),
                      (RadioMode)app->settings.music_mode, app->settings.music_intensity,
                      (float)app->settings.music_volume / VOLUME_STEPS, (float)dt);
    if (music_on && soundtrack_poll_toast(&app->soundtrack, app->music_toast, sizeof app->music_toast)) {
        app->music_toast_until = app->time + 4.8;
    }
    i18n_show_ctrl_keys(app->settings.ctrl_keys);
    if (playing(app)) {
        saves_info()->seconds += dt;
    }
    if (!overlay_input(app) && !tutorial_input(app, dt)) {
        update_scene(app, dt);
    }
    if (app->next_scene != app->scene) {
        app->confirm_exit = false;
        leave_scene(app);
        enter_scene(app, app->next_scene);
    }
    tell_news(app);
    next_step_watch(app);
    if (app->start.script == NULL) {
        show_cursor(split_hold());
    }
}

static void draw(App *app)
{
    split_begin();
    if (handbook_is_open()) {
        handbook_draw(app);
    } else if (mentor_is_open()) {
        mentor_draw(app);
    } else {
        scenes[app->scene].draw(app);
        tutorial_draw(app);
    }
    notice_draw_music(app);
    leave_box_draw(app);
    notice_draw(app);
}

/* A script reads the grid, behind a hidden window: the picture is drawn
 * now and then, only to know that it can be. Where there is no graphics
 * card, drawing all of them took most of the time. */
static bool worth_drawing(bool scripted, bool last, int frame)
{
    return !scripted || last || record_on() || frame % 60 == 0;
}

static void run(App *app, Display *display, SavedPrefs *saved)
{
    const StartOptions *start = &app->start;
    bool scripted = start->script != NULL;
    bool fixed_clock = start->frames > 0 || scripted;
    const bool measure = scripted && start->soak;
    pace_start(measure);
    prefs_format(&(Preferences){app->settings, i18n_lang()}, saved->written);
    i18n_show_ctrl_keys(app->settings.ctrl_keys); /* the first scene already names keys */
    enter_scene(app, start->scene);
    for (int frame = 0; !app->quit; frame++) {
        double dt = fixed_clock ? 1.0 / 60.0 : fmin((double)GetFrameTime(), MAX_FRAME_SECONDS);
        pace_frame_begin();
        app->pointer = scripted ? script_press(&app->grid) : display_pointer(&app->grid, display);
        update(app, dt);
        startup_keep(app, saved, dt);
        pace_done(PACE_UPDATE);
        display_layout(app, display);
        draw(app);
        pace_done(PACE_GRID);
        script_check(&app->grid);
        bool last = scripted ? !script_running() : fixed_clock && frame + 1 >= start->frames;
        if (measure || worth_drawing(scripted, last, frame)) {
            display_draw(display, app, last ? start->screenshot : NULL);
        } else {
            PollInputEvents(); /* EndDrawing does it otherwise */
        }
        if (last && start->dump_grid != NULL && !grid_dump(&app->grid, start->dump_grid)) {
            fprintf(stderr, "RatOS: could not write %s\n", start->dump_grid);
        }
        pace_done(PACE_PICTURE);
        pace_frame_end((int)app->scene);
        app->quit = app->quit || last;
    }
    pace_report(display->crt.ready, app->beeper.ready, app->soundtrack.ready);
    leave_scene(app);
}

int main(int argc, char **argv)
{
    static App app;
    static Display display;
    static SavedPrefs saved;
    if (startup_flag(argc, argv, "--version")) {
        printf("RatOS %s\n", RATOS_VERSION);
        return 0;
    }
    if (!startup_configure(&app, &saved, argc, argv)) {
        return 2;
    }
    if (!open_window(&app.start, app.settings.window_scale)) {
        return 1;
    }
    if (!grid_init(&app.grid, SCREEN_COLS, SCREEN_ROWS)) {
        fprintf(stderr, "RatOS: out of memory\n");
        CloseWindow();
        return 1;
    }
    if (!display_init(&display)) {
        grid_free(&app.grid);
        CloseWindow();
        return 1;
    }
    beeper_init(&app.beeper, app.settings.audio);
    soundtrack_init(&app.soundtrack);
    app.beeper.heard = record_on() ? record_sound : NULL;

    const bool missing = app.start.script && app.start.soak &&
        (!display.crt.ready || (app.settings.audio && (!app.beeper.ready || !app.soundtrack.ready)));
    if (missing) {
        fprintf(stderr, "RatOS: soak requires CRT and the requested audio resources\n");
    } else {
        run(&app, &display, &saved);
    }

    record_close();
    startup_save(&app, &saved);
    soundtrack_free(&app.soundtrack);
    beeper_free(&app.beeper);
    display_free(&display);
    grid_free(&app.grid);
    CloseWindow();
    if (script_running()) {
        fprintf(stderr, "RatOS: the game closed before the script ended\n");
        return 1;
    }
    return script_failed() ? 1 : 0;
}
