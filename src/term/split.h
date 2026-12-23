#ifndef RATOS_SPLIT_H
#define RATOS_SPLIT_H

#include <stdbool.h>

#include "term/grid.h"

/* Panes side by side or one over the other, with dividers the mouse moves,
 * after Hyprland's tiles: a divider takes from one neighbor to give to the
 * other, and the rest of the screen stays where it is.
 *
 * A screen lays its panes out while drawing and then shows the dividers:
 *
 *   static Split split;
 *   SplitRow row = split_columns(&split, 0, g->cols, 0, 2, (SplitPane[]){{34, 20}, {0, 40}});
 *   ... draw the panes at row.at[i], row.size[i] wide ...
 *   split_show(g, &row, top, bottom);
 *
 * That is all: split_input moves whatever dividers the last frame showed.
 * Drag a divider, or a crossing to move two; or hold the right button
 * anywhere in a pane to move the dividers nearest to it. Two clicks on a
 * divider put its panes back as they came. */

enum { SPLIT_PANES = 5 };

/* What the player made of a row of panes. Zeroed: as they came. */
typedef struct {
    int panes;                      /* 0: nothing was moved */
    double end[SPLIT_PANES - 1];    /* where each one ends, as a share of the row */
} Split;

typedef struct {
    int want;   /* cells, until the player moves a divider; one pane has 0: what is left */
    int least;
} SplitPane;

/* Panes laid out in a row: of columns, or of lines. */
typedef struct {
    Split *split;
    bool upright;   /* the dividers are vertical lines */
    int panes, from, length, gap;
    int at[SPLIT_PANES], size[SPLIT_PANES], least[SPLIT_PANES];
} SplitRow;

/* gap: empty cells between two panes. */
SplitRow split_columns(Split *s, int x, int w, int gap, int panes, const SplitPane *pane);
SplitRow split_lines(Split *s, int y, int h, int gap, int panes, const SplitPane *pane);

/* After the panes are drawn: lights the divider under the mouse, and lets
 * it be dragged. first and last: the rows (or columns) the dividers cross. */
void split_show(Grid *g, const SplitRow *row, int first, int last);

/* Before drawing a frame: forgets the dividers of the one before. */
void split_begin(void);

/* Before the scene's update. A pointer that is busy with a divider is
 * hidden from the scene. now: in seconds. */
void split_input(GridPointer *p, double now);

/* Lets go of the divider, if one is held. */
void split_release(void);

typedef enum { SPLIT_NONE, SPLIT_SIDEWAYS, SPLIT_UPDOWN, SPLIT_BOTH } SplitHold;

/* Which way the divider held, or under the mouse, moves. */
SplitHold split_hold(void);

#endif
