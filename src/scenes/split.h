#ifndef RATOS_SPLIT_H
#define RATOS_SPLIT_H

#include <stdbool.h>

#include "term/grid.h"

/* Draggable window-border splitters for RatOS's internal CRT panes.
 * Hovering a pane boundary lights up a subtle grip and switches the OS
 * mouse cursor to a resize arrow; dragging smoothly resizes both panes. */

typedef struct {
    int size;       /* pane width/height in cells; 0 = use default */
    bool dragging;
    bool hovered;
} SplitDrag;

/* Call once per frame before scene update, and once after update. */
void split_frame_begin(void);
void split_frame_end(bool scripted);

/* True if any splitter is currently being dragged. */
bool split_is_dragging(void);

/* Resolves current size, using fallback when d->size == 0, clamped to [min_size, max_size]. */
int split_resolve(const SplitDrag *d, int fallback, int min_size, int max_size);

/* Handles mouse hover + drag on a vertical border at column `border_x`
 * spanning rows [y0..y1]. If `from_right` is true, `d->size` stores the
 * right pane width (`total_cols - border_x`); otherwise left pane width (`border_x`).
 * Returns true while dragging so the scene can suppress click-through. */
bool split_v_update(SplitDrag *d, const GridPointer *p, int total_cols,
                    int border_x, int y0, int y1,
                    int min_size, int max_size, bool from_right);

/* Handles mouse hover + drag on a horizontal border at row `border_y`
 * spanning columns [x0..x1]. If `from_bottom` is true, `d->size` stores the
 * bottom pane height (`total_rows - border_y`); otherwise top height (`border_y`). */
bool split_h_update(SplitDrag *d, const GridPointer *p, int total_rows,
                    int border_y, int x0, int x1,
                    int min_size, int max_size, bool from_bottom);

/* Draws a subtle grip indicator along the divider when hovered or dragging. */
void split_v_draw(const SplitDrag *d, Grid *g, int border_x, int y0, int y1);
void split_h_draw(const SplitDrag *d, Grid *g, int border_y, int x0, int x1);

#endif
