#include "scenes/game.h"

#include <time.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "battle/battles.h"
#include "battle/matches.h"
#include "battle/conquest.h"
#include "guide/knowledge.h"
#include "guide/ladder.h"
#include "progress/progress.h"
#include "progress/project.h"
#include "core/saves.h"
#include "core/catalog.h"
#include "story/story.h"
#include "memories/progress.h"
#include "scenes/scenes.h"

/* Nothing of the game played before stays in memory. */
static void forget_all(void)
{
    desk_reset();
    studio_reset();
    arena_reset();
    memories_reset();
    drill_reset();
    project_forget();
    progress_forget();
    battles_forget();
    matches_forget();
    conquest_forget();
    story_forget();
    catalog_forget();
    memories_forget();
    drill_forget();
    knowledge_forget();
    ladder_forget();
}

void game_begin(App *app)
{
    forget_all();
    app->back.on = false;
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

void tour_begin_track(App *app, TutorialTrack track)
{
    if (track == TRACK_CLASSIC) {
        tour_begin(app, 0);
        return;
    }
    bool had_save = saves_current() >= 0;
    tutorial_start_track(&app->tutorial, track, 0, had_save);
    if (track == TRACK_TERMINAL) {
        app->next_scene = SCENE_DESK;
    } else if (track == TRACK_ARENA) {
        arena_open_field(app, 0);
    } else if (track == TRACK_STORY) {
        app->next_scene = SCENE_STORY;
    } else if (track == TRACK_VISION) {
        catalog_set_active(-1);
        app->next_scene = SCENE_STUDIO;
    }
}

void tour_end(App *app)
{
    bool keep = app->tutorial.keep_save;
    TutorialTrack track = app->tutorial.track;
    app->tutorial = (Tutorial){0};
    if (track == TRACK_CLASSIC) {
        app->next_scene = SCENE_TITLE;
    } else if (!keep) {
        guide_open(app, -1, false);
    }
}

bool tour_holds(App *app)
{
    if (app->tutorial.on && app->tutorial.track == TRACK_CLASSIC) {
        beeper_play(&app->beeper, BEEP_FAULT);
        return true;
    }
    return false;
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
