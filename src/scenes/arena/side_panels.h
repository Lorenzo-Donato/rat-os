#ifndef RATOS_ARENA_SIDE_PANELS_H
#define RATOS_ARENA_SIDE_PANELS_H

#include "scenes/arena/session.h"

/* What the Arena shows beside the board. */

/* The battle: both colonies in a few lines. */
/* The next step in this battle, and how, or "". */
void battle_advice(char *out, size_t size);

void battle_state_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* The same in a narrow window. */
void battle_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* What to do here, the hint after a defeat and how far it went. */
/* Negative scroll previews the first page in the editor. Returns the clamped
 * offset. more, which may be NULL, tells if there is anything to scroll. */
int objective_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h, int scroll, bool *more);

/* The lines of the program around the action of the selected rat, lit
 * where they ran; while rehearsing, the calls the operator's keys made. */
void lens_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

#endif
