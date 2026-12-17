#ifndef RATOS_ARENA_WASTE_VIEW_H
#define RATOS_ARENA_WASTE_VIEW_H

#include "scenes/arena/session.h"
#include "term/grid.h"

/* F3, lost actions: where in the code the turns of the rats went, what
 * to ask about each place, and whether the last rewrite helped. */

void waste_view_input(ArenaSession *s, App *app);
void waste_view_draw(ArenaSession *s, Grid *g);

/* What lost the most between two turns, in one line; false if too little
 * was lost to be worth a word. */
bool waste_worst(const ArenaSession *s, int from, int to, char *out, size_t size);

#endif
