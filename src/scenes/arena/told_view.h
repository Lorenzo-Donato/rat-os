#ifndef RATOS_TOLD_VIEW_H
#define RATOS_TOLD_VIEW_H

#include "scenes/arena/session.h"
#include "term/grid.h"

/* The notices of the game, heard or not: a subject of the events' tab. */
void told_input(ArenaSession *s, App *app);
void told_draw(const ArenaSession *s, Grid *g);

#endif
