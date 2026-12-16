#ifndef RATOS_GAME_H
#define RATOS_GAME_H

#include "app/app.h"

/* Moving between the title screen and a game. */

/* Starts playing the save that is open now, at the desk. */
void game_begin(App *app);

/* For --scene: opens the save played last, or makes the first one. */
void game_begin_directly(App *app);

/* Writes what the save keeps about the game itself. */
void game_keep(App *app);

#endif
