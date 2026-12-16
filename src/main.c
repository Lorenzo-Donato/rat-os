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
#include "core/i18n.h"
#include "core/prefs.h"
#include "fx/crt.h"
#include "scenes/scenes.h"
#include "term/font.h"
#include "term/render.h"

#define LOGICAL_W (SCREEN_COLS * FONT_CELL_W)
#define LOGICAL_H (SCREEN_ROWS * FONT_CELL_H)

static void enter_scene(App *app, SceneId scene, double boot_time)
{
    app->scene = scene;
    app->next_scene = scene;
    switch (scene) {
    case SCENE_BOOT:
        boot_enter(app, boot_time);
        break;
    case SCENE_DESK:
        desk_enter(app);
        break;
    case SCENE_STUDIO:
        studio_enter(app);
        break;
    case SCENE_ARENA:
        arena_enter(app);
        break;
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
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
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

int main(int argc, char **argv)
{
    App app = {0};
    app.settings = settings_default();
    SmokeOptions smoke = {0, NULL, NULL, SCENE_BOOT, 0.0, false, 0, 0};

    /* Saved preferences first, so command-line flags can still override them. */
    char prefs_path[512];
    bool have_prefs = false;
    Preferences prefs = {app.settings, LANG_PT};
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--no-save") == 0) {
            smoke.no_save = true;
        }
    }
    if (!smoke.no_save && prefs_default_path(prefs_path, sizeof prefs_path)) {
        have_prefs = true;
        prefs_load(prefs_path, &prefs);
        app.settings = prefs.settings;
        i18n_set_lang(prefs.lang);
    }
    if (!settings_parse_args(argc, argv, &app.settings, &smoke)) {
        return 2;
    }
    bool fixed_clock = smoke.frames > 0;
    app.persist = !smoke.no_save;
    app.arena_workspace = smoke.arena_workspace;
    app.arena_turns = smoke.arena_turns;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | (smoke.dump_grid != NULL ? FLAG_WINDOW_HIDDEN : 0));
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(LOGICAL_W * 2, LOGICAL_H * 2, "RatOS");
    if (!IsWindowReady()) {
        fprintf(stderr, "RatOS: could not open a window\n");
        return 1;
    }
    if (!fixed_clock) {
        choose_window_size();
    }
    SetWindowMinSize(LOGICAL_W, LOGICAL_H);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    if (!grid_init(&app.grid, SCREEN_COLS, SCREEN_ROWS)) {
        fprintf(stderr, "RatOS: out of memory\n");
        CloseWindow();
        return 1;
    }

    TermRenderer renderer;
    if (!term_renderer_init(&renderer)) {
        fprintf(stderr, "RatOS: could not build the font atlas\n");
        grid_free(&app.grid);
        CloseWindow();
        return 1;
    }
    RenderTexture2D screen = LoadRenderTexture(LOGICAL_W, LOGICAL_H);
    SetTextureFilter(screen.texture, TEXTURE_FILTER_POINT);

    Crt crt = {0};
    crt_init(&crt, LOGICAL_W, LOGICAL_H);
    beeper_init(&app.beeper, app.settings.audio);

    enter_scene(&app, smoke.start_scene, smoke.boot_time);

    for (int frame = 0; !app.quit; frame++) {
        double dt = fixed_clock ? 1.0 / 60.0 : (double)GetFrameTime();
        if (dt > 0.1) {
            dt = 0.1; /* a stall (window drag, breakpoint) should not skip the story */
        }
        app.time += dt;

        handle_global_keys(&app);
        app.beeper.enabled = app.settings.audio;

        switch (app.scene) {
        case SCENE_BOOT: boot_update(&app, dt); break;
        case SCENE_DESK: desk_update(&app, dt); break;
        case SCENE_STUDIO: studio_update(&app, dt); break;
        case SCENE_ARENA: arena_update(&app, dt); break;
        }
        if (app.next_scene != app.scene) {
            enter_scene(&app, app.next_scene, 0.0);
        }
        switch (app.scene) {
        case SCENE_BOOT: boot_draw(&app); break;
        case SCENE_DESK: desk_draw(&app); break;
        case SCENE_STUDIO: studio_draw(&app); break;
        case SCENE_ARENA: arena_draw(&app); break;
        }

        RenderOptions options = {app.time, app.settings.high_contrast, app.settings.reduce_motion};
        BeginTextureMode(screen);
        term_renderer_draw(&renderer, &app.grid, &options);
        EndTextureMode();

        bool use_crt = app.settings.crt && crt.ready;
        CrtParams params = crt_params_default(app.settings.reduce_motion);
        params.time = (float)app.time;
        if (use_crt) {
            crt_update(&crt, screen.texture, &params);
        }

        BeginDrawing();
        ClearBackground(BLACK);
        Rectangle dest = fit(!use_crt);
        if (use_crt) {
            crt_draw(&crt, dest, &params);
        } else {
            Rectangle src = {0.0f, 0.0f, (float)LOGICAL_W, -(float)LOGICAL_H};
            DrawTexturePro(screen.texture, src, dest, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
        }

        bool last = fixed_clock && frame + 1 >= smoke.frames;
        if (last && smoke.screenshot != NULL) {
            rlDrawRenderBatchActive(); /* flush queued draws before reading pixels back */
            Image shot = LoadImageFromScreen();
            ExportImage(shot, smoke.screenshot);
            UnloadImage(shot);
        }
        EndDrawing();
        if (last && smoke.dump_grid != NULL && !grid_dump(&app.grid, smoke.dump_grid)) {
            fprintf(stderr, "RatOS: could not write %s\n", smoke.dump_grid);
        }
        if (last) {
            app.quit = true;
        }
    }

    if (app.scene == SCENE_ARENA) {
        arena_leave(&app);
    }
    if (have_prefs) {
        prefs.settings = app.settings;
        prefs.lang = i18n_lang();
        prefs_save(prefs_path, &prefs);
    }
    beeper_free(&app.beeper);
    crt_free(&crt);
    UnloadRenderTexture(screen);
    term_renderer_free(&renderer);
    grid_free(&app.grid);
    CloseWindow();
    return 0;
}
