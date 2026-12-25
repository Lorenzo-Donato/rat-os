/* What R-07 suggests doing next, and the way there. */
#include "scenes/next_step.h"

#include <stdio.h>

#include "arena/drills.h"
#include "core/catalog.h"
#include "core/i18n.h"
#include "core/saves.h"
#include "guide/guide.h"
#include "guide/route.h"
#include "guide/trail.h"
#include "progress/progress.h"
#include "scenes/guide_parts.h"
#include "scenes/scenes.h"
#include "story/story.h"

static bool knows_c(const App *app)
{
    return app->settings.code_level >= FAMILIARITY_LEVELS - 1;
}

/* The reading comes before anything else, and only until something is done. */
static int lesson_now(const App *app)
{
    if (trail_done_count(progress()) > 0 || story_progress()->cleared > 0) {
        return -1;
    }
    const int lesson = guide_first_lesson(app->settings.editor_level, app->settings.code_level);
    return lesson >= 0 && (guide_state.visited_mask & (1u << lesson)) == 0 ? lesson : -1;
}

NextStep next_step_now(const App *app)
{
    return (NextStep){lesson_now(app), route_next(knows_c(app))};
}

void next_step_name(NextStep s, char *out, size_t size)
{
    if (s.lesson >= 0) {
        snprintf(out, size, "%s · %s", tr(S_RT_ACADEMY), guide_module(s.lesson)->title[i18n_lang()]);
    } else if (s.step >= 0) {
        snprintf(out, size, "%s · %s (%d/%d)", route_module_name(route_at(s.step).module), route_title(s.step),
                 route_done(s.step), route_size(s.step));
    } else {
        snprintf(out, size, "%s", tr(S_RT_OVER));
    }
}

const char *next_step_why(NextStep s)
{
    return s.lesson >= 0 ? tr(S_RT_LESSON_WHY) : s.step >= 0 ? route_why(s.step) : tr(S_RT_OVER_WHY);
}

static void open_stage(App *app, int i)
{
    const Stage stage = trail_at(i);
    if (stage.kind == STAGE_FIELD) {
        arena_open_field(app, stage.index);
    } else {
        studio_open_mission(app, stage.index);
    }
}

/* The Catalog and the story open on their lists, at the right line. */
static void open_catalog(App *app, int problem)
{
    CatalogProgress *p = catalog_progress();
    p->filter_diff = p->filter_tag = -1;
    p->selected = problem;
    app->next_scene = SCENE_CATALOG;
}

static void open_story(App *app, int chapter)
{
    story_progress()->selected = chapter;
    app->next_scene = SCENE_STORY;
}

void next_step_open_at(App *app, int step)
{
    const int activity = route_activity(step);
    switch (route_at(step).module) {
    case ROUTE_TRAIL: open_stage(app, activity); break;
    case ROUTE_STORY: open_story(app, activity); break;
    case ROUTE_MEMORIES: memories_open_at(app, activity); break;
    case ROUTE_DRILLS: drill_open_at(app, activity); break;
    case ROUTE_CATALOG: open_catalog(app, activity); break;
    case ROUTE_CONQUEST: arena_open_battle(app); break;
    default: break;
    }
}

void next_step_open(App *app, NextStep s)
{
    if (s.lesson >= 0) {
        guide_open(app, s.lesson, false);
    } else if (s.step >= 0) {
        next_step_open_at(app, s.step);
    }
}

void next_step_watch(App *app)
{
    static int step = -1, slot = -1;
    static double next_look;
    if (app->tutorial.on || saves_current() < 0 || saves_current() != slot) {
        slot = app->tutorial.on ? -1 : saves_current();
        step = -1;
        next_look = 0.0;
        if (slot < 0) {
            return;
        }
    }
    if (app->time < next_look) {
        return;
    }
    next_look = app->time + 0.5;
    const int now = route_next(knows_c(app));
    if (step >= 0 && now != step && route_finished(step)) {
        char name[120];
        next_step_name((NextStep){-1, now}, name, sizeof name);
        snprintf(app->notice, sizeof app->notice, tr(S_RT_MOVED), name);
        app->notice_until = app->time + 6.0;
    }
    step = now;
}
