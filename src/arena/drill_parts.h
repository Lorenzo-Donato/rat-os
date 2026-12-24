#ifndef RATOS_DRILL_PARTS_H
#define RATOS_DRILL_PARTS_H

#include "arena/drills.h"
#include "arena/rules.h"

/* What the files with the exercises share. */

#define TURN(body) "void on_turn_started(void)\n{\n" body "}\n"
#define COLONY(body) "void on_colony_turn(void)\n{\n" body "}\n"

typedef struct {
    const Drill *drills;
    int count;
} DrillSet;

DrillSet drill_set_rat(void);
DrillSet drill_set_nest(void);
DrillSet drill_set_works(void);
DrillSet drill_set_items(void);
DrillSet drill_set_rounds(void);
DrillSet drill_set_events(void);
DrillSet drill_set_field(void);
DrillSet drill_set_news(void);
DrillSet drill_set_modules(void);

/* The room of every exercise: walls around, the colony's nest at the left,
 * the rival's at the top right with one worker beside it. */
#define ROOM_W 12
#define ROOM_H 9
#define ROOM_NEST_X 2
#define ROOM_NEST_Y 4

void drill_room(DrillWorld *w, int cols, int rows);
int drill_random(DrillWorld *w, int n);               /* 0 to n - 1 */
int drill_between(DrillWorld *w, int low, int high);  /* both included */
Colony *drill_home(DrillWorld *w);

/* A rat of the player's, somewhere with free floor all around. */
Unit *drill_rat(DrillWorld *w, Kind kind);
Unit *drill_rat_by_nest(DrillWorld *w, Kind kind);    /* the nest is at its WEST */
Unit *drill_unit(DrillWorld *w, Side side, Kind kind, int x, int y);
Unit *drill_bug(DrillWorld *w, Species species, int x, int y);
void drill_deposit(DrillWorld *w, Tile tile, int x, int y, int amount);
Building *drill_work(DrillWorld *w, Side side, Kind kind, int x, int y); /* finished */
void drill_trap(DrillWorld *w, TrapKind kind, int x, int y, bool ours);  /* the colony knows it */
void drill_item(DrillWorld *w, Item item, int quality, int x, int y);    /* the same */
void drill_rich(DrillWorld *w);                       /* enough for anything */

/* Something the turn before did, for the callbacks. */
void drill_told(DrillWorld *w, ArenaEvent ev);

#endif
