/* The editor drawn: rows, numbers, the selection and the suggestions. */
#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "core/wrap.h"
#include "scenes/code_line.h"
#include "scenes/editor_parts.h"
#include "scenes/editor_view.h"
#include "term/utf8.h"

#define SUGGEST_ROWS 6

/* --- drawing -------------------------------------------------------------------- */

/* One row of the screen: a line of the text, or a piece of it. */
typedef struct {
    int line;
    WrapPiece piece;
    bool first, last;    /* of its line */
} Row;

#define MAX_ROWS 64

/* Where the text goes on the grid, inside the border and the numbers. */
typedef struct {
    Grid *g;
    int x, y, cols, rows;
    Row row[MAX_ROWS];
    int used;
} TextArea;

static void lay_out(const EditorView *ev, TextArea *a)
{
    WrapPiece pieces[WRAP_PIECES];
    int most = a->rows < MAX_ROWS ? a->rows : MAX_ROWS;
    a->used = 0;
    for (int line = ev->top; line < buffer_line_count(&ev->buf) && a->used < most; line++) {
        int count = wrap_line(buffer_line(&ev->buf, line), a->cols, pieces);
        for (int i = 0; i < count && a->used < most; i++) {
            a->row[a->used++] = (Row){line, pieces[i], i == 0, i == count - 1};
        }
    }
}

/* Three rows a notch, never past the last screenful. */
static void scroll(EditorView *ev, float wheel)
{
    const Buffer *b = &ev->buf;
    int last = b->count - 1;
    while (last > 0 && editor_rows_between(b, last - 1, b->count, ev->cols) <= ev->rows) last--;
    ev->top += wheel < 0 ? 3 : -3;
    ev->top = ev->top < 0 ? 0 : ev->top > last ? last : ev->top;
    ev->scrolled = true;
    ev->suggesting = false;
}

static int clamp(int value, int least, int most)
{
    return value < least ? least : value > most ? most : value;
}

/* The place in the text under a cell of the editor: past the last row, the
 * end. False if no row is on the screen. */
static bool text_at(const EditorView *ev, int x, int y, TextPos *at)
{
    const Buffer *b = &ev->buf;
    TextArea a = {.cols = ev->cols, .rows = ev->rows};
    lay_out(ev, &a);
    if (a.used == 0) return false;
    *at = (TextPos){b->count - 1, buffer_line_length(b, b->count - 1)};
    if (y < a.used || a.used == a.rows) {
        const Row *r = &a.row[clamp(y, 0, a.used - 1)];
        at->row = r->line;
        at->col = r->piece.start + clamp(x - r->piece.indent, 0, r->piece.length);
    }
    return true;
}

/* A click moves the cursor; a second one in the same place takes the word. */
static void click(EditorView *ev, TextPos at, double now)
{
    const bool twice = ev->clicked && now - ev->click_time <= 0.35 && at.row == ev->click.row && at.col == ev->click.col;
    buffer_move_to(&ev->buf, at, key_shift());
    ev->click = at;
    ev->click_time = now;
    ev->clicked = !twice;
    if (twice) {
        buffer_select_word(&ev->buf);
        ev->dragging = false;
    }
}

/* Use the very same pieces as the renderer, including continuation indents.
 * Scrolling alone never moves the insertion point or loses a selection. */
void editor_pointer_input(EditorView *ev, const App *app)
{
    const GridPointer p = app->pointer;
    const int x = p.x - ev->x, y = p.y - ev->y;
    const bool inside = x >= 0 && x < ev->cols && y >= 0 && y < ev->rows;
    TextPos at;
    if (!p.down) ev->dragging = false;
    if (p.pressed) {
        ev->dragging = inside;
        if (!inside) ev->clicked = false;
    }
    if (!inside && !ev->dragging) return;
    if (p.wheel != 0) scroll(ev, p.wheel);
    if (!ev->dragging || ev->cols <= 0 || ev->rows <= 0 || !text_at(ev, x, y, &at)) return;
    ev->suggesting = ev->scrolled = false;
    if (p.pressed) {
        click(ev, at, app->time);
    } else if (at.row != ev->buf.row || at.col != ev->buf.col) {
        ev->clicked = false;
        buffer_move_to(&ev->buf, at, true);
    }
}

/* The cell of a text position, from the corner of the area. False if it
 * is not on the screen. */
static bool place_of(const TextArea *a, TextPos at, int *x, int *y)
{
    for (int i = 0; i < a->used; i++) {
        const Row *r = &a->row[i];
        int col = at.col - r->piece.start;
        if (r->line == at.row && col >= 0 && (col < r->piece.length || r->last)) {
            *x = r->piece.indent + col;
            *y = i;
            return *x < a->cols;
        }
    }
    return false;
}

