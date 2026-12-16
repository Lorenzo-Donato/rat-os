/* RatOS: learn C inside an old computer inhabited by rats.
 *
 * Frame pipeline:
 *   scene -> Grid (cells: glyph + palette + attributes)
 *         -> TermRenderer draws it crisp into an 800 x 480 texture
 *         -> optional CRT passes (persistence, glow, scanlines, curvature)
 *         -> scaled into the window, letterboxed.
 * Information lives only in the grid; the CRT only decorates. */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "raylib.h"
#include "rlgl.h"

#include "app/app.h"
#include "app/keys.h"
#include "core/i18n.h"
#include "core/prefs.h"
#include "fx/crt.h"
#include "scenes/scenes.h"
#include "term/font.h"
#include "term/render.h"

#define LOGICAL_W (SCREEN_COLS * FONT_CELL_W)
#define LOGICAL_H (SCREEN_ROWS * FONT_CELL_H)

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
    [SCENE_DESK] = {desk_enter, desk_update, desk_draw, NULL},
    [SCENE_STUDIO] = {studio_enter, studio_update, studio_draw, studio_leave},
    [SCENE_ARENA] = {arena_enter, arena_update, arena_draw, arena_leave},
};

static void enter_scene(App *app, SceneId scene)
{
    app->scene = scene;
    app->next_scene = scene;
    scenes[scene].enter(app);
}

static void leave_scene(App *app)
{
    if (scenes[app->scene].leave != NULL) {
        scenes[app->scene].leave(app);
    }
}

/* Largest rectangle with the logical aspect that fits the window. Without
 * the CRT the scale is a whole number when possible, so pixels stay square. */
static Rectangle fit(bool integer_scale)
{
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float scale = fminf(sw / (float)LOGICAL_W, sh / (float)LOGICAL_H);
    if (integer_scale && scale >= 1.0f) {
        scale = floorf(scale);
    }
    float w = (float)LOGICAL_W * scale;
    float h = (float)LOGICAL_H * scale;
    Rectangle r = {floorf((sw - w) * 0.5f), floorf((sh - h) * 0.5f), w, h};
    return r;
}

static void choose_window_size(void)
{
    int monitor = GetCurrentMonitor();
    int mw = GetMonitorWidth(monitor);
    int mh = GetMonitorHeight(monitor);
    int scale = 2;
    while (scale > 1 && (LOGICAL_W * scale > mw - 40 || LOGICAL_H * scale > mh - 120)) {
        scale--;
    }
    SetWindowSize(LOGICAL_W * scale, LOGICAL_H * scale);
    SetWindowPosition((mw - LOGICAL_W * scale) / 2, (mh - LOGICAL_H * scale) / 2);
}

/* F1-F4 switch language, CRT, motion and contrast. The Arena uses
 * F1-F4 for its workspaces, so there (and anywhere) Ctrl+F1-F4 do it.
 * ESC quits from the desk and the boot; the other scenes use ESC to go
 * back to the desk. */
static void handle_global_keys(App *app)
{
    bool ctrl = key_ctrl();
    bool plain_f_keys = app->scene != SCENE_ARENA || ctrl;
    if (plain_f_keys && IsKeyPressed(KEY_F1)) {
        i18n_set_lang(i18n_lang() == LANG_PT ? LANG_EN : LANG_PT);
    }
    if (plain_f_keys && IsKeyPressed(KEY_F2)) {
        app->settings.crt = !app->settings.crt;
    }
    if (plain_f_keys && IsKeyPressed(KEY_F3)) {
        app->settings.reduce_motion = !app->settings.reduce_motion;
    }
    if (plain_f_keys && IsKeyPressed(KEY_F4)) {
        app->settings.high_contrast = !app->settings.high_contrast;
    }
    if (IsKeyPressed(KEY_F11)) {
        ToggleBorderlessWindowed();
    }
    bool scene_uses_escape = app->scene == SCENE_STUDIO || app->scene == SCENE_ARENA;
    if ((IsKeyPressed(KEY_ESCAPE) && !scene_uses_escape) || WindowShouldClose()) {
        app->quit = true;
    }
}

/* Where the player's preferences live; empty with --no-save. */
typedef struct {
    char path[512];
    Preferences prefs;
} Saved;

static bool has_flag(int argc, char **argv, const char *flag)
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return true;
        }
    }
    return false;
}

/* Saved preferences first, so command-line flags can still override them. */
static bool configure(App *app, SmokeOptions *smoke, Saved *saved, int argc, char **argv)
{
    app->settings = settings_default();
    saved->prefs = (Preferences){app->settings, LANG_PT};
    saved->path[0] = 0;
    if (!has_flag(argc, argv, "--no-save") && prefs_default_path(saved->path, sizeof saved->path)) {
        prefs_load(saved->path, &saved->prefs);
        app->settings = saved->prefs.settings;
        i18n_set_lang(saved->prefs.lang);
    }
    if (!settings_parse_args(argc, argv, &app->settings, smoke)) {
        return false;
    }
    app->persist = !smoke->no_save;
    app->boot_time = smoke->boot_time;
    app->arena_workspace = smoke->arena_workspace;
    app->arena_turns = smoke->arena_turns;
    return true;
}

