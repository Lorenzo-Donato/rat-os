#ifndef RATOS_ARENA_OPS_H
#define RATOS_ARENA_OPS_H

#include "scenes/arena/session.h"

/* F1 Operations: the board, the colony, the events, the turn controls. */

void ops_input(ArenaSession *s, App *app);
void ops_draw(ArenaSession *s, Grid *g);

#endif
