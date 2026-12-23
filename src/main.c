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
#include <string.h>

#include "raylib.h"
#include "rlgl.h"

#include "app/app.h"
#include "app/icon_data.h"
#include "app/keys.h"
#include "app/record.h"
#include "app/script.h"
#include "app/window.h"
#include "core/files.h"
#include "core/i18n.h"
#include "core/prefs.h"
#include "core/radio.h"
#include "core/saves.h"
#include "fx/crt.h"
#include "scenes/game.h"
#include "scenes/handbook_view.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "term/utf8.h"
#include "scenes/tutorial_view.h"
#include "term/font.h"
#include "term/render.h"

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
};

static bool playing(const App *app)
{
    return app->scene != SCENE_BOOT && app->scene != SCENE_TITLE;
}

static void enter_scene(App *app, SceneId scene)
{
    app->scene = scene;
    app->next_scene = scene;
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

/* Largest rectangle with the logical aspect that fits the window. Without
 * the CRT the scale is a whole number when possible, so pixels stay square. */
static Rectangle fit(bool integer_scale, int width, int height)
{
    float sw = (float)GetScreenWidth();
    float sh = (float)GetScreenHeight();
    float scale = fminf(sw / (float)width, sh / (float)height);
    if (integer_scale && scale >= 1.0f) {
        scale = floorf(scale);
    }
    float w = (float)width * scale;
    float h = (float)height * scale;
    Rectangle r = {floorf((sw - w) * 0.5f), floorf((sh - h) * 0.5f), w, h};
    return r;
}

/* F1-F4 switch language, CRT, motion and contrast. The Arena uses them
 * for its workspaces, so there Ctrl+F1-F4 do it. */
static bool display_key(const App *app, int n)
{
    bool with_ctrl = key_ctrl() && IsKeyPressed(KEY_F1 + n - 1);
    return with_ctrl || (app->scene != SCENE_ARENA && key_f(n));
}

/* A short line over the help bar, so a global key shows what it did. */
static void said(App *app, StrId what, bool on)
{
    snprintf(app->notice, sizeof app->notice, "%s: %s", tr(what), tr(on ? S_ON : S_OFF));
    app->notice_until = app->time + 1.6;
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
        said(app, S_OPT_CRT, app->settings.crt);
    }
    if (display_key(app, 3)) {
        app->settings.reduce_motion = !app->settings.reduce_motion;
        said(app, S_OPT_MOTION, app->settings.reduce_motion);
    }
    if (display_key(app, 4)) {
        app->settings.high_contrast = !app->settings.high_contrast;
        said(app, S_OPT_CONTRAST, app->settings.high_contrast);
    }
    if (key_alt() && IsKeyPressed(KEY_N)) {
        soundtrack_next(&app->soundtrack);
    }
    if (key_alt() && IsKeyPressed(KEY_P)) {
        soundtrack_prev(&app->soundtrack);
    }
    if (key_alt() && IsKeyPressed(KEY_M)) {
        app->settings.music_mode = (app->settings.music_mode + 1) % MUSIC_MODES;
        snprintf(app->notice, sizeof app->notice, tr(S_RADIO_MODE_SET),
                 radio_mode_name((RadioMode)app->settings.music_mode, i18n_lang()));
        app->notice_until = app->time + 2.0;
    }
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
    };
    handbook_open(page[app->scene], app->scene == SCENE_STUDIO ? studio_hint() : NULL);
    tutorial_event(&app->tutorial, TE_HANDBOOK);
}

/* Where the player's preferences live; empty with --no-save. */
typedef struct {
    char path[512];
    Preferences prefs;
    char written[PREFS_TEXT_BYTES]; /* what the file holds */
    char pending[PREFS_TEXT_BYTES]; /* what changed, until it settles */
    double age;                     /* seconds since it last changed */
} Saved;

/* The index of a flag, or 0. */
static int find_flag(int argc, char **argv, const char *flag)
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return i;
        }
    }
    return 0;
}

