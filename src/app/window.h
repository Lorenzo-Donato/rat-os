#ifndef RATOS_WINDOW_H
#define RATOS_WINDOW_H

#include "app/app.h"
#include "term/font.h"

/* The window's size is the text's size: the reference grid determines the
 * presets. Workspaces also respond to manual resizing. */

#define LOGICAL_W (SCREEN_COLS * FONT_CELL_W)
#define LOGICAL_H (SCREEN_ROWS * FONT_CELL_H)

/* The largest scale that fits the monitor. */
int window_max_scale(void);

/* Resizes and centers the window. 0, or more than fits: what fits, up to 2. */
void window_set_scale(int scale);

#endif
