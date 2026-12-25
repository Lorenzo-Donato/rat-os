#ifndef RATOS_SCRIPT_H
#define RATOS_SCRIPT_H

#include <stdbool.h>

#include "term/grid.h"

/* Plays the game from a text file, one command per line, so a test can
 * press real keys and read the real screen:
 *
 *   key Ctrl+S        presses and releases a key
 *   type int x = 1;   types the characters, one per frame
 *   slow 6            from here on, types one every 6 frames
 *   mouse 8 3 down    left button at a grid cell (down, drag, up, scroll+, scroll-)
 *   mouse 8 3 grab    the right button (grab, drag, drop); cells may be outside the grid
 *   resize 1280x720   changes the window size
 *   wait 30           lets frames pass (60 are a second)
 *   until some text   waits until a line of the screen has it, a minute at most
 *   expect some text  fails if no line of the screen has it
 *   absent some text  fails if a line of the screen has it
 *   english           from here on, fails if a screen shows Portuguese
 *   # comment
 *
 * The game ends with the script; a failed line is reported with the
 * screen of that moment. */

bool script_load(const char *path);
bool script_running(void);   /* a script was loaded and has not ended */
bool script_failed(void);
const char *script_line(void);   /* the one being played */

/* Before the scene's update: presses the keys of this frame, and says
 * where the mouse is. */
GridPointer script_press(const Grid *grid);

/* After the scene's drawing: checks the screen and moves on. */
void script_check(const Grid *grid);

#endif
