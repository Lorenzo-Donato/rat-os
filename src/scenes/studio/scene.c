#include <stdio.h>
#include <string.h>
#include <time.h>

#include "arena/breaks.h"
#include "arena/word_help.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/progress.h"
#include "core/trail.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "scenes/studio/state.h"
#include "scenes/studio/views.h"

Studio studio_state;
char studio_source[SOURCE_MAX];
SplitDrag studio_split;
Lang studio_lang;

int studio_panel_w(const Grid *g)
{
    int max_w = g->cols - 36;
    if (max_w < 28) max_w = 28;
    return split_resolve(&studio_split, PANEL_W_DEFAULT, 28, max_w);
}

KnownWord studio_words[6]; /* the base words and the mission's function */

/* --- scene -------------------------------------------------------------------- */

/* Opens as the command line asks: a mission, a view, a step. */
static void studio_apply_start(App *app)
{
    const StartOptions *o = &app->start;
    int asked = o->mission != NULL ? mission_find(o->mission) : -1;
    studio_open(asked >= 0 ? asked : progress()->last);
    if (o->studio_step >= 0) {
        studio_run_mission(app);
        int last = memory_steps(&studio_state.report) - 1;
        studio_state.step = last < 0 ? 0 : o->studio_step < last ? o->studio_step : last;
    } else if (asked < 0) {
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_READY));
    }
    studio_state.view = (View)o->studio_view;
    app->start.studio_view = VIEW_MISSION;
}

void studio_enter(App *app)
{
    studio_lang = i18n_lang();
    if (!studio_state.ready) {
        if (!editor_view_init(&studio_state.ed, studio_words, studio_set_words(NULL))) {
            return;
        }
        studio_state.ready = true;
        studio_state.catalog_idx = -1;
        studio_load_farm();
        if (catalog_active() >= 0) {
            studio_open_problem(catalog_active());
        } else {
            studio_apply_start(app);
        }
    } else if (catalog_active() >= 0 && studio_state.catalog_idx != catalog_active()) {
        studio_open_problem(catalog_active());
    } else if (catalog_active() < 0 && studio_state.catalog_idx >= 0) {
        studio_open(studio_state.mission);
    }
    /* the farm keeps producing while the player is elsewhere */
    int gained = farm_collect(&studio_state.farm, (long long)time(NULL));
    if (gained > 0 && studio_state.catalog_idx < 0) {
        snprintf(studio_state.status, sizeof studio_state.status, tr(S_FARM_IDLE), gained);
    }
}

const char *studio_hint(void)
{
    if (!studio_state.ready) return NULL;
    if (studio_state.catalog_idx >= 0) {
        return catalog_at(studio_state.catalog_idx)->mission.hint[i18n_lang()];
    }
    bool open = progress()->missions[studio_state.mission].passes == 0;
    return open && level_rules(level_now())->hints ? mission_at(studio_state.mission)->hint[i18n_lang()] : NULL;
}

/* Only writes down what to open: the scene may not exist yet. */
void studio_open_mission(App *app, int mission)
{
    catalog_set_active(-1);
    if (studio_state.ready) {
        studio_switch_mission(mission);
    } else {
        progress()->last = mission;
    }
    app->next_scene = SCENE_STUDIO;
}

void studio_open_trail(App *app, int stage)
{
    catalog_set_active(-1);
    app->next_scene = SCENE_STUDIO;
    app->start.studio_view = VIEW_CAMPAIGN; /* if this is the first visit */
    studio_state.view = VIEW_CAMPAIGN;
    studio_state.selected = stage;
}

void studio_open_catalog(App *app, int problem)
{
    catalog_set_active(problem);
    if (studio_state.ready) {
        studio_save_source(true);
        studio_open_problem(problem);
    }
    app->next_scene = SCENE_STUDIO;
}

void studio_reset(void)
{
    editor_view_free(&studio_state.ed);
    memset(&studio_state, 0, sizeof studio_state);
    studio_state.catalog_idx = -1;
}

void studio_leave(App *app)
{
    (void)app;
    if (studio_state.ready) {
        studio_save_source(true);
        farm_collect(&studio_state.farm, (long long)time(NULL));
        studio_save_progress();
    }
}
