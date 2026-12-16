#include "scenes/game.h"

#include <time.h>

#include "arena/fields.h"
#include "core/progress.h"
#include "core/project.h"
#include "core/saves.h"
#include "scenes/scenes.h"

void game_begin(App *app)
{
    desk_reset();
    studio_reset();
    arena_reset();
    project_forget();
    progress_forget();
    app->tutorial = (Tutorial){saves_info()->tutorial, false};
    app->next_scene = SCENE_DESK;
}

void game_begin_directly(App *app)
{
    long long now = (long long)time(NULL);
    int latest = saves_latest();
    if (latest >= 0) {
        saves_open(latest, now);
    } else {
        saves_create(0, tr(S_NEW_DEFAULT), now);
    }
    int field = app->start.field != NULL ? field_find(app->start.field) : -1;
    if (field >= 0) {
        progress()->field = field;
    }
    bool asked = app->start.tutorial >= 0;
    bool in_memory = saves_current() < 0; /* tests and screenshots: no tour unless asked for */
    app->tutorial = (Tutorial){asked ? app->start.tutorial : in_memory ? tutorial_count() : saves_info()->tutorial, false};
}

void game_keep(App *app)
{
    saves_info()->tutorial = app->tutorial.step;
    saves_write((long long)time(NULL));
}
