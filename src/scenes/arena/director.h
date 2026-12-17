#ifndef RATOS_DIRECTOR_H
#define RATOS_DIRECTOR_H

#include "scenes/arena/session.h"

/* Who the screen follows in an autonomous match: the rat that something
 * just happened to, with a line that tells what, and whether the program
 * has a function that hears about it. */

void director_note(ArenaSession *s);   /* after a turn */
void director_yield(ArenaSession *s);  /* the player chose a rat: leave it be for a while */

#endif
