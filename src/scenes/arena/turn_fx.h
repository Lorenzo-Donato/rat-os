#ifndef RATOS_ARENA_TURN_FX_H
#define RATOS_ARENA_TURN_FX_H

#include "scenes/arena/picture.h"

/* What the last turn did, acted out over the picture: slashes, shots in
 * flight, hammers, crumbs changing hands, ruins falling and what is left
 * of the dead. Only what the player's colony saw is drawn. With motion
 * reduced the turn is always settled and only the marks show. */
void turn_fx_draw(const ArenaSession *s, Picture *p);

#endif
