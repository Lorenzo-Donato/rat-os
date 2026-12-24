#ifndef RATOS_ARENA_MONITOR_TABS_H
#define RATOS_ARENA_MONITOR_TABS_H

#include "scenes/arena/session.h"
#include "term/grid.h"
#include "term/split.h"

/* The tabs of the monitor, and what they share. Only they include it. */

enum { TAB_Y = 2, TAB_MOST = 48 };

/* The rows a tab has; TAB_MOST is more than any window gives. */
static inline int tab_height(const Grid *g)
{
    return g->rows - 2 - TAB_Y;
}

/* As much of the tab as rows take of the smallest one. */
static inline int tab_share(const Grid *g, int rows)
{
    return rows * tab_height(g) / (SCREEN_ROWS - 2 - TAB_Y);
}

void troops_input(ArenaSession *s, App *app);
void troops_draw(ArenaSession *s, Grid *g);
void stores_draw(ArenaSession *s, Grid *g);
void economy_draw(ArenaSession *s, Grid *g);
void tactics_input(ArenaSession *s, App *app);
void tactics_draw(ArenaSession *s, Grid *g);
void profiler_input(ArenaSession *s, App *app);
void profiler_draw(ArenaSession *s, Grid *g);
void events_input(ArenaSession *s, App *app);
void events_draw(ArenaSession *s, Grid *g);
void ranking_input(ArenaSession *s, App *app);
void ranking_draw(ArenaSession *s, Grid *g);

/* The next rat of the player's in a direction, or the same at the end. */
int troops_neighbor(const ArenaSession *s, int from, int step);

/* What the programs thought in the last turn is at hand: it is not after
 * a match was taken up from a save. */
bool monitor_has_reports(const ArenaSession *s);

/* Goes to the turn in the replay, following a rat (an id; 0: whoever it
 * was), and to a line of the player's code. */
void monitor_show_turn(ArenaSession *s, int turn, int unit);
void monitor_show_line(ArenaSession *s, App *app, const char *path, int line);

/* To the tab of the troops, with this rat chosen. False if it is gone. */
bool monitor_show_rat(ArenaSession *s, int unit);

#endif
