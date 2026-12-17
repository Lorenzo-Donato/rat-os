#ifndef RATOS_ARENA_GRAPH_H
#define RATOS_ARENA_GRAPH_H

#include "arena/waste.h"
#include "term/grid.h"

typedef struct {
    int x, y, w, h;
} GraphBox;

/* Bars of n values, two heights to a row, shared out among the columns:
 * each one shows the average of its share. most is the top; 0 takes the
 * largest. Returns how many columns were used. */
int graph_draw(Grid *g, GraphBox box, const int *values, int n, int most, PaletteIndex color);

/* The column of a value, for marks under the bars. */
int graph_column(GraphBox box, int n, int i);

/* Under a graph of the whole match: ^ where the code changed. */
void graph_rebuilds(Grid *g, GraphBox box, const Waste *w);

/* A bar lying down, w columns for most. */
void graph_level(Grid *g, int x, int y, int w, int value, int most, PaletteIndex color);

#endif
