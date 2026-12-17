#ifndef RATOS_ARENA_REPLAY_H
#define RATOS_ARENA_REPLAY_H

#include "scenes/arena/session.h"

/* Looking back at a match, turn by turn, with the code that ran in each.
 * In a battle a round may then be taken up again with new code. */

void replay_keys(ArenaSession *s, App *app);

/* The curve of the battle, the turns that matter, and why this round went
 * the way it did. */
void replay_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

#endif
