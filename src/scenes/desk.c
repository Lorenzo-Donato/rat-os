#include <math.h>
#include <stdio.h>
#include <time.h>

#include "core/i18n.h"
#include "core/saves.h"
#include "scenes/scenes.h"
#include "scenes/terminal.h"
#include "term/utf8.h"

/* The first "desktop" of the machine: a terminal, a memory
 * sector that is coming apart, and a corridor where a rat walks by.
 * Everywhere else in the game starts here, by typing its name. */

/* --- layout ---------------------------------------------------------------- */
enum {
    TERM_X = 0, TERM_Y = 2, TERM_W = 62, TERM_H = 20,
    MEM_X = 63, MEM_Y = 2, MEM_W = 37, MEM_H = 20,
    HALL_X = 0, HALL_Y = 22, HALL_W = 100, HALL_H = 7,
};

#define MEM_BASE 0x7000u
#define MEM_ROWS 16
#define MEM_COLS 8

/* --- state ------------------------------------------------------------------ */
static double desk_clock;

/* --- memory sector -------------------------------------------------------- */
static unsigned byte_at(unsigned addr)
{
    unsigned h = addr * 2654435761u;
    return (h >> 13) & 0xFFu;
}

/* Sector 7 is losing addresses: the decay spreads from the end of the
 * sector, recedes, and spreads again, so the window never sits still. */
static bool unstable(unsigned index, double t)
{
    double wave = 0.5 - 0.5 * cos(t * 0.35);
    unsigned reach = (unsigned)(wave * 40.0) + 3u;
    unsigned from_end = MEM_ROWS * MEM_COLS - 1u - index;
    unsigned jitter = byte_at(index * 7u + 3u) % 9u;
    return from_end + jitter < reach;
}