static void save_preferences(const App *app, Saved *saved)
{
    if (saved->path[0] != 0) {
        saved->prefs.settings = app->settings;
        saved->prefs.lang = i18n_lang();
        prefs_save(saved->path, &saved->prefs);
    }
}

/* Everything between the grid and the window. */
typedef struct {
    TermRenderer renderer;
    RenderTexture2D screen;
    Crt crt;
} Display;

static bool open_window(const SmokeOptions *smoke)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | (smoke->dump_grid != NULL ? FLAG_WINDOW_HIDDEN : 0));
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(LOGICAL_W * 2, LOGICAL_H * 2, "RatOS");
    if (!IsWindowReady()) {
        fprintf(stderr, "RatOS: could not open a window\n");
        return false;
    }
    if (smoke->frames == 0) {
        choose_window_size();
    }
    SetWindowMinSize(LOGICAL_W, LOGICAL_H);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    return true;
}

static bool display_init(Display *d)
{
    if (!term_renderer_init(&d->renderer)) {
        fprintf(stderr, "RatOS: could not build the font atlas\n");
        return false;
    }
    d->screen = LoadRenderTexture(LOGICAL_W, LOGICAL_H);
    SetTextureFilter(d->screen.texture, TEXTURE_FILTER_POINT);
    crt_init(&d->crt, LOGICAL_W, LOGICAL_H);
    return true;
}

static void display_free(Display *d)
{
    crt_free(&d->crt);
    UnloadRenderTexture(d->screen);
    term_renderer_free(&d->renderer);
}

static void save_screenshot(const char *path)
{
    rlDrawRenderBatchActive(); /* flush queued draws before reading pixels back */
    Image shot = LoadImageFromScreen();
    ExportImage(shot, path);
    UnloadImage(shot);
}

/* Draws the grid into the window; screenshot may be NULL. */
static void display_draw(Display *d, const App *app, const char *screenshot)
{
    RenderOptions options = {app->time, app->settings.high_contrast, app->settings.reduce_motion};
    BeginTextureMode(d->screen);
    term_renderer_draw(&d->renderer, &app->grid, &options);
    EndTextureMode();

    bool use_crt = app->settings.crt && d->crt.ready;
    CrtParams params = crt_params_default(app->settings.reduce_motion);
    params.time = (float)app->time;
    if (use_crt) {
        crt_update(&d->crt, d->screen.texture, &params);
    }

    BeginDrawing();
    ClearBackground(BLACK);
    Rectangle dest = fit(!use_crt);
    if (use_crt) {
        crt_draw(&d->crt, dest, &params);
    } else {
        Rectangle src = {0.0f, 0.0f, (float)LOGICAL_W, -(float)LOGICAL_H};
        DrawTexturePro(d->screen.texture, src, dest, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    }
    if (screenshot != NULL) {
        save_screenshot(screenshot);
    }
    EndDrawing();
}

static void update(App *app, double dt)
{
    app->time += dt;
    handle_global_keys(app);
    app->beeper.enabled = app->settings.audio;
    scenes[app->scene].update(app, dt);
    if (app->next_scene != app->scene) {
        leave_scene(app);
        enter_scene(app, app->next_scene);
    }
}

static void run(App *app, Display *display, const SmokeOptions *smoke)
{
    bool fixed_clock = smoke->frames > 0;
    enter_scene(app, smoke->start_scene);
    for (int frame = 0; !app->quit; frame++) {
        double dt = fixed_clock ? 1.0 / 60.0 : fmin((double)GetFrameTime(), MAX_FRAME_SECONDS);
        bool last = fixed_clock && frame + 1 >= smoke->frames;
        update(app, dt);
        scenes[app->scene].draw(app);
        display_draw(display, app, last ? smoke->screenshot : NULL);
        if (last && smoke->dump_grid != NULL && !grid_dump(&app->grid, smoke->dump_grid)) {
            fprintf(stderr, "RatOS: could not write %s\n", smoke->dump_grid);
        }
        app->quit = app->quit || last;
    }
    leave_scene(app);
}

int main(int argc, char **argv)
{
    static App app;
    static Display display;
    static Saved saved;
    SmokeOptions smoke = {0};
    if (!configure(&app, &smoke, &saved, argc, argv)) {
        return 2;
    }
    if (!open_window(&smoke)) {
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

    run(&app, &display, &smoke);

    save_preferences(&app, &saved);
    beeper_free(&app.beeper);
    display_free(&display);
    grid_free(&app.grid);
    CloseWindow();
    return 0;
}
