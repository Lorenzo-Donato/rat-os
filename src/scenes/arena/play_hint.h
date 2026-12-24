#ifndef RATOS_ARENA_PLAY_HINT_H
#define RATOS_ARENA_PLAY_HINT_H

#include "scenes/arena/session.h"

/* The keys that play the turns from any workspace, and what they would do
 * now: run, pause or play again. Drawn on row y, against the right edge. */
void play_hint_draw(const ArenaSession *s, Grid *g, int y);

#endif
