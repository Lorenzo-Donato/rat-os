#ifndef RATOS_OPS_PARTS_H
#define RATOS_OPS_PARTS_H

#include <stdbool.h>

#include "scenes/arena/board.h"
#include "scenes/arena/run_desk.h"
#include "term/split.h"
#include "term/grid.h"

/* What the files of the operations workspace share. */

typedef struct {
    bool placed;        /* the cursor started on the nest */
    int field;          /* where it was placed */
    BoardLook look;
    int log_scroll, hint_scroll;
    bool hint_more;      /* the objective does not fit: the page keys turn it, and Shift takes them to the events */
    int log_turn, log_count;
    int log_rows;       /* events in sight */
    bool finished;
    bool wide;          /* the map takes the screen */
    bool picker;        /* independent Arena practice picker overlay (P) */
    int pick_row;
    bool legend;        /* what each symbol means, beside the board (L) */
} OpsView;

/* What the semi-automatic mode may stop for, by the key that chooses it. */
enum { STOP_CHOICES = 6 };

extern OpsView ops_view;
extern const unsigned ops_stop_flags[STOP_CHOICES];
void ops_picker_draw(Grid *g);
void ops_draw_wide(const ArenaSession *s, Grid *g);
void ops_draw_panels(ArenaSession *s, Grid *g);
void ops_draw_log(const Match *m, Grid *g, int x, int y0, int w, int h);

#endif
