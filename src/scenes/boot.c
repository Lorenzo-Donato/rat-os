#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "scenes/scenes.h"
#include "term/utf8.h"

/* The boot sequence is a timeline: what is on screen is a pure function
 * of the elapsed time, so it can be skipped, replayed or captured at any
 * moment. Sounds fire when the clock crosses an event. */

typedef enum {
    DEV_OK,
    DEV_WARN,
    DEV_FAIL,
} DeviceStatus;

typedef struct {
    double at;
    StrId label;
    DeviceStatus status;
    int note; /* StrId, or -1 */
} DeviceLine;

static const DeviceLine devices[] = {
    {2.3, S_DEV_KEYBOARD, DEV_OK, -1},
    {2.6, S_DEV_MONITOR, DEV_OK, -1},
    {2.9, S_DEV_TAPE, DEV_WARN, S_DEV_TAPE_NOTE},
    {3.4, S_DEV_SECTOR7, DEV_FAIL, S_DEV_SECTOR7_NOTE},
    {3.9, S_DEV_COLONY, DEV_OK, S_DEV_COLONY_NOTE},
};
#define DEVICE_COUNT ((int)(sizeof devices / sizeof devices[0]))

enum {
    T_CPU = 0,
    T_MEM_START,
    T_MEM_END,
    T_KERNEL_START,
    T_KERNEL_END,
    T_LOGO,
    T_TAGLINE_END,
    T_SUBTAGLINE,
    T_TITLE,
    T_COUNT
};

static const double timeline[T_COUNT] = {
    [T_CPU] = 0.4,
    [T_MEM_START] = 0.8,
    [T_MEM_END] = 2.0,
    [T_KERNEL_START] = 4.4,
    [T_KERNEL_END] = 5.8,
    [T_LOGO] = 6.2,
    [T_TAGLINE_END] = 7.8,
    [T_SUBTAGLINE] = 8.2,
    [T_TITLE] = 10.0,
};

#define MEMORY_KB 640

static double clock_s;

static bool crossed(double before, double now, double at)
{
    return before < at && now >= at;
}

void boot_enter(App *app)
{
    clock_s = app->start.boot_time;
    app->start.boot_time = 0.0;
    if (clock_s <= 0.0) {
        beeper_play(&app->beeper, BEEP_BOOT);
    }
}

static bool any_key_pressed(void)
{
    bool any = false;
    int key;
    while ((key = GetKeyPressed()) != 0) {
        if (key < KEY_F1 || key > KEY_F12) { /* settings keys do not skip */
            any = true;
        }
    }
    while (key_char() != 0) {
        any = true;
    }
    return any;
}

void boot_update(App *app, double dt)
{
    double before = clock_s;
    bool logo = clock_s >= timeline[T_LOGO];
    bool key = any_key_pressed();
    if (clock_s >= timeline[T_TITLE] || (logo && key)) {
        app->next_scene = SCENE_TITLE;
        return;
    }
    if (key) {
        clock_s = timeline[T_LOGO];
        return;
    }

    clock_s += dt;
    if (crossed(before, clock_s, timeline[T_MEM_END])) {
        beeper_play(&app->beeper, BEEP_TICK);
    }
    for (int i = 0; i < DEVICE_COUNT; i++) {
        if (crossed(before, clock_s, devices[i].at)) {
            beeper_play(&app->beeper, devices[i].status == DEV_FAIL ? BEEP_FAULT : BEEP_TICK);
        }
    }
    if (crossed(before, clock_s, timeline[T_LOGO])) {
        beeper_play(&app->beeper, BEEP_BOOT);
    }
}

static double progress(double from, double to)
{
    if (clock_s <= from) {
        return 0.0;
    }
    if (clock_s >= to) {
        return 1.0;
    }
    return (clock_s - from) / (to - from);
}

