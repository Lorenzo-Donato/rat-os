#ifndef RATOS_ARENA_REPORT_H
#define RATOS_ARENA_REPORT_H

#include "scenes/arena/session.h"

/* The two colonies side by side, and the player's match before this one,
 * once a battle is over. */
void report_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

#endif
