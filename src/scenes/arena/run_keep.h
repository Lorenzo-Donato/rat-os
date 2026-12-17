#ifndef RATOS_ARENA_RUN_KEEP_H
#define RATOS_ARENA_RUN_KEEP_H

#include "scenes/arena/session.h"

/* A run left in the middle waits in the save: its turns, and where the
 * player was between them. The code is in the project, as always. */

/* Nothing is kept of a run that has not begun or is over. */
void run_keep(const ArenaSession *s);
void run_forget(void);

/* Goes on from where it was. False if there is none, or if it is from
 * another version of the rules or of another match than the setup asks
 * for; s is then as it was. */
bool run_take_back(ArenaSession *s);

#endif
