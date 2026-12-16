#ifndef RATOS_EDITOR_VIEW_H
#define RATOS_EDITOR_VIEW_H

#include <stdbool.h>

#include "app/app.h"
#include "core/buffer.h"

/* The code editor that RatStudio and the Arena's Worktree share: a
 * buffer, its scroll position, keyboard editing and a drawing with line
 * numbers and C highlighting. Page keys are left to the scene. */

typedef struct {
    Buffer buf;
    int top;    /* first visible line */
    int left;   /* first visible column */
    int mark;   /* line (from 1) marked as running, 0 for none */
    bool ready;
} EditorView;

bool editor_view_init(EditorView *ev);
void editor_view_free(EditorView *ev);

/* Typing, Enter, Tab, Backspace, Delete, arrows, Home, End and Ctrl+Z.
 * Returns true if the text changed. */
bool editor_view_input(EditorView *ev, App *app);

/* Moves the cursor a page up (dir < 0) or down. */
void editor_view_page(EditorView *ev, int rows, int dir);

/* Keeps the cursor inside a text area of rows x cols. */
void editor_view_follow(EditorView *ev, int rows, int cols);

/* Draws the text inside the box (x, y, w, h), border included, with the
 * title on the border. Highlights C keywords, comments, strings,
 * numbers and the names in extra_words (may be NULL). */
void editor_view_draw(const EditorView *ev, Grid *g, int x, int y, int w, int h, const char *title,
                      bool focused, const char *const *extra_words, int extra_count);

#define EDITOR_GUTTER 5

#endif
