#ifndef RATOS_TERMINAL_H
#define RATOS_TERMINAL_H

#include "app/app.h"

/* The desk's terminal: the line being typed, what was printed, and the
 * commands that open the rest of the game. File commands go to
 * shell/shell.h. */

void terminal_open(void);    /* clears it and greets */
void terminal_reset(void);   /* back to ~, with no history: another save */
void terminal_update(App *app, double dt);
void terminal_draw(Grid *g, int x, int y, int w, int h);

#endif
