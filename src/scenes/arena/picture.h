#ifndef RATOS_ARENA_PICTURE_H
#define RATOS_ARENA_PICTURE_H

#include "scenes/arena/board.h"

/* The field as a picture: what each cell looks like right now, before the
 * camera decides which of them fit in the window. */

typedef struct {
    uint32_t left, right;   /* two characters per cell keep the board square-ish */
    Style style;
    int weight;             /* which cell stands for a block of them, far away */
} CellLook;

enum { WEIGHT_NONE, WEIGHT_FLOOR, WEIGHT_WALL, WEIGHT_CRUMBS, WEIGHT_THING, WEIGHT_UNIT, WEIGHT_MARK };

typedef struct {
    CellLook cells[ARENA_MAX_H][ARENA_MAX_W];
} Picture;

/* The playback of a turn, in the order of the rules. Everything is over
 * at STAGE_SETTLED. */
typedef enum { STAGE_BITES, STAGE_STEPS, STAGE_CARGO, STAGE_SETTLED } TurnStage;

/* The stage being shown, and how far into it: 0 to 1. */
TurnStage turn_stage(const ArenaSession *s, double *phase);

/* A unit: its class and its number, or its health. */
CellLook picture_unit(const Unit *u, bool followed, bool health);

/* The map, the units on their way and what the last turn did. */
void picture_paint(const ArenaSession *s, const BoardLook *look, Picture *p);

/* A map nobody played yet, without fog. */
void picture_map(const Arena *a, Picture *p);

/* The marks of a run's task, over a map. */
void picture_marks(const Arena *a, Picture *p);

#endif
