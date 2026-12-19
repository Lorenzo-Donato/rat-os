#ifndef RATOS_ARENA_DOCS_H
#define RATOS_ARENA_DOCS_H

#include "scenes/arena/session.h"

/* F4 Docs: the API and the rules. */

bool docs_clear(void);
void docs_input(ArenaSession *s, App *app);
void docs_draw(ArenaSession *s, Grid *g);

#endif
