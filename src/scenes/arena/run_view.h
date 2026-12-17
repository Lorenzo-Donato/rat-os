#ifndef RATOS_ARENA_RUN_VIEW_H
#define RATOS_ARENA_RUN_VIEW_H

#include "arena/run.h"
#include "scenes/arena/session.h"
#include "term/grid.h"

/* The round of a run, beside the map and beside the editor: the rule of
 * the task in words, how far each side went, and what is still to be
 * written. */

/* In a wide window, with everything. */
void run_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* In the narrow one under the map, next to the code. */
void run_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* "Cofre 2/3 · a rival resolveu · vira em 12" */
void run_line(const ArenaSession *s, char *out, size_t size);

/* The words of the game that the task needs, in up to rows lines. */
int run_words_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int rows);

/* One way to answer a module the rival took. */
const char *run_answer(Module m);

/* The end of a run: seals and modules of both, in up to rows lines.
 * Returns how many it took. */
int run_report_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int rows);

#endif
