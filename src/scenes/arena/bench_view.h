#ifndef RATOS_BENCH_VIEW_H
#define RATOS_BENCH_VIEW_H

#include "core/i18n.h"
#include "scenes/arena/session.h"
#include "term/grid.h"

/* The bench, over the whole battle screen: see battle/bench.h. In
 * free mode it compares programs; for a run or the conquest, the last run. */

/* True while it is open: then the keys are its own. start is set when the
 * player wants to play the map chosen there. */
bool bench_view_input(ArenaSession *s, bool *start);
bool bench_view_draw(Grid *g);  /* false if it is closed */
bool bench_view_open(void);
StrId bench_view_help(void);
void bench_view_close(void);

#endif