static bool has_break(const EditorView *ev, int line)
{
    for (int i = 0; i < ev->break_count; i++) {
        if (ev->breaks[i] == line) {
            return true;
        }
    }
    return false;
}

/* The line that acts now stands out; lines that ran have a bright number
 * and a bar; an error wins over both. */
static void draw_number(const EditorView *ev, const TextArea *a, int line, int y)
{
    char num[16];
    snprintf(num, sizeof num, "%3d ", line + 1);
    bool wrong = line + 1 == ev->error;
    bool marked = line + 1 == ev->mark || (ev->error && line + 1 == ev->related_line);
    bool ran = ev->lines != NULL && vm_line_ran(ev->lines, ev->lines_file, line + 1);
    PaletteIndex mark = ev->mark_color != PAL_BG ? ev->mark_color : PAL_AMBER;
    PaletteIndex color = wrong                  ? PAL_FAULT
                       : marked                 ? mark
                       : ran                    ? PAL_SIGNAL
                       : line == ev->buf.row    ? PAL_PHOSPHOR
                                                : PAL_DIM;
    Style st = style_of(color, PAL_BG, ATTR_NONE);
    grid_print_n(a->g, a->x - EDITOR_GUTTER, y, num, 3, has_break(ev, line + 1) ? style_of(PAL_BG, PAL_FAULT, ATTR_NONE) : st);
    if (wrong || marked || ran) {
        grid_put(a->g, a->x - 1, y, wrong ? 0x2717 /* ✗ */ : marked ? 0x25B8 /* ▸ */ : 0x2502 /* │ */,
                 wrong || marked ? st : style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    }
}

enum { TURNS_W = 8 }; /* " ×65535" and a margin */

/* The columns left after the text of a row. */
static int room_after(const TextArea *a, int i)
{
    return a->cols - (a->row[i].piece.indent + a->row[i].piece.length + 2);
}

static bool ends_line(const TextArea *a, int i, int line)
{
    return i >= 0 && a->row[i].last && a->row[i].line + 1 == line;
}

/* On the last row of the line or, when it is full, on the one below: a
 * note never covers the code. */
static void draw_note(const EditorView *ev, const TextArea *a, int i)
{
    const int room = room_after(a, i);
    for (int n = 0; n < ev->note_count; n++) {
        const EditorNote *note = &ev->notes[n];
        const int least = (int)utf8_length(note->brief);
        const bool below = ends_line(a, i - 1, note->line) && room_after(a, i - 1) < least;
        const char *text = (int)utf8_length(note->text) <= room ? note->text : note->brief;
        const int width = (int)utf8_length(text);
        if ((below || ends_line(a, i, note->line)) && width <= room) {
            grid_print(a->g, a->x + a->cols - width, a->y + i, text, style_of(note->color, PAL_BG, ATTR_NONE));
        }
    }
}

static void draw_row(const EditorView *ev, const TextArea *a, int i, const unsigned char *kinds)
{
    const Row *r = &a->row[i];
    const char *s = buffer_line(&ev->buf, r->line);
    int y = a->y + i;
    PaletteIndex bg = r->line + 1 == ev->mark ? PAL_CIRCUIT : PAL_BG;
    if (bg != PAL_BG) {
        grid_hline(a->g, a->x, y, a->cols, ' ', style_of(PAL_SIGNAL, bg, ATTR_NONE));
    }
    code_line_draw(a->g, a->x + r->piece.indent, y, r->piece.start, r->piece.length, s, kinds, bg);
    draw_note(ev, a, i);
    /* the cursor and its bracket would cover part of the number */
    int cx = 0;
    int cy = -1;
    bool cursor_there = place_of(a, buffer_cursor(&ev->buf), &cx, &cy) && cy == i && cx >= a->cols - TURNS_W;
    if (ev->lines != NULL && r->last && !cursor_there) {
        code_turns_draw(a->g, a->x + a->cols, y, vm_line_turns(ev->lines, ev->lines_file, r->line + 1), bg);
    }
}

/* Repaints the cell of a text position, if it is visible. */
static void paint(const EditorView *ev, const TextArea *a, TextPos at, Style st)
{
    int x;
    int y;
    if (place_of(a, at, &x, &y)) {
        uint32_t cp = buffer_char(&ev->buf, at);
        grid_put(a->g, a->x + x, a->y + y, cp != 0 ? cp : ' ', st);
    }
}

static void draw_selection(const EditorView *ev, const TextArea *a)
{
    TextPos from;
    TextPos to;
    if (!buffer_selection(&ev->buf, &from, &to)) {
        return;
    }
    for (int r = from.row > ev->top ? from.row : ev->top; r <= to.row && r < ev->top + a->rows; r++) {
        int first = r == from.row ? from.col : 0;
        int end = r == to.row ? to.col : buffer_line_length(&ev->buf, r) + 1; /* shows the line break */
        for (int c = first; c < end; c++) {
            paint(ev, a, (TextPos){r, c}, style_of(PAL_BG, PAL_PHOSPHOR, ATTR_NONE));
        }
    }
}

static void draw_cursor(const EditorView *ev, const TextArea *a)
{
    TextPos here;
    TextPos there;
    if (buffer_matching_bracket(&ev->buf, &here, &there)) {
        paint(ev, a, here, style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE));
        paint(ev, a, there, style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE));
    }
    paint(ev, a, buffer_cursor(&ev->buf), style_of(PAL_BG, PAL_SIGNAL, ATTR_BLINK));
}