static void draw_bios(App *app)
{
    Grid *g = &app->grid;
    Style text = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    Style bright = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    Style amber = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Style fault = style_of(PAL_FAULT, PAL_BG, ATTR_NONE);

    grid_print(g, 2, 1, tr(S_BIOS_TITLE), bright);
    art_rat_badge(g, g->cols - 30, 1, amber);

    if (clock_s >= timeline[T_CPU]) {
        grid_print(g, 2, 3, tr(S_BIOS_CPU), text);
    }

    if (clock_s >= timeline[T_MEM_START]) {
        int col = 2 + grid_print(g, 2, 4, tr(S_MEMTEST), text) + 1;
        int kb = (int)(progress(timeline[T_MEM_START], timeline[T_MEM_END]) * MEMORY_KB);
        char buf[32];
        snprintf(buf, sizeof buf, "%3d KB", kb);
        col += grid_print(g, col, 4, buf, bright);
        if (clock_s >= timeline[T_MEM_END]) {
            grid_print(g, col + 1, 4, "OK", bright);
        }
    }

    for (int i = 0; i < DEVICE_COUNT; i++) {
        const DeviceLine *d = &devices[i];
        int row = 6 + i;
        /* the label starts probing a little before the verdict */
        if (clock_s < d->at - 0.25) {
            continue;
        }
        int used = grid_print(g, 2, row, tr(d->label), text);
        int dots_end = 50;
        double probe = progress(d->at - 0.25, d->at);
        int dots = (int)(probe * (double)(dots_end - (3 + used)));
        grid_hline(g, 3 + used, row, dots, '.', dim);
        if (clock_s < d->at) {
            continue;
        }
        Style status_style = d->status == DEV_OK ? bright : d->status == DEV_WARN ? amber : fault;
        StrId status = d->status == DEV_OK ? S_STATUS_OK : d->status == DEV_WARN ? S_STATUS_WARN : S_STATUS_FAIL;
        if (d->status == DEV_FAIL) {
            status_style.attr = ATTR_SHAKE;
        }
        grid_print(g, dots_end + 1, row, tr(status), status_style);
        if (d->note >= 0) {
            Style note = d->status == DEV_OK ? dim : status_style;
            note.attr = ATTR_NONE;
            grid_print(g, dots_end + 10, row, tr((StrId)d->note), note);
        }
    }

    if (clock_s >= timeline[T_KERNEL_START]) {
        int row = 6 + DEVICE_COUNT + 2;
        grid_print(g, 2, row, tr(S_LOADING_KERNEL), text);
        const int bar = 40;
        int filled = (int)(progress(timeline[T_KERNEL_START], timeline[T_KERNEL_END]) * bar);
        grid_hline(g, 2, row + 1, bar, 0x2591 /* ░ */, dim);
        grid_hline(g, 2, row + 1, filled, 0x2588 /* █ */, text);
    }

    Style hint = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    int hint_len = (int)utf8_length(tr(S_SKIP_HINT));
    grid_print(g, g->cols - 2 - hint_len, g->rows - 2, tr(S_SKIP_HINT), hint);
}

static void draw_typed(Grid *g, int row, const char *text, double shown, Style style)
{
    int total = (int)utf8_length(text);
    int count = (int)(shown * (double)total);
    int x = (g->cols - total) / 2;
    grid_print_n(g, x, row, text, count, style);
    if (count < total) {
        grid_put(g, x + count, row, 0x2588, style); /* the cursor writes the line */
    }
}

static void draw_logo(App *app)
{
    Grid *g = &app->grid;
    Style logo = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    Style text = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);

    int logo_x = (g->cols - art_logo_width()) / 2;
    const int top = (g->rows - SCREEN_ROWS) / 2;
    art_logo(g, logo_x, top + 6, logo);
    grid_hline(g, logo_x, top + 11, art_logo_width(), 0x2500, dim);

    double typed = progress(timeline[T_LOGO] + 0.3, timeline[T_TAGLINE_END]);
    if (typed > 0.0) {
        draw_typed(g, top + 14, tr(S_TAGLINE), typed, text);
    }
    if (clock_s >= timeline[T_SUBTAGLINE]) {
        const char *sub = tr(S_SUBTAGLINE);
        grid_print(g, (g->cols - (int)utf8_length(sub)) / 2, top + 16, sub, dim);
    }
}

void boot_draw(App *app)
{
    grid_clear(&app->grid, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    if (clock_s < timeline[T_LOGO]) {
        draw_bios(app);
    } else {
        draw_logo(app);
    }
}
