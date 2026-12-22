#ifndef RATOS_GAME_H
#define RATOS_GAME_H

#include "app/app.h"

/* Moving between the title screen and a game. */

/* Starts playing the save that is open now, at the desk. */
void game_begin(App *app);

/* R-07's tour: closes the save, starts in RatStudio with everything new
 * and in memory, and ends at the title screen. Nothing done in it
 * reaches a save. */
void tour_begin(App *app, int step);
void tour_begin_track(App *app, TutorialTrack track);
void tour_end(App *app);

/* True, with a beep, if the tour is on: the trail and the other screens
 * wait until it ends, so a key never takes the player away from it. */
bool tour_holds(App *app);

/* For --scene: opens the save played last, or makes the first one. */
void game_begin_directly(App *app);

/* Writes what the save keeps about the game itself. */
void game_keep(App *app);

#endif