/* The folder for preferences and saves. */
static bool data_dir(int argc, char **argv, char *out, size_t size)
{
    int i = find_flag(argc, argv, "--data");
    if (find_flag(argc, argv, "--no-save")) {
        return false;
    }
    if (i > 0 && i + 1 < argc) {
        snprintf(out, size, "%s", argv[i + 1]);
        return true;
    }
    /* Portable mode: a portable.txt beside the executable keeps everything
     * in a data folder beside it too. Never present in installed builds. */
    const char *here = GetApplicationDirectory();
    char marker[512];
    snprintf(marker, sizeof marker, "%sportable.txt", here);
    if (FileExists(marker)) {
        snprintf(out, size, "%sdata", here);
        return file_make_dir(out);
    }
    if (!data_file_path("", out, size)) {
        return false;
    }
    out[strlen(out) - 1] = 0; /* the separator */
    return true;
}

/* Saved preferences first, so command-line flags can still override them. */
static bool configure(App *app, Saved *saved, int argc, char **argv)
{
    app->settings = settings_default();
    app->start.studio_step = -1;
    app->start.tutorial = -1;
    saved->prefs = (Preferences){app->settings, LANG_PT};
    saved->path[0] = 0;
    char dir[480];
    if (data_dir(argc, argv, dir, sizeof dir)) {
        snprintf(saved->path, sizeof saved->path, "%s/settings.ini", dir);
        prefs_load(saved->path, &saved->prefs);
        app->settings = saved->prefs.settings;
        i18n_set_lang(saved->prefs.lang);
        saves_init(dir, tr(S_SV_LEGACY));
    }
    if (!settings_parse_args(argc, argv, &app->settings, &app->start)) {
        return false;
    }
    if (app->start.script != NULL && !script_load(app->start.script)) {
        fprintf(stderr, "RatOS: could not read %s\n", app->start.script);
        return false;
    }
    if (app->start.record != NULL && (app->start.script == NULL || !record_open(app->start.record))) {
        fprintf(stderr, "RatOS: could not record to %s (it needs --script too)\n", app->start.record);
        return false;
    }
    if (app->start.scene != SCENE_BOOT && app->start.scene != SCENE_TITLE) {
        game_begin_directly(app);
    }
    return true;
}

static void save_preferences(const App *app, Saved *saved)
{
    if (saved->path[0] != 0) {
        saved->prefs.settings = app->settings;
        saved->prefs.lang = i18n_lang();
        prefs_format(&saved->prefs, saved->written);
        prefs_save(saved->path, &saved->prefs);
    }
}

/* A crash or a power cut must not undo the settings or the Academy's
 * check-in: a change is written once it stands still for a moment, so
 * dragging a volume does not write a file per step. */
static void keep_preferences(const App *app, Saved *saved, double dt)
{
    static const double settle_seconds = 0.5;
    char now[PREFS_TEXT_BYTES];
    prefs_format(&(Preferences){app->settings, i18n_lang()}, now);
    if (strcmp(now, saved->pending) != 0) {
        memcpy(saved->pending, now, sizeof now);
        saved->age = 0.0;
    }
    saved->age += dt;
    if (saved->age >= settle_seconds && strcmp(now, saved->written) != 0) {
        save_preferences(app, saved);
    }
}

/* Everything between the grid and the window. */
typedef struct {
    TermRenderer renderer;
    Rectangle picture;
    float curvature;
    RenderTexture2D screen;
    Crt crt;
    float rest;      /* 0 to 1: how much the CRT gives way to the text */
} Display;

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

/* Preserve the cell aspect and font scale. Dense Arena overlays
 * keep their reference canvas. Scripts can request a specific grid. */
