#include <math.h>
#include <stdio.h>
#include <time.h>

#include "core/i18n.h"
#include "core/saves.h"
#include "story/story.h"
#include "scenes/scenes.h"
#include "scenes/next_step.h"
#include "term/split.h"
#include "scenes/terminal.h"
#include "term/utf8.h"

/* The first "desktop" of the machine: a terminal, a memory
 * sector that is coming apart, and a corridor where a rat walks by.
 * Everywhere else in the game starts here, by typing its name. */

/* --- layout ---------------------------------------------------------------- */
enum {
    TERM_X = 0, TERM_Y = 2,
    MEM_Y = 2, MEM_W = 37,
    HALL_X = 0, HALL_H = 7,
};

#define MEM_BASE 0x7000u
#define MEM_COLS 8

/* --- state ------------------------------------------------------------------ */
static double desk_clock;
static Split desk_columns_split;
static Split desk_lines_split;

/* The terminal and the memory, over the corridor. */
static SplitRow desk_lines(const Grid *g)
{
    return split_lines(&desk_lines_split, TERM_Y, g->rows - 1 - TERM_Y, 0, 2, (SplitPane[]){{0, 8}, {HALL_H, 5}});
}

static SplitRow desk_columns(const Grid *g)
{
    return split_columns(&desk_columns_split, 0, g->cols, 1, 2, (SplitPane[]){{0, 39}, {MEM_W, 31}});
}

/* --- memory sector -------------------------------------------------------- */
static unsigned byte_at(unsigned addr)
{
    unsigned h = addr * 2654435761u;
    return (h >> 13) & 0xFFu;
}

/* Sector 7 is losing addresses: the decay spreads from the end of the
 * sector, recedes, and spreads again, so the window never sits still. */
static bool unstable(unsigned index, unsigned cells, double t)
{
    double wave = 0.5 - 0.5 * cos(t * 0.35);
    unsigned reach = (unsigned)(wave * 40.0) + 3u;
    unsigned from_end = cells - 1u - index;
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
    const SplitRow columns = desk_columns(g), lines = desk_lines(g);
    const int left = columns.at[1], mem_w = columns.size[1], height = lines.size[0];
    grid_window(g, left, MEM_Y, mem_w, height, tr(S_WIN_MEMORY), BOX_SINGLE, frame);

    double t = desk_clock;
    int col_slots = (mem_w - 10) / 3;
    if (col_slots < 4) col_slots = 4;
    if (col_slots > 16) col_slots = 16;
    unsigned cols_u = (unsigned)col_slots;
    unsigned rows = (unsigned)(height - 4);
    unsigned cells = rows * cols_u;
    unsigned reading = (unsigned)(t / 0.18) % cells;

    char buf[16];
    for (unsigned r = 0; r < rows; r++) {
        int y = MEM_Y + 1 + (int)r;
        snprintf(buf, sizeof buf, "%04X", MEM_BASE + r * cols_u);
        grid_print(g, left + 2, y, buf, addr_style);
        grid_put(g, left + 6, y, 0x2502, addr_style);
        for (unsigned c = 0; c < cols_u; c++) {
            unsigned index = r * cols_u + c;
            int x = left + 8 + (int)c * 3;
            if (unstable(index, cells, t)) {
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
    int col = left + 2;
    col += grid_print_n(g, col, MEM_Y + height - 3, tr(S_MEM_READER), mem_w - 12, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    grid_print_n(g, col, MEM_Y + height - 3, buf, left + mem_w - 2 - col, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    grid_print_n(g, left + 2, MEM_Y + height - 2, tr(S_MEM_LEGEND), mem_w - 4, addr_style);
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
    const SplitRow lines = desk_lines(g);
    const int top = lines.at[1], hall_h = lines.size[1];
    grid_window(g, HALL_X, top, g->cols, hall_h, tr(S_WIN_CORRIDOR), BOX_SINGLE, frame);

    if (hall_h >= 6) {
        draw_dialogue_line(g, top + 1, tr(S_RAT_LINE1), 1.0, 28.0);
        double second = 1.0 + (double)utf8_length(tr(S_RAT_LINE1)) / 28.0 + 1.2;
        if (hall_h >= 7) {
            draw_dialogue_line(g, top + 2, tr(S_RAT_LINE2), second, 28.0);
        }
    }

    /* address markers along the floor */
    Style marks = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    char buf[16];
    for (int x = HALL_X + 2; x < HALL_X + g->cols - 8; x += 12) {
        snprintf(buf, sizeof buf, "%04X", 0x7000 + (x - 2) * 16);
        grid_print(g, x, top + hall_h - 2, buf, marks);
    }

    /* R-07 walks the corridor, pausing now and then to sniff */
    int span = g->cols - 4 - art_rat_walk_width();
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
    art_rat_walk(g, HALL_X + 2 + pos, top + hall_h - 3, frame_index, left,
                 style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE),
                 style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
}

/* --- bars ----------------------------------------------------------------- */
static void bars_draw(App *app)
{
    Grid *g = &app->grid;
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);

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
        grid_print(g, g->cols - 9, 0, buf, bar_dim);
    }

    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar_dim);
    grid_print(g, 1, g->rows - 1, tr(S_HELPBAR), bar_dim);
}

/* The free row over the windows: where to go next, and how to see why. */
static void suggestion_draw(App *app)
{
    Grid *g = &app->grid;
    char name[120];
    char line[200];
    const char *key = tr(S_RT_HINT_KEY);
    const int key_x = g->cols - 1 - (int)utf8_length(key);
    next_step_name(next_step_now(app), name, sizeof name);
    snprintf(line, sizeof line, tr(S_RT_HINT), name);
    grid_print_n(g, 1, 1, line, key_x - 3, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    grid_print(g, key_x, 1, key, style_of(PAL_DIM, PAL_BG, ATTR_NONE));
}

void desk_reset(void)
{
    terminal_reset();
}

/* --- scene ---------------------------------------------------------------- */
void desk_enter(App *app)
{
    (void)app;
    story_set_active(-1);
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
    Grid *g = &app->grid;
    const SplitRow lines = desk_lines(g);
    const SplitRow columns = desk_columns(g);
    grid_clear(g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    bars_draw(app);
    suggestion_draw(app);
    terminal_draw(g, TERM_X, TERM_Y, columns.size[0], lines.size[0]);
    mem_draw(app);
    hall_draw(app);
    split_show(g, &columns, TERM_Y, lines.at[1]);
    split_show(g, &lines, 0, g->cols - 1);
}
