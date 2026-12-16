#ifndef RATOS_ARENA_BOARD_H
#define RATOS_ARENA_BOARD_H

#include "scenes/arena/session.h"

/* The field, as Operations and the Worktree show it. The last turn plays
 * back in the order of the rules: bites, then steps, then cargo. When it
 * settles, the marks stay until the next turn: an arrow where a unit
 * left, and a red cell where an action was refused. */

enum { BOARD_X = 0, BOARD_Y = 1, BOARD_W = 29, BOARD_H = 15 };

typedef enum { VIEW_MAP, VIEW_API, VIEW_RESOURCES, VIEW_THREAT, VIEW_HEALTH, VIEW_COUNT } BoardView;

/* Two characters a cell, one, or the whole map whatever its size. */
typedef enum { ZOOM_NEAR, ZOOM_MID, ZOOM_WHOLE, ZOOM_COUNT } Zoom;

typedef struct {
    BoardView view;
    Zoom zoom;
    bool cursor;         /* show where the operator is looking; without it, follows the rat */
    int cur_x, cur_y;
} BoardLook;

void board_draw(const ArenaSession *s, Grid *g, const BoardLook *look);

/* The same map in a window of any size. */
void board_draw_in(const ArenaSession *s, Grid *g, const BoardLook *look, int x, int y, int w, int h);

/* The whole map in a window, with the part the board shows marked. */
void board_draw_minimap(const ArenaSession *s, Grid *g, const BoardLook *look, int x, int y, int w, int h);

/* A map nobody played yet, without fog. */
void board_draw_preview(const Arena *a, Grid *g, int x, int y, int w, int h);

/* The unit the operator can see at a cell, or NULL. */
const Unit *board_unit(const Arena *a, int x, int y);

/* The battle: both colonies in a few lines. */
void battle_state_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);


/* The same in a narrow window. */
void battle_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* What to do here, the hint after a defeat and how far it went. */
void objective_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

/* The lines of the program around the action of the selected rat, lit
 * where they ran; while rehearsing, the calls the operator's keys made. */
void lens_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h);

#endif