static void layout(App *app, Display *d)
{
    int cols = SCREEN_COLS, rows = SCREEN_ROWS;
    bool book = handbook_is_open();
    if (book || app->scene != SCENE_ARENA || arena_flexible()) {
        if (app->start.grid_cols) {
            cols = app->start.grid_cols;
            rows = app->start.grid_rows;
        } else if ((!app->start.script || app->start.soak) && !app->start.frames) {
            int w = GetScreenWidth(), h = GetScreenHeight();
            int scale = h / LOGICAL_H;
            if (scale > w / LOGICAL_W) scale = w / LOGICAL_W;
            if (scale < 1) scale = 1;
            cols = w / (FONT_CELL_W * scale);
            rows = h / (FONT_CELL_H * scale);
        }
        int min_cols = !book && !app->tutorial.on && app->scene == SCENE_STUDIO ? 80 : SCREEN_COLS;
        cols = cols < min_cols ? min_cols : cols > 144 ? 144 : cols;
        rows = rows < SCREEN_ROWS ? SCREEN_ROWS : rows > 48 ? 48 : rows;
    }
    if (cols == app->grid.cols && rows == app->grid.rows) return;
    Grid next;
    if (!grid_init(&next, cols, rows)) return;
    int width = cols * FONT_CELL_W, height = rows * FONT_CELL_H;
    RenderTexture2D target = LoadRenderTexture(width, height);
    if (!IsRenderTextureValid(target)) {
        grid_free(&next);
        return;
    }
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
    grid_free(&app->grid);
    app->grid = next;
    UnloadRenderTexture(d->screen);
    d->screen = target;
    crt_resize(&d->crt, width, height);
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

/* Something to read is on the screen. */
static bool reading(const App *app)
{
    return handbook_is_open() || app->scene == SCENE_STUDIO || (app->scene == SCENE_ARENA && arena_shows_text());
}

/* The CRT as it is now: it softens over code, and comes back, in a
 * quarter of a second. */
static CrtParams crt_now(Display *d, const App *app)
{
    const float step = app->settings.reduce_motion ? 1.0f : 4.0f / 60.0f;
    const float goal = app->settings.crt_rest && reading(app) ? 1.0f : 0.0f;
    d->rest = goal > d->rest ? fminf(goal, d->rest + step) : fmaxf(goal, d->rest - step);
    CrtParams params = crt_soften(crt_params(app->settings.crt_level, app->settings.reduce_motion), d->rest);
    params.time = (float)app->time;
    return params;
}

/* Draws the grid into the window; screenshot may be NULL. */
static void display_draw(Display *d, const App *app, const char *screenshot)
{
    RenderOptions options = {app->time, app->settings.high_contrast, app->settings.reduce_motion};
    BeginTextureMode(d->screen);
    term_renderer_draw(&d->renderer, &app->grid, &options);
    EndTextureMode();

    bool use_crt = app->settings.crt && d->crt.ready;
    const CrtParams params = crt_now(d, app);
    if (use_crt) {
        crt_update(&d->crt, d->screen.texture, &params);
    }

    BeginDrawing();
    ClearBackground(BLACK);
    int width = d->screen.texture.width, height = d->screen.texture.height;
    Rectangle dest = fit(!use_crt, width, height);
    d->picture = dest;
    d->curvature = use_crt ? params.curvature : 0.0f;
    if (use_crt) {
        crt_draw(&d->crt, dest, &params);
    } else {
        Rectangle src = {0.0f, 0.0f, (float)width, -(float)height};
        DrawTexturePro(d->screen.texture, src, dest, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    }
    if (screenshot != NULL) {
        save_screenshot(screenshot);
    }
    if (record_on()) {
        rlDrawRenderBatchActive();
        record_frame();
    }
    EndDrawing();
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
    case SCENE_ARENA: return (RadioContext)arena_music_context();
    default: return RADIO_CTX_DESK;
    }
}

static StrId confirm_message_for(SceneId target)
{
    switch (target) {
    case SCENE_TITLE: return S_CONF_TO_TITLE;
    case SCENE_DESK: return S_CONF_TO_DESK;
    case SCENE_STORY: return S_CONF_TO_STORY;
    case SCENE_CATALOG: return S_CONF_TO_CATALOG;
    default: return S_CONF_TO_BACK;
    }
}

static void confirm_box_rect(const Grid *g, int *bx, int *by, int *bw, int *bh)
{
    int w = 54;
    if (w > g->cols - 6) w = g->cols - 6;
    int h = 9;
    *bw = w;
    *bh = h;
    *bx = (g->cols - w) / 2;
    *by = (g->rows - h) / 2;
}

static void confirm_exit_input(App *app)
{
    int bx, by, bw, bh;
    confirm_box_rect(&app->grid, &bx, &by, &bw, &bh);
    int btn_y = by + bh - 3;
    int yes_x = bx + 4;
    int yes_w = (bw - 10) / 2;
    int no_x = yes_x + yes_w + 2;
    int no_w = bw - 8 - yes_w - 2;

    if (app->pointer.y == btn_y) {
        if (app->pointer.x >= yes_x && app->pointer.x < yes_x + yes_w) {
            app->confirm_sel = 0;
            if (app->pointer.pressed) {
                app->confirm_exit = false;
                app->next_scene = app->confirm_target;
                beeper_play(&app->beeper, BEEP_TICK);
                return;
            }
        } else if (app->pointer.x >= no_x && app->pointer.x < no_x + no_w) {
            app->confirm_sel = 1;
            if (app->pointer.pressed) {
                app->confirm_exit = false;
                beeper_play(&app->beeper, BEEP_KEY);
                return;
            }
        }
    } else if (app->pointer.pressed &&
               (app->pointer.x < bx || app->pointer.x >= bx + bw ||
                app->pointer.y < by || app->pointer.y >= by + bh)) {
        app->confirm_exit = false;
        beeper_play(&app->beeper, BEEP_KEY);
        return;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_TAB)) {
        app->confirm_sel = 1 - app->confirm_sel;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_N)) {
        app->confirm_exit = false;
        beeper_play(&app->beeper, BEEP_KEY);
    } else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_Y)) {
        app->confirm_exit = false;
        app->next_scene = app->confirm_target;
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        app->confirm_exit = false;
        if (app->confirm_sel == 0) {
            app->next_scene = app->confirm_target;
            beeper_play(&app->beeper, BEEP_TICK);
        } else {
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }
    key_discard_text();
}

