/* From the grid to the window. */
#include <math.h>
#include <stdio.h>

#include "app/app.h"
#include "app/display.h"
#include "app/record.h"
#include "app/window.h"
#include "fx/crt.h"
#include "raylib.h"
#include "rlgl.h"
#include "scenes/handbook_view.h"
#include "scenes/scenes.h"
#include "term/font.h"
#include "term/render.h"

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

bool display_init(Display *d)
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
void display_layout(App *app, Display *d)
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

void display_free(Display *d)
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
void display_draw(Display *d, const App *app, const char *screenshot)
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

/* Both GetMousePosition and the last destination use window coordinates,
 * including on HiDPI displays. Leave black borders outside the grid. */
GridPointer display_pointer(const Grid *g, const Display *d)
{
    GridPointer p = {.x = -1, .y = -1};
    Rectangle box = d->picture;
    Vector2 mouse = GetMousePosition();
    if (box.width <= 0 || box.height <= 0) {
        return p;
    }
    const float u = (mouse.x - box.x) / box.width, v = (mouse.y - box.y) / box.height;
    grid_nearest(g, u, v, d->curvature, &p.near_x, &p.near_y);
    p.held = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    p.right = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    if (grid_point(g, u, v, d->curvature, &p.x, &p.y)) {
        p.right_pressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
        p.down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        p.pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        p.wheel = GetMouseWheelMove();
    }
    return p;
}
