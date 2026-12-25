#include "scenes/terminal.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "progress/progress.h"
#include "progress/project.h"
#include "scenes/terminal_parts.h"
#include "shell/line.h"
#include "shell/shell.h"
#include "term/utf8.h"

Terminal terminal;

/* --- printing ------------------------------------------------------------------- */

/* Bytes of text that fit in a row, ending at a space when it can. */
static size_t row_length(const char *text, int cols)
{
    size_t at = 0;
    size_t space = 0;
    for (int col = 0; col < cols && text[at] != 0; col++) {
        uint32_t cp;
        if (text[at] == ' ' && at > 0) {
            space = at;
        }
        at += utf8_decode(text + at, &cp);
    }
    return text[at] == 0 || text[at] == ' ' || space == 0 ? at : space;
}

static const char *next_row(const char *text, int cols)
{
    text += row_length(text, cols);
    return text + (*text == ' ');
}

/* The rows a line takes on the screen: the window may have any width. */
static int rows_of(const char *text, int cols)
{
    int n = 1;
    while (*(text = next_row(text, cols)) != 0) {
        n++;
    }
    return n;
}

static void add_line(const char *text, size_t len, PaletteIndex color)
{
    int at = (terminal.start + terminal.count) % LINES;
    if (terminal.count == LINES) {
        terminal.start = (terminal.start + 1) % LINES;
    } else {
        terminal.count++;
    }
    terminal.printed++;
    memcpy(terminal.lines[at], text, len);
    terminal.lines[at][len] = 0;
    terminal.colors[at] = color;
    if (terminal.back > 0) terminal.back += rows_of(terminal.lines[at], terminal.cols);
}

/* Lines are kept whole, and broken when drawn. */
void terminal_print(const char *text, PaletteIndex color)
{
    do {
        size_t n = row_length(text, LINE_COLS);
        add_line(text, n, color);
        text += n;
        text += n > 0 && *text == ' ';
    } while (*text != 0);
}

void terminal_print_shell(void *ctx, const char *text, ShellTone tone)
{
    static const PaletteIndex colors[] = {PAL_PHOSPHOR, PAL_AMBER, PAL_SIGNAL, PAL_FAULT};
    (void)ctx;
    terminal_print(text, colors[tone]);
}

/* Only the first time: going to the Arena and back keeps the screen, the
 * scroll and the lines typed before. Another save starts it over. */
void terminal_open(void)
{
    if (terminal.open) {
        return;
    }
    terminal.open = true;
    terminal.count = terminal.start = terminal.back = 0;
    line_set(&terminal.input, "");
    terminal.since_enter = 0.0;
    (void)progress();
    terminal_print(tr(S_TERM_WELCOME1), PAL_SIGNAL);
    terminal_print(tr(S_TERM_WELCOME2), PAL_DIM);
    terminal_print(tr(S_TERM_WELCOME3), PAL_AMBER);
    if (saves_info()->recovered) {
        terminal_print(tr(S_SV_RECOVERED), PAL_AMBER);
    }
    terminal_print("", PAL_PHOSPHOR);
}

void terminal_reset(void)
{
    memset(&terminal, 0, sizeof terminal);
    shell.in_arena = false;
    shell.cwd[0] = 0;
    shell.edit[0] = 0;
}

/* --- keys ------------------------------------------------------------------------- */

