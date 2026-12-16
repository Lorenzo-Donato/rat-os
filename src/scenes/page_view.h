#ifndef RATOS_PAGE_VIEW_H
#define RATOS_PAGE_VIEW_H

#include "term/grid.h"

/* Draws a page of text in a box of w x h cells, skipping scroll lines,
 * and keeps scroll inside the page. The markup is the handbook's: "# "
 * starts a heading and two spaces keep a line as it is, colored as C.
 * F keys appear as the player chose to see them. */
void page_view_draw(Grid *g, int x, int y, int w, int h, const char *body, int *scroll);

#endif