static void draw_confirm_exit(App *app)
{
    if (!app->confirm_exit) {
        return;
    }
    Grid *g = &app->grid;
    int bx, by, bw, bh;
    confirm_box_rect(g, &bx, &by, &bw, &bh);
    Style frame = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Style text = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    grid_window(g, bx, by, bw, bh, tr(S_CONF_TITLE), BOX_DOUBLE, frame);
    grid_print_wrapped(g, bx + 3, by + 2, bw - 6, 3, tr(confirm_message_for(app->confirm_target)), text);

    int btn_y = by + bh - 3;
    int yes_x = bx + 4;
    int yes_w = (bw - 10) / 2;
    int no_x = yes_x + yes_w + 2;
    int no_w = bw - 8 - yes_w - 2;
    Style yes_st = app->confirm_sel == 0 ? style_of(PAL_BG, PAL_AMBER, ATTR_NONE)
                                         : style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    Style no_st = app->confirm_sel == 1 ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
                                        : style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, yes_x, btn_y, yes_w, ' ', yes_st);
    grid_print_n(g, yes_x + 2, btn_y, tr(S_CONF_YES), yes_w - 3, yes_st);
    grid_hline(g, no_x, btn_y, no_w, ' ', no_st);
    grid_print_n(g, no_x + 2, btn_y, tr(S_CONF_NO), no_w - 3, no_st);
    grid_print_n(g, bx + 3, by + bh - 2, tr(S_CONF_HELP), bw - 6, dim);
}

static void update(App *app, double dt)
{
    app->time += dt;
    split_frame_begin();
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
    if (app->confirm_exit) {
        confirm_exit_input(app);
    } else if (handbook_is_open()) {
        handbook_input(app);
    } else if (key_f(9) && app->scene != SCENE_BOOT) {
        open_handbook(app);
    } else if (!tutorial_input(app, dt)) {
        SceneId before = app->scene;
        bool esc_hit = IsKeyPressed(KEY_ESCAPE);
        scenes[app->scene].update(app, dt);
        if (app->tutorial.on && app->tutorial.track == TRACK_CLASSIC && app->next_scene == SCENE_DESK) {
            app->next_scene = app->scene; /* the classic tour has no desk: leave it? */
            app->tutorial.leaving = true;
        } else if (esc_hit && app->next_scene != before && app->start.script == NULL &&
                   before != SCENE_BOOT && before != SCENE_TITLE && !app->tutorial.leaving) {
            /* Ask the player to confirm before backing out of a scene via ESC. */
            app->confirm_exit = true;
            app->confirm_target = app->next_scene;
            app->confirm_sel = 0;
            app->next_scene = before;
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }
    if (app->next_scene != app->scene) {
        app->confirm_exit = false;
        leave_scene(app);
        enter_scene(app, app->next_scene);
    }
    split_frame_end(app->start.script != NULL);
}

/* What a global key just did, for a moment: scripted runs keep the screen
 * deterministic, and the setting itself is what they check. */
static void draw_notice(App *app)
{
    if (app->start.script != NULL || app->notice[0] == 0 || app->time > app->notice_until) {
        return;
    }
    int width = (int)utf8_length(app->notice);
    int x = (app->grid.cols - width) / 2;
    Style st = style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE);
    grid_hline(&app->grid, x - 2, app->grid.rows - 1, width + 4, ' ', st);
    grid_print(&app->grid, x, app->grid.rows - 1, app->notice, st);
}

