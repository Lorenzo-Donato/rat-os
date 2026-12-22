#include "scenes/editor_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "core/wrap.h"
#include "scenes/code_line.h"
#include "term/utf8.h"

#define SUGGEST_AFTER 2   /* characters written before the list opens */
#define SUGGEST_ROWS 6

bool editor_view_init(EditorView *ev, const KnownWord *words, int word_count)
{
    memset(ev, 0, sizeof *ev);
    ev->words = words;
    ev->word_count = word_count;
    ev->ready = buffer_init(&ev->buf);
    return ev->ready;
}

void editor_view_free(EditorView *ev)
{
    if (ev->ready) {
        buffer_free(&ev->buf);
    }
    memset(ev, 0, sizeof *ev);
}

/* --- suggestions ---------------------------------------------------------------- */

static void suggest(EditorView *ev, int min_prefix)
{
    complete_find(&ev->buf, ev->words, ev->word_count, min_prefix, &ev->suggestions);
    ev->suggesting = ev->suggestions.count > 0;
    ev->chosen = 0;
    ev->browsed = false;
}

bool editor_view_escape(EditorView *ev)
{
    bool was_open = ev->suggesting;
    ev->suggesting = false;
    return was_open;
}

/* The keys the open list takes. Tab accepts; Enter only after choosing
 * with the arrows, so it never surprises who just wants a new line. */
static bool suggestion_input(EditorView *ev, int *flags)
{
    int dir = (key_hit(KEY_DOWN) ? 1 : 0) - (key_hit(KEY_UP) ? 1 : 0);
    bool plain = !key_ctrl() && !key_alt() && !key_shift();
    if (!ev->suggesting || !plain) {
        return false;
    }
    if (dir != 0) {
        ev->chosen = (ev->chosen + dir + ev->suggestions.count) % ev->suggestions.count;
        ev->browsed = true;
        return true;
    }
    if (IsKeyPressed(KEY_TAB) || (ev->browsed && key_enter())) {
        if (complete_accept(&ev->buf, &ev->suggestions, ev->chosen)) {
            *flags |= EDIT_CHANGED | EDIT_COMPLETED;
        }
        ev->suggesting = false;
        key_discard_text();
        return true;
    }
    return false;
}

/* --- clipboard ------------------------------------------------------------------ */

static char clip[BUFFER_MAX_LINES * 64];

static void copy(const Buffer *b)
{
    if (buffer_copy(b, clip, sizeof clip) < sizeof clip) {
        SetClipboardText(clip);
    }
}

/* Tabs become spaces; what the editor cannot show is left out. */
static bool paste(Buffer *b)
{
    const char *s = GetClipboardText();
    size_t n = 0;
    uint32_t cp;
    for (size_t used; s != NULL && (used = utf8_decode(s, &cp)) > 0; s += used) {
        char piece[8] = "";
        if (cp == '\t') {
            snprintf(piece, sizeof piece, "%*s", BUFFER_INDENT, "");
        } else if (cp == '\n' || cp >= 32) {
            piece[utf8_encode(cp, piece)] = 0;
        }
        size_t len = strlen(piece);
        if (n + len >= sizeof clip) {
            return false;
        }
        memcpy(clip + n, piece, len);
        n += len;
    }
    clip[n] = 0;
    return n > 0 && buffer_insert_text(b, clip);
}

static bool cut(Buffer *b)
{
    copy(b);
    return buffer_cut(b);
}

/* --- shortcuts ------------------------------------------------------------------ */

enum { CTRL = 1, SHIFT = 2, ALT = 4 };

static bool move_line_up(Buffer *b) { return buffer_move_lines(b, -1); }
static bool move_line_down(Buffer *b) { return buffer_move_lines(b, 1); }
static bool indent_less(Buffer *b) { return buffer_indent(b, -1); }
static bool indent_more(Buffer *b) { return buffer_indent(b, 1); }

typedef struct {
    int key;
    int mods;
    bool (*run)(Buffer *b);
    int flags;  /* reported besides EDIT_CHANGED */
} Shortcut;

