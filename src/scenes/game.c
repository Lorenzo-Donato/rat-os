#include "scenes/game.h"

#include <time.h>

#include "arena/fields.h"
#include "core/battles.h"
#include "core/matches.h"
#include "core/conquest.h"
#include "core/progress.h"
#include "core/project.h"
#include "core/saves.h"
#include "core/story.h"
#include "scenes/scenes.h"

/* Nothing of the game played before stays in memory. */
static void forget_all(void)
{
    desk_reset();
    studio_reset();
    arena_reset();
    project_forget();
    progress_forget();
    battles_forget();
    matches_forget();
    conquest_forget();
    story_forget();
}

void game_begin(App *app)
{
    forget_all();
    app->tutorial.on = false;
    app->next_scene = SCENE_DESK;
}

void tour_begin(App *app, int step)
{
    if (!app->tutorial.on) {
        game_keep(app);
    }
    saves_close();
    forget_all();
    tutorial_start(&app->tutorial, step);
    app->next_scene = SCENE_STUDIO;
}

void tour_end(App *app)
{
    app->tutorial = (Tutorial){0};
    app->next_scene = SCENE_TITLE;
}

bool tour_holds(App *app)
{
    if (app->tutorial.on) {
        beeper_play(&app->beeper, BEEP_FAULT);
    }
    return app->tutorial.on;
}

void game_begin_directly(App *app)
{
    if (app->start.tutorial >= 0) { /* a tour, with no save open */
        tutorial_start(&app->tutorial, app->start.tutorial);
        return;
    }
    long long now = (long long)time(NULL);
    int latest = saves_latest();
    if (latest >= 0) {
        saves_open(latest, now);
    } else {
        int slot = saves_free_slot();
        if (slot >= 0) {
            saves_create(slot, tr(S_NEW_DEFAULT), now);
        }
    }
    int field = app->start.field != NULL ? field_find(app->start.field) : -1;
    if (field >= 0) {
        progress()->field = field;
        battles()->free = field == field_battle();
    }
}

void game_keep(App *app)
{
    (void)app;
    saves_write((long long)time(NULL));
}