/* Non-intrusive RAT-FM "Now Playing" toast shown when a track starts or
 * cycles. Skipped during scripted runs so automated checks stay exact. */
static void draw_music_toast(App *app)
{
    if (app->start.script != NULL || !app->settings.audio || !app->settings.music ||
        app->music_toast[0] == 0 || app->time > app->music_toast_until) {
        return;
    }
    int width = (int)utf8_length(app->music_toast);
    int box_w = width + 4;
    if (box_w > app->grid.cols - 2) {
        box_w = app->grid.cols - 2;
    }
    int x = app->grid.cols - box_w - 1;
    int y = 1;
    Style pill = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
    Style edge = style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(&app->grid, x, y, box_w, ' ', pill);
    grid_put(&app->grid, x, y, 0x258c, edge);
    grid_print_n(&app->grid, x + 2, y, app->music_toast, box_w - 3, pill);
}

static void draw(App *app)
{
    if (handbook_is_open()) {
        handbook_draw(app);
    } else {
        scenes[app->scene].draw(app);
        tutorial_draw(app);
    }
    draw_music_toast(app);
    draw_confirm_exit(app);
    draw_notice(app);
}

/* A script reads the grid, behind a hidden window: the picture is drawn
 * now and then, only to know that it can be. Where there is no graphics
 * card, drawing all of them took most of the time. */
static bool worth_drawing(bool scripted, bool last, int frame)
{
    return !scripted || last || record_on() || frame % 60 == 0;
}

/* Both GetMousePosition and the last destination use window coordinates,
 * including on HiDPI displays. Leave black borders outside the grid. */
static GridPointer read_pointer(const Grid *g, const Display *d)
{
    GridPointer p = {.x = -1, .y = -1};
    Rectangle box = d->picture;
    Vector2 mouse = GetMousePosition();
    if (box.width > 0 && box.height > 0 &&
        grid_point(g, (mouse.x - box.x) / box.width, (mouse.y - box.y) / box.height, d->curvature, &p.x, &p.y)) {
        p.down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        p.pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        p.wheel = GetMouseWheelMove();
    }
    return p;
}

static void run(App *app, Display *display, Saved *saved)
{
    const StartOptions *start = &app->start;
    bool scripted = start->script != NULL;
    bool fixed_clock = start->frames > 0 || scripted;
    const bool measure = scripted && start->soak;
    int frames = 0;
    double total = 0, peak = 0, builds = 0, steps = 0;
    int build_count = 0, step_count = 0;
    prefs_format(&(Preferences){app->settings, i18n_lang()}, saved->written);
    enter_scene(app, start->scene);
    for (int frame = 0; !app->quit; frame++) {
        double dt = fixed_clock ? 1.0 / 60.0 : fmin((double)GetFrameTime(), MAX_FRAME_SECONDS);
        const double begin = measure ? GetTime() : 0;
        if (scripted) script_press(&app->pointer);
        else app->pointer = read_pointer(&app->grid, display);
        const bool build = measure && IsKeyPressed(KEY_F5);
        const bool step = measure && IsKeyPressed(KEY_F7);
        update(app, dt);
        keep_preferences(app, saved, dt);
        if (build || step) {
            const double elapsed = GetTime() - begin;
            if (build) { builds += elapsed; build_count++; }
            if (step) { steps += elapsed; step_count++; }
        }
        layout(app, display);
        draw(app);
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
        if (measure) {
            const double elapsed = GetTime() - begin;
            total += elapsed;
            peak = fmax(peak, elapsed);
            frames++;
        }
        app->quit = app->quit || last;
    }
    if (measure && frames) {
        printf("frames=%d mean_ms=%.3f max_ms=%.3f F5_updates=%d F5_ms=%.3f F7_updates=%d F7_ms=%.3f crt=%d audio=%d music=%d\n",
               frames, total * 1000 / frames, peak * 1000, build_count, build_count ? builds * 1000 / build_count : 0,
               step_count, step_count ? steps * 1000 / step_count : 0, display->crt.ready,
               app->beeper.ready, app->soundtrack.ready);
    }
    leave_scene(app);
}

int main(int argc, char **argv)
{
    static App app;
    static Display display;
    static Saved saved;
    if (find_flag(argc, argv, "--version")) {
        printf("RatOS %s\n", RATOS_VERSION);
        return 0;
    }
    if (!configure(&app, &saved, argc, argv)) {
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
    save_preferences(&app, &saved);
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