static const Shortcut shortcuts[] = {
    {KEY_Z, CTRL, buffer_undo, 0},
    {KEY_Y, CTRL, buffer_redo, 0},
    {KEY_Z, CTRL | SHIFT, buffer_redo, 0},
    {KEY_X, CTRL, cut, 0},
    {KEY_V, CTRL, paste, 0},
    {KEY_D, CTRL, buffer_duplicate_lines, 0},
    {KEY_DOWN, ALT | SHIFT, buffer_duplicate_lines, 0},
    {KEY_K, CTRL | SHIFT, buffer_delete_lines, 0},
    {KEY_K, CTRL, buffer_toggle_comment, 0},
    {KEY_SLASH, CTRL, buffer_toggle_comment, 0},
    {KEY_F, ALT | SHIFT, buffer_format, 0},
    {KEY_UP, ALT, move_line_up, 0},
    {KEY_DOWN, ALT, move_line_down, 0},
    {KEY_BACKSPACE, CTRL, buffer_erase_word, 0},
    {KEY_BACKSPACE, 0, buffer_erase, 0},
    {KEY_BACKSPACE, SHIFT, buffer_erase, 0},
    {KEY_DELETE, 0, buffer_delete, 0},
    {KEY_TAB, 0, indent_more, 0},
    {KEY_TAB, SHIFT, indent_less, 0},
    {KEY_ENTER, 0, buffer_newline, 0},
    {KEY_ENTER, SHIFT, buffer_newline, 0},
    {KEY_KP_ENTER, 0, buffer_newline, 0},
};

static int modifiers(void)
{
    return (key_ctrl() ? CTRL : 0) | (key_shift() ? SHIFT : 0) | (key_alt() ? ALT : 0);
}

static int run_shortcuts(Buffer *b)
{
    int flags = 0;
    int mods = modifiers();
    for (size_t i = 0; i < sizeof shortcuts / sizeof shortcuts[0]; i++) {
        const Shortcut *s = &shortcuts[i];
        if (s->mods == mods && key_hit(s->key) && s->run(b)) {
            flags |= EDIT_CHANGED | s->flags;
        }
    }
    return flags;
}

/* --- cursor and typing ------------------------------------------------------------ */

static void move_cursor(Buffer *b)
{
    bool select = key_shift();
    if (key_alt()) {
        return;
    }
    if (key_ctrl()) {
        if (key_hit(KEY_LEFT)) buffer_move_word(b, -1, select);
        if (key_hit(KEY_RIGHT)) buffer_move_word(b, 1, select);
        if (key_hit(KEY_HOME)) buffer_move_to(b, (TextPos){0, 0}, select);
        if (key_hit(KEY_END)) buffer_move_to(b, (TextPos){BUFFER_MAX_LINES, BUFFER_LINE_BYTES}, select);
        if (IsKeyPressed(KEY_A)) buffer_select_all(b);
        if (IsKeyPressed(KEY_C)) copy(b);
        return;
    }
    if (key_hit(KEY_LEFT)) buffer_move_left(b, select);
    if (key_hit(KEY_RIGHT)) buffer_move_right(b, select);
    if (key_hit(KEY_UP)) buffer_move_up(b, select);
    if (key_hit(KEY_DOWN)) buffer_move_down(b, select);
    if (key_hit(KEY_HOME)) buffer_move_home(b, select);
    if (key_hit(KEY_END)) buffer_move_end(b, select);
}

static bool type_text(Buffer *b, App *app)
{
    bool typed = false;
    int ch;
    while ((ch = key_char()) != 0) {
        if (!key_ctrl() && !key_alt() && ch >= 32 && buffer_type(b, (uint32_t)ch)) {
            beeper_play(&app->beeper, BEEP_KEY);
            typed = true;
        }
    }
    return typed;
}

static void pointer_input(EditorView *ev, const App *app);

int editor_view_input(EditorView *ev, App *app)
{
    Buffer *b = &ev->buf;
    int flags = 0;
    pointer_input(ev, app);
    if (suggestion_input(ev, &flags)) {
        ev->scrolled = false;
        return flags;
    }
    TextPos before = buffer_cursor(b);
    bool erasing = !key_ctrl() && key_hit(KEY_BACKSPACE);
    bool typed = type_text(b, app);
    flags |= typed ? EDIT_CHANGED : 0;
    flags |= run_shortcuts(b);
    move_cursor(b);

    TextPos now = buffer_cursor(b);
    if (flags || now.row != before.row || now.col != before.col) {
        ev->scrolled = ev->clicked = ev->dragging = false;
    }
    bool moved = now.row != before.row || now.col != before.col || b->selecting;
    if (key_ctrl() && IsKeyPressed(KEY_SPACE)) {
        suggest(ev, 0);
    } else if (typed || (erasing && ev->suggesting)) {
        suggest(ev, SUGGEST_AFTER);
    } else if (flags != 0 || moved) {
        ev->suggesting = false;
    }
    return flags;
}

