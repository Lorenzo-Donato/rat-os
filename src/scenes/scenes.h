#ifndef RATOS_SCENES_H
#define RATOS_SCENES_H

#include "app/app.h"

/* Each scene redraws the whole grid every frame from its own state. */

void boot_enter(App *app);   /* starts at app->start.boot_time, once */
void boot_update(App *app, double dt);
void boot_draw(App *app);

void desk_enter(App *app);
void desk_update(App *app, double dt);
void desk_draw(App *app);

void studio_enter(App *app);
void studio_leave(App *app);  /* saves the code and the farm */
void studio_update(App *app, double dt);
void studio_draw(App *app);

void arena_enter(App *app);
void arena_update(App *app, double dt);
void arena_draw(App *app);
/* Saves the Arena's open files and project, e.g. before quitting. */
void arena_leave(App *app);

/* Shared art */
void art_logo(Grid *grid, int x, int y, Style style);
int art_logo_width(void);
void art_rat_badge(Grid *grid, int x, int y, Style style);
/* A small walking rat on two rows; frame alternates its tail and feet. */
void art_rat_walk(Grid *grid, int x, int y, int frame, bool facing_left, Style body, Style detail);
int art_rat_walk_width(void);

#endif
