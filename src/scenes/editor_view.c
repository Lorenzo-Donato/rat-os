#include "scenes/editor_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "term/utf8.h"

bool editor_view_init(EditorView *ev)
{
    memset(ev, 0, sizeof *ev);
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

bool editor_view_input(EditorView *ev, App *app)
{
    Buffer *b = &ev->buf;
    bool ctrl = key_ctrl();
    bool changed = false;
    if (ctrl && IsKeyPressed(KEY_Z)) {
        changed |= buffer_undo(b);
    }
    int ch;
    while ((ch = GetCharPressed()) != 0) {
        if (!ctrl && ch >= 32 && buffer_insert_codepoint(b, (uint32_t)ch)) {
            beeper_play(&app->beeper, BEEP_KEY);
            changed = true;
        }
    }
    if (key_hit(KEY_ENTER) || key_hit(KEY_KP_ENTER)) {
        changed |= buffer_newline(b);
    }
    if (key_hit(KEY_TAB) && !ctrl) {
        for (int i = 0; i < 4; i++) {
            changed |= buffer_insert_codepoint(b, ' ');
        }
    }
    if (key_hit(KEY_BACKSPACE)) {
        changed |= buffer_backspace(b);
    }
    if (key_hit(KEY_DELETE)) {
        changed |= buffer_delete(b);
    }
    if (key_hit(KEY_LEFT)) {
        buffer_move_left(b);
    }
    if (key_hit(KEY_RIGHT)) {
        buffer_move_right(b);
    }
    if (key_hit(KEY_UP)) {
        buffer_move_up(b);
    }
    if (key_hit(KEY_DOWN)) {
        buffer_move_down(b);
    }
    if (key_hit(KEY_HOME)) {
        buffer_move_home(b);
    }
    if (key_hit(KEY_END)) {
        buffer_move_end(b);
    }
    return changed;
}

void editor_view_page(EditorView *ev, int rows, int dir)
{
    for (int i = 0; i < rows; i++) {
        if (dir < 0) {
            buffer_move_up(&ev->buf);
        } else {
            buffer_move_down(&ev->buf);
        }
    }
}

void editor_view_follow(EditorView *ev, int rows, int cols)
{
    const Buffer *b = &ev->buf;
    if (b->row < ev->top) {
        ev->top = b->row;
    }
    if (b->row >= ev->top + rows) {
        ev->top = b->row - rows + 1;
    }
    if (b->col < ev->left) {
        ev->left = b->col;
    }
    if (b->col >= ev->left + cols) {
        ev->left = b->col - cols + 1;
    }
}

/* --- highlighting ------------------------------------------------------------ */

typedef enum { HL_TEXT, HL_KEYWORD, HL_COMMENT, HL_LITERAL, HL_API, HL_PREPROC } Highlight;

static const char *const keywords[] = {
    "int", "void", "if", "else", "while", "for", "return", "printf", "char", "struct", "const",
};

static bool word_in(const char *w, size_t n, const char *const *list, int count)
{
    for (int i = 0; i < count; i++) {
        if (strlen(list[i]) == n && strncmp(list[i], w, n) == 0) {
            return true;
        }
    }
    return false;
}

static bool ident_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

/* Classifies every byte of one line. in_comment carries a block comment
 * from the line above and is updated for the line below. */
static void classify(const char *s, unsigned char *out, bool *in_comment,
                     const char *const *extra, int extra_count)
{
    size_t len = strlen(s);
    size_t i = 0;
    size_t first = strspn(s, " \t");
    if (!*in_comment && s[first] == '#') {
        memset(out, HL_PREPROC, len);
        return;
    }
    while (i < len) {
        if (*in_comment) {
            out[i] = HL_COMMENT;
            if (s[i] == '*' && s[i + 1] == '/') {
                out[i + 1] = HL_COMMENT;
                i += 2;
                *in_comment = false;
                continue;
            }
            i++;
            continue;
        }
        char c = s[i];
        if (c == '/' && s[i + 1] == '/') {
            memset(out + i, HL_COMMENT, len - i);
            return;
        }
        if (c == '/' && s[i + 1] == '*') {
            *in_comment = true;
            out[i] = out[i + 1] = HL_COMMENT;
            i += 2;
            continue;
        }
        if (c == '"') {
            size_t j = i + 1;
            while (j < len && s[j] != '"') {
                j += (s[j] == '\\' && j + 1 < len) ? 2 : 1;
            }
            size_t end = j < len ? j + 1 : len;
            memset(out + i, HL_LITERAL, end - i);
            i = end;
            continue;
        }
        if (ident_char(c)) {
            size_t j = i;
            while (j < len && ident_char(s[j])) {
                j++;
            }
            Highlight h = HL_TEXT;
            if (c >= '0' && c <= '9') {
                h = HL_LITERAL;
            } else if (word_in(s + i, j - i, keywords, (int)(sizeof keywords / sizeof keywords[0]))) {
                h = HL_KEYWORD;
            } else if (extra != NULL && word_in(s + i, j - i, extra, extra_count)) {
                h = HL_API;
            }
            memset(out + i, h, j - i);
            i = j;
            continue;
        }
        out[i] = HL_TEXT;
        i++;
    }
}

static Style style_for(Highlight h)
{
    switch (h) {
    case HL_KEYWORD: return style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    case HL_COMMENT: return style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    case HL_LITERAL: return style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    case HL_API: return style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    case HL_PREPROC: return style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    default: return style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    }
}

void editor_view_draw(const EditorView *ev, Grid *g, int x, int y, int w, int h, const char *title,
                      bool focused, const char *const *extra, int extra_count)
{
    const Buffer *b = &ev->buf;
    Style frame = style_of(focused ? PAL_PHOSPHOR : PAL_DIM, PAL_BG, ATTR_NONE);
    Style number = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    Style cursor = style_of(PAL_BG, PAL_SIGNAL, ATTR_BLINK);

    grid_window(g, x, y, w, h, title, BOX_SINGLE, frame);
    int rows = h - 2;
    int cols = w - 2 - EDITOR_GUTTER;
    int text_x = x + 1 + EDITOR_GUTTER;

    /* block comments that start above the visible lines */
    bool in_comment = false;
    unsigned char kinds[BUFFER_LINE_BYTES];
    for (int line = 0; line < ev->top && line < buffer_line_count(b); line++) {
        classify(buffer_line(b, line), kinds, &in_comment, extra, extra_count);
    }
    for (int i = 0; i < rows; i++) {
        int line = ev->top + i;
        if (line >= buffer_line_count(b)) {
            break;
        }
        int row_y = y + 1 + i;
        char num[16];
        snprintf(num, sizeof num, "%3d ", line + 1);
        bool marked = line + 1 == ev->mark;
        grid_print(g, x + 1, row_y, num, marked ? style_of(PAL_AMBER, PAL_BG, ATTR_NONE) : number);
        if (marked) {
            grid_put(g, x + EDITOR_GUTTER, row_y, 0x25BA, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
        }

        const char *s = buffer_line(b, line);
        memset(kinds, 0, sizeof kinds);
        classify(s, kinds, &in_comment, extra, extra_count);
        const char *p = s;
        uint32_t cp;
        size_t used;
        int col = 0;
        while ((used = utf8_decode(p, &cp)) > 0) {
            int screen = col - ev->left;
            if (screen >= cols) {
                break;
            }
            if (screen >= 0) {
                grid_put(g, text_x + screen, row_y, cp, style_for((Highlight)kinds[p - s]));
            }
            p += used;
            col++;
        }
    }

    int cy = b->row - ev->top;
    int cx = b->col - ev->left;
    if (focused && cy >= 0 && cy < rows && cx >= 0 && cx < cols) {
        const char *s = buffer_line(b, b->row);
        uint32_t under = ' ';
        for (int c = 0; c <= b->col; c++) {
            size_t used = utf8_decode(s, &under);
            if (used == 0) {
                under = ' ';
                break;
            }
            s += used;
        }
        grid_put(g, text_x + cx, y + 1 + cy, under, cursor);
    }
}