void editor_view_page(EditorView *ev, int rows, int dir)
{
    Buffer *b = &ev->buf;
    ev->suggesting = false;
    ev->scrolled = false;
    buffer_move_to(b, (TextPos){b->row + (dir < 0 ? -rows : rows), b->col}, false);
}

/* Rows on the screen that lines first to last - 1 take. */
static int rows_between(const Buffer *b, int first, int last, int cols)
{
    WrapPiece pieces[WRAP_PIECES];
    int rows = 0;
    for (int line = first; line < last; line++) {
        rows += wrap_line(buffer_line(b, line), cols, pieces);
    }
    return rows;
}

void editor_view_follow(EditorView *ev, int rows, int cols)
{
    const Buffer *b = &ev->buf;
    WrapPiece pieces[WRAP_PIECES];
    if (ev->scrolled && ev->top < b->count) return;
    if (b->row < ev->top) {
        ev->top = b->row;
    }
    if (b->row - ev->top > rows) {
        ev->top = b->row - rows; /* far away: no need to measure every line */
    }
    int count = wrap_line(buffer_line(b, b->row), cols, pieces);
    int inside = wrap_piece_of(pieces, count, b->col);
    while (ev->top < b->row && rows_between(b, ev->top, b->row, cols) + inside >= rows) {
        ev->top++;
    }
}

void editor_view_reveal(EditorView *ev, int line, int rows, int cols)
{
    bool above = line <= ev->top;
    if (above || line - ev->top > rows || rows_between(&ev->buf, ev->top, line, cols) > rows) {
        ev->top = line - 1;
        while (ev->top > 0 && rows_between(&ev->buf, ev->top - 1, line, cols) <= rows / 2) {
            ev->top--;
        }
    }
}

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

/* Use the very same pieces as the renderer, including continuation indents.
 * Scrolling alone never moves the insertion point or loses a selection. */
static void pointer_input(EditorView *ev, const App *app)
{
    const GridPointer p = app->pointer;
    const int x = p.x - ev->x, y = p.y - ev->y;
    const bool inside = x >= 0 && x < ev->cols && y >= 0 && y < ev->rows;
    if (!p.down) ev->dragging = false;
    if (p.pressed) {
        ev->dragging = inside;
        if (!inside) ev->clicked = false;
    }
    if (!inside && !ev->dragging) return;
    Buffer *b = &ev->buf;
    if (p.wheel != 0) {
        int last = b->count - 1;
        while (last > 0 && rows_between(b, last - 1, b->count, ev->cols) <= ev->rows) last--;
        ev->top += p.wheel < 0 ? 3 : -3;
        ev->top = ev->top < 0 ? 0 : ev->top > last ? last : ev->top;
        ev->scrolled = true;
        ev->suggesting = false;
    }
    if (!ev->dragging || ev->cols <= 0 || ev->rows <= 0) return;
    TextArea a = {.cols = ev->cols, .rows = ev->rows};
    lay_out(ev, &a);
    if (a.used == 0) return;
    TextPos at = {b->count - 1, buffer_line_length(b, b->count - 1)};
    if (y < a.used || a.used == a.rows) {
        const Row *r = &a.row[y < 0 ? 0 : y >= a.used ? a.used - 1 : y];
        const int col = x - r->piece.indent;
        at.row = r->line;
        at.col = r->piece.start + (col < 0 ? 0 : col > r->piece.length ? r->piece.length : col);
    }
    ev->suggesting = ev->scrolled = false;
    if (p.pressed) {
        const bool twice = ev->clicked && app->time - ev->click_time <= 0.35 &&
                           at.row == ev->click.row && at.col == ev->click.col;
        buffer_move_to(b, at, key_shift());
        ev->click = at;
        ev->click_time = app->time;
        ev->clicked = !twice;
        if (twice) {
            buffer_select_word(b);
            ev->dragging = false;
        }
    } else if (at.row != b->row || at.col != b->col) {
        ev->clicked = false;
        buffer_move_to(b, at, true);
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
