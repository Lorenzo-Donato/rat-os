#ifndef RATOS_ARENA_OPS_H
#define RATOS_ARENA_OPS_H

#include "core/i18n.h"
#include "scenes/arena/session.h"

/* F1 Operations: the board, the colony, the events, the turn controls. */

void ops_input(ArenaSession *s, App *app);
void ops_draw(ArenaSession *s, Grid *g);
void ops_look_at_rat(const ArenaSession *s); /* the cursor goes to the rat followed */
bool ops_escape(ArenaSession *s);   /* ESC closed something of it */
bool ops_covered(void);             /* a list or the setup is over the match */
StrId ops_help(const ArenaSession *s);

#endif
