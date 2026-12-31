#include "scenes/editor_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/i18n.h"
#include "core/wrap.h"
#include "scenes/editor_parts.h"
#include "term/utf8.h"

#define SUGGEST_AFTER 2   /* characters written before the list opens */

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

static void editor_suggest(EditorView *ev, int min_prefix)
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
static bool editor_suggestion_input(EditorView *ev, int *flags)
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

static int editor_shortcuts(Buffer *b)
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
    const bool shortcut = modifiers() == (ALT | SHIFT) && IsKeyPressed(KEY_F); /* a Mac types it too */
    bool typed = false;
    int ch;
    while ((ch = key_char()) != 0) {
        if (!shortcut && key_typing() && ch >= 32 && buffer_type(b, (uint32_t)ch)) {
            beeper_play(&app->beeper, BEEP_KEY);
            typed = true;
        }
    }
    return typed;
}

int editor_view_input(EditorView *ev, App *app)
{
    Buffer *b = &ev->buf;
    int flags = 0;
    editor_pointer_input(ev, app);
    if (editor_suggestion_input(ev, &flags)) {
        ev->scrolled = false;
        return flags;
    }
    TextPos before = buffer_cursor(b);
    bool erasing = !key_ctrl() && key_hit(KEY_BACKSPACE);
    bool typed = type_text(b, app);
    flags |= typed ? EDIT_CHANGED : 0;
    flags |= editor_shortcuts(b);
    move_cursor(b);

    TextPos now = buffer_cursor(b);
    if (flags || now.row != before.row || now.col != before.col) {
        ev->scrolled = ev->clicked = ev->dragging = false;
    }
    bool moved = now.row != before.row || now.col != before.col || b->selecting;
    if (key_ctrl() && IsKeyPressed(KEY_SPACE)) {
        editor_suggest(ev, 0);
    } else if (typed || (erasing && ev->suggesting)) {
        editor_suggest(ev, SUGGEST_AFTER);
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
int editor_rows_between(const Buffer *b, int first, int last, int cols)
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
    while (ev->top < b->row && editor_rows_between(b, ev->top, b->row, cols) + inside >= rows) {
        ev->top++;
    }
}

void editor_view_reveal(EditorView *ev, int line, int rows, int cols)
{
    bool above = line <= ev->top;
    if (above || line - ev->top > rows || editor_rows_between(&ev->buf, ev->top, line, cols) > rows) {
        ev->top = line - 1;
        while (ev->top > 0 && editor_rows_between(&ev->buf, ev->top - 1, line, cols) <= rows / 2) {
            ev->top--;
        }
    }
}