static void type_characters(App *app)
{
    int ch;
    while ((ch = key_char()) != 0) {
        if (ch >= 32) {
            line_insert(&terminal.input, (uint32_t)ch);
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }
}

static void complete(App *app)
{
    char before[LINE_BYTES];
    char text[LINE_BYTES];
    memcpy(text, terminal.input.text, sizeof text);
    memcpy(before, text, sizeof before);
    unsigned rows = terminal.printed;
    shell_complete(&shell, project_arena(), text, sizeof text);
    if (strcmp(before, text) != 0) {
        line_set(&terminal.input, text);
        tutorial_event(&app->tutorial, TE_TERM_TAB);
    } else if (terminal.printed == rows) {
        line_end(&terminal.input);
    }
}

static void edit_keys(App *app)
{
    LineInput *l = &terminal.input;
    if (key_hit(KEY_BACKSPACE)) line_backspace(l);
    if (key_hit(KEY_DELETE)) line_delete(l);
    if (key_hit(KEY_LEFT)) line_move(l, -1);
    if (key_hit(KEY_RIGHT)) line_move(l, 1);
    if (key_hit(KEY_HOME)) line_home(l);
    if (key_hit(KEY_END)) line_end(l);
    if (key_hit(KEY_UP)) line_recall(l, 1);
    if (key_hit(KEY_DOWN)) line_recall(l, -1);
    if (key_hit(KEY_TAB)) complete(app);
}

void terminal_update(App *app, double dt)
{
    terminal.since_enter += dt;
    type_characters(app);
    int delta = reading_delta(terminal.visible > 1 ? terminal.visible - 1 : 1);
    if (key_ctrl() && key_hit(KEY_END)) {
        terminal.back = 0;
    } else if (delta) {
        terminal.back -= delta;
    } else {
        edit_keys(app);
    }
    if (key_enter()) {
        char line[LINE_BYTES];
        line_enter(&terminal.input, line);
        terminal.since_enter = 0.0;
        beeper_play(&app->beeper, BEEP_TICK);
        terminal_run(app, line);
    }
}

/* --- drawing ---------------------------------------------------------------------- */

/* The part of the line around the cursor that fits in cols. */
static void draw_input(Grid *g, int x, int y, int cols)
{
    const LineInput *l = &terminal.input;
    char left[LINE_BYTES];
    snprintf(left, sizeof left, "%.*s", (int)l->at, l->text);
    int cursor = (int)utf8_length(left);
    int skip = cursor >= cols ? cursor - cols + 1 : 0;
    const char *p = l->text;
    uint32_t cp;
    for (int i = 0; i < skip; i++) {
        p += utf8_decode(p, &cp);
    }
    grid_print_n(g, x, y, p, cols, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    /* the cursor is a presence: steady while you type, breathing when idle */
    uint8_t blink = terminal.since_enter < 0.6 ? ATTR_NONE : ATTR_BLINK;
    if (l->text[l->at] == 0) {
        grid_put(g, x + cursor - skip, y, 0x2588, style_of(PAL_PHOSPHOR, PAL_BG, blink));
    } else {
        utf8_decode(l->text + l->at, &cp);
        grid_put(g, x + cursor - skip, y, cp, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_REVERSE));
    }
}

void terminal_draw(Grid *g, int x, int y, int w, int h)
{
    grid_window(g, x, y, w, h, tr(S_WIN_TERMINAL), BOX_SINGLE, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    int visible = h - 3; /* the last row is the prompt */
    const int cols = w - 4;
    int total = 0;
    for (int i = 0; i < terminal.count; i++) {
        total += rows_of(terminal.lines[(terminal.start + i) % LINES], cols);
    }
    terminal.visible = visible;
    terminal.cols = cols;
    int limit = total > visible ? total - visible : 0;
    terminal.back = terminal.back < 0 ? 0 : terminal.back > limit ? limit : terminal.back;
    int first = limit - terminal.back;
    Style hint = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    if (first > 0) grid_put(g, x + w - 2, y + 1, 0x2191, hint);
    if (terminal.back > 0) grid_put(g, x + w - 2, y + visible, 0x2193, hint);
    int n = 0; /* rows from the oldest */
    for (int i = 0; i < terminal.count; i++) {
        const int at = (terminal.start + i) % LINES;
        const char *text = terminal.lines[at];
        do {
            if (n >= first && n < first + visible) {
                char part[LINE_COLS * 4 + 1];
                snprintf(part, sizeof part, "%.*s", (int)row_length(text, cols), text);
                grid_print(g, x + 2, y + 1 + n - first, part, style_of(terminal.colors[at], PAL_BG, ATTR_NONE));
            }
            n++;
            text = next_row(text, cols);
        } while (*text != 0);
    }
    int row = y + 1 + (total < visible ? total : visible);
    int used = grid_print_n(g, x + 2, row, terminal_prompt(), w - 16, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    draw_input(g, x + 2 + used, row, w - 4 - used);
}
