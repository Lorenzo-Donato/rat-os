#ifndef RATOS_ARENA_SETUP_H
#define RATOS_ARENA_SETUP_H

#include "scenes/arena/session.h"

/* Where a colony battle is put together: map, terrain, foe, faults and
 * seed; and whether it is a run, a sector of the conquest or a free one. It covers Operations while it is open. */

void setup_open(ArenaSession *s);
bool setup_is_open(void);
void setup_close(ArenaSession *s);

/* ESC inside it: closes what is over it. False if there is nothing. */
bool setup_escape(void);
void setup_input(ArenaSession *s, App *app);
void setup_draw(const ArenaSession *s, Grid *g);

#endif
