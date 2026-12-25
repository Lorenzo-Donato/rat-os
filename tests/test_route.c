/* The order suggested across the modules. */
#include <string.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "battle/conquest.h"
#include "core/catalog.h"
#include "guide/activity.h"
#include "guide/knowledge.h"
#include "guide/route.h"
#include "guide/topics.h"
#include "guide/trail.h"
#include "memories/progress.h"
#include "player_tests.h"
#include "progress/progress.h"
#include "story/story.h"
#include "test.h"

static void forget(void)
{
    progress_forget();
    story_forget();
    catalog_forget();
    memories_forget();
    drill_forget();
    conquest_forget();
    knowledge_forget();
}

/* Marks a step as done, as its module would. */
static void finish(int step)
{
    const RouteStep s = route_at(step);
    for (int i = s.first; i <= s.last; i++) {
        switch (s.module) {
        case ROUTE_TRAIL:
            if (trail_at(i).kind == STAGE_FIELD) {
                progress()->fields[trail_at(i).index].wins = 1;
            } else {
                progress()->missions[trail_at(i).index].passes = 1;
            }
            break;
        case ROUTE_STORY: story_record_win(story_progress(), i, 10, 1); break;
        case ROUTE_MEMORIES: memories_progress()->entry[i].done = true; break;
        case ROUTE_DRILLS: drill_record(i); break;
        case ROUTE_CATALOG: catalog_progress()->entry[i].solved = true; break;
        case ROUTE_CONQUEST: conquest()->held = i + 1; break;
        default: CHECK(false);
        }
    }
}

/* A new mission, chapter or exercise cannot be left out of the route, and
 * each module is met in its own order. */
static void test_whole(void)
{
    static const RouteModule whole[] = {ROUTE_TRAIL, ROUTE_STORY, ROUTE_MEMORIES, ROUTE_CATALOG, ROUTE_CONQUEST};
    const int size[ROUTE_MODULES] = {
        [ROUTE_TRAIL] = trail_count(), [ROUTE_STORY] = story_count(), [ROUTE_MEMORIES] = MEMORIES_EXERCISES,
        [ROUTE_CATALOG] = catalog_count(), [ROUTE_CONQUEST] = sector_count(),
    };
    int next[ROUTE_MODULES] = {0};
    int stretch = 0;
    for (int i = 0; i < route_count(); i++) {
        const RouteStep s = route_at(i);
        CHECK(s.first <= s.last && route_size(i) == s.last - s.first + 1);
        CHECK(s.stretch == stretch || s.stretch == stretch + 1);
        stretch = s.stretch;
        if (s.module != ROUTE_DRILLS) {
            CHECK(s.first == next[s.module]);
            next[s.module] = s.last + 1;
        }
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(s.title[lang]) && strlen(s.title[lang]) > 0);
            CHECK(drawable(s.why[lang]) && strlen(s.why[lang]) > 0);
        }
        CHECK(drawable(route_activity_title(i, route_activity(i))) && drawable(route_module_name(s.module)));
    }
    CHECK(stretch == route_stretch_count() - 1);
    for (size_t k = 0; k < sizeof whole / sizeof whole[0]; k++) {
        CHECK(next[whole[k]] == size[whole[k]]);
    }
}

static int step_with(RouteModule m, int activity)
{
    for (int i = 0; i < route_count(); i++) {
        const RouteStep s = route_at(i);
        if (s.module == m && activity >= s.first && activity <= s.last) {
            return i;
        }
    }
    return -1;
}

/* What teaches a page of the Handbook on the trail comes before the other
 * modules that use it: a chapter never asks for something not seen yet. */
static void test_order(void)
{
    Activity all[TOPIC_ACTIVITIES_MOST];
    for (int t = 0; t < topic_count(); t++) {
        const int n = topic_activities(t, all);
        int taught = -1;
        for (int i = 0; i < n; i++) {
            if (all[i].kind != ACTIVITY_MISSION) {
                continue;
            }
            const int step = step_with(ROUTE_TRAIL, trail_of(STAGE_MISSION, all[i].index));
            taught = taught < 0 || step < taught ? step : taught;
        }
        for (int i = 0; i < n && taught >= 0; i++) {
            const int step = all[i].kind == ACTIVITY_CHAPTER    ? step_with(ROUTE_STORY, all[i].index)
                             : all[i].kind == ACTIVITY_EXERCISE ? step_with(ROUTE_MEMORIES, all[i].index)
                             : all[i].kind == ACTIVITY_PROBLEM  ? step_with(ROUTE_CATALOG, all[i].index)
                                                                : route_count();
            if (step <= taught) {
                fprintf(stderr, "  %s comes before %s is taught\n", activity_id(all[i]), topic_page(t));
                CHECK(false);
            }
        }
    }
    /* functions, before the first battle; easy problems, before the medium and the hard */
    CHECK(step_with(ROUTE_TRAIL, trail_of(STAGE_MISSION, mission_find("area"))) < step_with(ROUTE_STORY, 2));
    for (int i = 0; i < catalog_count(); i++) {
        /* a step for each difficulty, in order */
        const int step = step_with(ROUTE_CATALOG, i), before = i > 0 ? step_with(ROUTE_CATALOG, i - 1) : step;
        const bool harder = i > 0 && catalog_at(i)->diff != catalog_at(i - 1)->diff;
        CHECK(harder ? step > before : step == before);
    }
}

static void test_next(void)
{
    forget();
    CHECK(route_next(false) == 0 && route_done(0) == 0 && !route_finished(0));
    CHECK(route_activity(0) == 0);

    /* who knows C goes past its basics, and meets the rats' API in the story */
    const int expert = route_next(true);
    CHECK(route_at(expert).module == ROUTE_STORY && route_at(expert).first == 0);

    /* started: the same step, further on */
    progress()->missions[mission_find("acordar")].passes = 1;
    CHECK(route_next(false) == 0 && route_done(0) == 1 && route_activity(0) == 1);
    finish(0);
    CHECK(route_finished(0) && route_next(false) == 1 && route_activity(0) == 0);

    /* what was done out of order counts when its turn comes */
    finish(2);
    CHECK(route_next(false) == 1);
    finish(1);
    CHECK(route_next(false) == 3);

    for (int i = 0; i < route_count(); i++) {
        finish(i);
        CHECK(route_finished(i));
    }
    CHECK(route_next(false) == -1 && route_next(true) == -1);
    forget();
    CHECK(route_next(false) == 0);
}

void test_route(void)
{
    test_whole();
    test_order();
    test_next();
}