static void mem_draw(App *app)
{
    Grid *g = &app->grid;
    Style frame = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    Style addr_style = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    Style byte_style = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    Style lost = style_of(PAL_FAULT, PAL_BG, ATTR_SHAKE);
    grid_window(g, MEM_X, MEM_Y, MEM_W, MEM_H, tr(S_WIN_MEMORY), BOX_SINGLE, frame);

    double t = desk_clock;
    unsigned cells = MEM_ROWS * MEM_COLS;
    unsigned reading = (unsigned)(t / 0.18) % cells;

    char buf[16];
    for (unsigned r = 0; r < MEM_ROWS; r++) {
        int y = MEM_Y + 1 + (int)r;
        snprintf(buf, sizeof buf, "%04X", MEM_BASE + r * MEM_COLS);
        grid_print(g, MEM_X + 2, y, buf, addr_style);
        grid_put(g, MEM_X + 6, y, 0x2502, addr_style);
        for (unsigned c = 0; c < MEM_COLS; c++) {
            unsigned index = r * MEM_COLS + c;
            int x = MEM_X + 8 + (int)c * 3;
            if (unstable(index, t)) {
                grid_print(g, x, y, "??", lost);
                continue;
            }
            snprintf(buf, sizeof buf, "%02X", byte_at(MEM_BASE + index));
            Style s = byte_style;
            if (index == reading) {
                s = style_of(PAL_SIGNAL, PAL_BG, ATTR_REVERSE);
            }
            grid_print(g, x, y, buf, s);
        }
    }

    snprintf(buf, sizeof buf, " 0x%04X", MEM_BASE + reading);
    int col = MEM_X + 2;
    col += grid_print(g, col, MEM_Y + MEM_H - 3, tr(S_MEM_READER), style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    grid_print(g, col, MEM_Y + MEM_H - 3, buf, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    grid_print(g, MEM_X + 2, MEM_Y + MEM_H - 2, tr(S_MEM_LEGEND), addr_style);
}

/* --- corridor --------------------------------------------------------------- */
static void draw_dialogue_line(Grid *g, int row, const char *text, double start, double cps)
{
    double shown = (desk_clock - start) * cps;
    if (shown <= 0.0) {
        return;
    }
    int total = (int)utf8_length(text);
    int count = shown >= (double)total ? total : (int)shown;
    Style speaker = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Style words = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    /* "R-07:" in amber, the rest in signal green */
    int name_len = 5;
    grid_print_n(g, HALL_X + 2, row, text, count < name_len ? count : name_len, speaker);
    if (count > name_len) {
        const char *rest = text;
        uint32_t cp;
        for (int i = 0; i < name_len; i++) {
            rest += utf8_decode(rest, &cp);
        }
        grid_print_n(g, HALL_X + 2 + name_len, row, rest, count - name_len, words);
    }
}

static void hall_draw(App *app)
{
    Grid *g = &app->grid;
    Style frame = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    grid_window(g, HALL_X, HALL_Y, HALL_W, HALL_H, tr(S_WIN_CORRIDOR), BOX_SINGLE, frame);

    draw_dialogue_line(g, HALL_Y + 1, tr(S_RAT_LINE1), 1.0, 28.0);
    double second = 1.0 + (double)utf8_length(tr(S_RAT_LINE1)) / 28.0 + 1.2;
    draw_dialogue_line(g, HALL_Y + 2, tr(S_RAT_LINE2), second, 28.0);

    /* address markers along the floor */
    Style marks = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    char buf[16];
    for (int x = HALL_X + 2; x < HALL_X + HALL_W - 8; x += 12) {
        snprintf(buf, sizeof buf, "%04X", 0x7000 + (x - 2) * 16);
        grid_print(g, x, HALL_Y + HALL_H - 2, buf, marks);
    }

    /* R-07 walks the corridor, pausing now and then to sniff */
    int span = HALL_W - 4 - art_rat_walk_width();
    double cycle = desk_clock * 9.0;
    int step = (int)cycle;
    int pos = step % (span * 2);
    bool sniffing = (step / 23) % 4 == 3;
    if (sniffing) {
        step = (step / 23) * 23;
        pos = step % (span * 2);
    }
    bool left = pos >= span;
    if (left) {
        pos = span * 2 - pos - 1;
    }
    int frame_index = sniffing || app->settings.reduce_motion ? 0 : step;
    art_rat_walk(g, HALL_X + 2 + pos, HALL_Y + HALL_H - 3, frame_index, left,
                 style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE),
                 style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
}

/* --- bars ----------------------------------------------------------------- */
static void bars_draw(App *app)
{
    Grid *g = &app->grid;
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, SCREEN_COLS, ' ', bar);

    char operator_name[SAVE_NAME_BYTES + 16];
    const char *name = saves_info()->name;
    snprintf(operator_name, sizeof operator_name, tr(S_STATUS_OPERATOR), name[0] != 0 ? name : tr(S_NEW_DEFAULT));
    char buf[160];
    snprintf(buf, sizeof buf, " RatOS %s \xe2\x94\x82 %s \xe2\x94\x82 MEM 640K \xe2\x94\x82 CRT %s \xe2\x94\x82 %s",
             RATOS_VERSION, operator_name, app->settings.crt ? "ON" : "OFF",
             i18n_lang_code(i18n_lang()));
    grid_print(g, 0, 0, buf, bar);

    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local != NULL) {
        strftime(buf, sizeof buf, "%H:%M:%S ", local);
        grid_print(g, SCREEN_COLS - 9, 0, buf, bar_dim);
    }

    grid_hline(g, 0, SCREEN_ROWS - 1, SCREEN_COLS, ' ', bar_dim);
    grid_print(g, 1, SCREEN_ROWS - 1, tr(S_HELPBAR), bar_dim);
}

void desk_reset(void)
{
    terminal_reset();
}

/* --- scene ---------------------------------------------------------------- */
void desk_enter(App *app)
{
    (void)app;
    desk_clock = 0.0;
    terminal_open();
}

void desk_update(App *app, double dt)
{
    desk_clock += dt;
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->next_scene = SCENE_TITLE;
        return;
    }
    terminal_update(app, dt);
}

void desk_draw(App *app)
{
    grid_clear(&app->grid, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    bars_draw(app);
    terminal_draw(&app->grid, TERM_X, TERM_Y, TERM_W, TERM_H);
    mem_draw(app);
    hall_draw(app);
}
