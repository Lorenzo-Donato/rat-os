#ifndef RATOS_ARENA_LEAGUE_VIEW_H
#define RATOS_ARENA_LEAGUE_VIEW_H

#include "scenes/arena/session.h"

/* The league, over the map of the battle setup: L starts and leaves it. */

/* Keys and a few turns a frame. True while it is open: the setup waits. */
bool league_view_input(ArenaSession *s);
bool league_view_draw(Grid *g, int x, int y, int w, int h);
void league_view_close(void);

#endif
