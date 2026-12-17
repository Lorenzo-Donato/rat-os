#ifndef RATOS_TEST_STAGE_H
#define RATOS_TEST_STAGE_H

#include "arena/rules.h"

/* An empty field for trying one rule at a time. */

extern Arena world;
extern ArenaLog events;     /* of the last turn */
extern TurnInput input;     /* of the next one; empty again after it */

/* Nothing but floor and the nests, with one rat of each side: the first
 * at (6,3), of the kind asked for, the other at (6,8). */
Unit *stage_open(Kind kind);
int stage_other(void);                              /* the rival's one, as an index */
Unit *stage_join(Side side, Kind kind, int x, int y); /* one more rat */
Building *stage_raise(Side side, Kind kind, int x, int y);

void stage_turn(void);
const ArenaEvent *stage_told(EventKind kind);       /* the first of them, or NULL */
bool stage_refused(ArenaRefusal why);

#endif
