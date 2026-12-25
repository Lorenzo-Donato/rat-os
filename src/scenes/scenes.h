#ifndef RATOS_SCENES_H
#define RATOS_SCENES_H

#include "app/app.h"

/* Each scene redraws the whole grid every frame from its own state. */

void boot_enter(App *app);   /* starts at app->start.boot_time, once */
void boot_update(App *app, double dt);
void boot_draw(App *app);

void title_enter(App *app);  /* menu, saves and settings */
void title_update(App *app, double dt);
void title_draw(App *app);

void desk_enter(App *app);
void desk_update(App *app, double dt);
void desk_draw(App *app);

void studio_enter(App *app);
void studio_leave(App *app);  /* saves the code and the farm */
void studio_update(App *app, double dt);
void studio_draw(App *app);
void studio_open_mission(App *app, int mission);   /* goes there */
void studio_open_trail(App *app, int stage);       /* the list, on a stage */
void studio_open_catalog(App *app, int problem);   /* opens a Catalog CP challenge */
void studio_practice(App *app, int mission);       /* the same, and ESC comes back here */
void arena_open_field(App *app, int field);
void arena_open_battle(App *app); /* the colony battles, at their setup */
void arena_open_practice(App *app); /* independent free practice sandbox */
void arena_open_story(App *app, int chapter); /* Story Mode chapter in Arena */
void arena_open_file(App *app, const char *path);  /* in the editor, with the project as it is */

bool arena_shows_text(void);      /* code or documentation, rather than the field */
bool arena_in_battle(void);       /* the open match is a colony battle, not a field */
bool arena_in_story(void);        /* the open match belongs to Story Mode */
bool arena_has_session(void);     /* true once the Arena has an active session */
int arena_music_context(void);    /* RadioContext matching Arena's current state */
void arena_enter(App *app);
void arena_update(App *app, double dt);
void arena_draw(App *app);
/* Saves the Arena's open files and project, e.g. before quitting. */
void arena_leave(App *app);

void story_enter(App *app);
void story_update(App *app, double dt);
void story_draw(App *app);

void guide_enter(App *app);
void guide_update(App *app, double dt);
void guide_draw(App *app);
void guide_open(App *app, int module_index, bool force_checkin);
void guide_open_route(App *app);  /* the order suggested across the modules */

void catalog_enter(App *app);
void catalog_update(App *app, double dt);
void catalog_draw(App *app);
int catalog_shown(void);                          /* the problem selected, or -1 */

void memories_enter(App *app);
void memories_leave(App *app);  /* saves the code and the progress */
void memories_update(App *app, double dt);
void memories_draw(App *app);
void memories_open_at(App *app, int exercise);  /* the archive, on this one */
void drill_enter(App *app);   /* the API training */
void drill_update(App *app, double dt);
void drill_draw(App *app);
void drill_open_at(App *app, int drill);        /* the list, on this one */
void drill_leave(App *app);   /* saves the program */

/* Forget what belongs to the save that was open, without writing it;
 * the next visit loads from the save that is open then. */
void desk_reset(void);
void studio_reset(void);
void arena_reset(void);
void memories_reset(void);
void drill_reset(void);

/* Shared art */
void art_logo(Grid *grid, int x, int y, Style style);
int art_logo_width(void);
void art_rat_badge(Grid *grid, int x, int y, Style style);
/* A small walking rat on two rows; frame alternates its tail and feet. */
void art_rat_walk(Grid *grid, int x, int y, int frame, bool facing_left, Style body, Style detail);
int art_rat_walk_width(void);

#endif