static const char *suggestion_note(const Suggestion *s)
{
    return s->usage != NULL ? s->usage : s->kind == SUGGEST_BLOCK ? tr(S_ED_BLOCK) : "";
}

/* The list hangs under the cursor, or above it near the bottom. */
static void draw_suggestions(const EditorView *ev, const TextArea *a)
{
    const Suggestions *list = &ev->suggestions;
    int rows = list->count < SUGGEST_ROWS ? list->count : SUGGEST_ROWS;
    int w = (int)utf8_length(tr(S_ED_SUGGEST_HELP)) + 2;
    for (int i = 0; i < list->count; i++) {
        int need = (int)(utf8_length(list->at[i].name) + utf8_length(suggestion_note(&list->at[i]))) + 4;
        w = need > w ? need : w;
    }
    w = w < a->cols ? w : a->cols;
    int x = 0;
    int cursor_y = 0;
    if (!place_of(a, buffer_cursor(&ev->buf), &x, &cursor_y)) {
        return;
    }
    x -= list->prefix;
    x = x + w > a->cols ? a->cols - w : x < 0 ? 0 : x;
    bool below = cursor_y + rows + 1 < a->rows;
    int y = a->y + (below ? cursor_y + 1 : cursor_y - rows - 1);
    int first = ev->chosen < SUGGEST_ROWS ? 0 : ev->chosen - SUGGEST_ROWS + 1;
    for (int i = 0; i < rows; i++) {
        const Suggestion *s = &list->at[first + i];
        const char *note = suggestion_note(s);
        bool chosen = first + i == ev->chosen;
        Style st = chosen ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
        Style dim = chosen ? st : style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
        grid_hline(a->g, a->x + x, y + i, w, ' ', st);
        grid_print_n(a->g, a->x + x + 1, y + i, s->name, w - 2, st);
        int note_x = w - 1 - (int)utf8_length(note);
        if (note_x > (int)utf8_length(s->name) + 1) {
            grid_print(a->g, a->x + x + note_x, y + i, note, dim);
        }
    }
    Style help = style_of(PAL_DIM, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(a->g, a->x + x, y + rows, w, ' ', help);
    grid_print_n(a->g, a->x + x + 1, y + rows, tr(S_ED_SUGGEST_HELP), w - 2, help);
}

void editor_view_draw(EditorView *ev, Grid *g, int x, int y, int w, int h, const char *title, bool focused)
{
    const Buffer *b = &ev->buf;
    TextArea a = {.g = g, .x = x + 1 + EDITOR_GUTTER, .y = y + 1, .cols = w - 2 - EDITOR_GUTTER, .rows = h - 2};
    ev->x = a.x;
    ev->y = a.y;
    ev->cols = a.cols;
    ev->rows = a.rows;
    lay_out(ev, &a);
    grid_window(g, x, y, w, h, title, BOX_SINGLE, style_of(focused ? PAL_PHOSPHOR : PAL_DIM, PAL_BG, ATTR_NONE));

    bool in_comment = false; /* a block comment may start above the first line */
    unsigned char kinds[BUFFER_LINE_BYTES];
    for (int line = 0; line < ev->top && line < buffer_line_count(b); line++) {
        highlight_line(buffer_line(b, line), kinds, &in_comment, NULL, 0);
    }
    for (int i = 0; i < a.used; i++) {
        if (a.row[i].first) {
            memset(kinds, 0, sizeof kinds);
            highlight_line(buffer_line(b, a.row[i].line), kinds, &in_comment, ev->words, ev->word_count);
            draw_number(ev, &a, a.row[i].line, a.y + i);
        }
        draw_row(ev, &a, i, kinds);
    }
    draw_selection(ev, &a);
    if (focused) {
        draw_cursor(ev, &a);
        if (ev->suggesting) {
            draw_suggestions(ev, &a);
        }
    }
}
