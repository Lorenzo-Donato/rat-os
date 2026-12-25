#ifndef RATOS_EDITOR_VIEW_H
#define RATOS_EDITOR_VIEW_H

#include <stdbool.h>

#include "app/app.h"
#include "core/buffer.h"
#include "core/complete.h"
#include "term/palette.h"
#include "vm/vm.h"

/* The code editor that RatStudio and the Arena's Worktree share: a
 * buffer, its scroll position, the keyboard, the autocomplete list and a
 * drawing with line numbers and C highlighting. Page keys, Ctrl+S and
 * the like are left to the scene. */

#define EDITOR_GUTTER 5

/* A word of the game's beside a line. It is drawn after the text when it
 * fits, and is never part of it. */
typedef struct {
    int line;           /* from 1 */
    const char *text;
    const char *brief;  /* for when text does not fit */
    PaletteIndex color;
} EditorNote;

#define EDITOR_NOTES 8

typedef struct {
    Buffer buf;
    int top;    /* first visible line */
    int mark;   /* line (from 1) marked as running, 0 for none */
    PaletteIndex mark_color; /* PAL_BG: the usual amber */
    const VmCoverage *lines; /* the lines that ran, or NULL */
    int lines_file;          /* this file's index in them */
    const int *breaks;       /* lines with a breakpoint */
    int break_count;
    EditorNote notes[EDITOR_NOTES];
    int note_count;
    int related_line;
    int error;  /* line (from 1) with an error, 0 for none */
    const KnownWord *words;  /* the game's names: highlighted and suggested */
    int word_count;
    Suggestions suggestions;
    bool suggesting;         /* the list is open */
    int chosen;
    bool browsed;            /* the player moved in the list, so Enter accepts */
    int x, y, cols, rows;  /* last drawn text area, excluding the gutter */
    bool dragging, scrolled, clicked;
    TextPos click;
    double click_time;
    bool ready;
} EditorView;

bool editor_view_init(EditorView *ev, const KnownWord *words, int word_count);
void editor_view_free(EditorView *ev);

/* What a frame of input did; 0 if nothing changed. */
enum { EDIT_CHANGED = 1, EDIT_COMPLETED = 2 };

/* All the editing keys; the manual (guide/handbook.c) lists them. */
int editor_view_input(EditorView *ev, App *app);

/* ESC belongs to the suggestion list while it is open: closes it and
 * returns true. Ask before using ESC for anything else. */
bool editor_view_escape(EditorView *ev);

/* Moves the cursor a page up (dir < 0) or down. */
void editor_view_page(EditorView *ev, int rows, int dir);

/* Keeps the cursor inside a text area of rows x cols. Long lines go on
 * below, so nothing is ever cut. */
void editor_view_follow(EditorView *ev, int rows, int cols);

/* Scrolls until a line (from 1) shows, near the middle if it did not. */
void editor_view_reveal(EditorView *ev, int line, int rows, int cols);

/* Draws the text inside the box (x, y, w, h), border included, with the
 * title on the border. */
void editor_view_draw(EditorView *ev, Grid *g, int x, int y, int w, int h, const char *title, bool focused);

#endif
