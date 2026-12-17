#ifndef RATOS_ARENA_DRAFT_H
#define RATOS_ARENA_DRAFT_H

#include "scenes/arena/session.h"
#include "term/grid.h"

/* The table between two rounds of a run, over whatever was on the screen:
 * first the cards, then the rival's answer and the task of the round. */

typedef enum { DRAFT_STAYS, DRAFT_WRITE, DRAFT_LOOK } DraftEnd;

bool draft_is_open(const ArenaSession *s);

/* DRAFT_WRITE: it was read, and the editor is next. DRAFT_LOOK: the
 * player wants to see the map first; it opens again before the turn. */
DraftEnd draft_input(ArenaSession *s, App *app);

void draft_draw(const ArenaSession *s, Grid *g);
StrId draft_help(const ArenaSession *s);

#endif
