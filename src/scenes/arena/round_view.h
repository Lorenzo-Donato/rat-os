#ifndef RATOS_ROUND_VIEW_H
#define RATOS_ROUND_VIEW_H

#include "scenes/arena/session.h"
#include "term/grid.h"

/* The round being played: what it does to the map and to the code, the
 * spells and, for whoever may know it, what comes next. */

/* True at the start of a round, while nothing moves: time to rewrite. */
bool round_is_new(const ArenaSession *s);

/* Everything about the round, in a wide window. */
void round_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* The same beside the editor, in a narrow one. */
void round_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* An idea of code for this round and what thinking costs, in up to rows
 * lines. Returns how many it took; none out of a battle in rounds. */
int round_idea_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int rows);

/* "Rodada 3: frio · vira em 12 · carga 8 · Escudo 5" */
void round_line(const ArenaSession *s, char *out, size_t size);

/* Tells in the status line what changed, and where the code feels it. */
void round_tell(ArenaSession *s);

#endif
