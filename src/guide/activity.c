#include "guide/activity.h"

#include <string.h>

#include "arena/fields.h"
#include "core/catalog.h"
#include "memories/progress.h"
#include "progress/progress.h"
#include "story/story.h"

int activity_count(ActivityKind kind)
{
    switch (kind) {
    case ACTIVITY_MISSION: return mission_count();
    case ACTIVITY_FIELD: return field_count();
    case ACTIVITY_CHAPTER: return story_count();
    case ACTIVITY_PROBLEM: return catalog_count();
    case ACTIVITY_EXERCISE: return MEMORIES_EXERCISES;
    default: return 0;
    }
}

const char *activity_id(Activity a)
{
    switch (a.kind) {
    case ACTIVITY_MISSION: return mission_at(a.index)->id;
    case ACTIVITY_FIELD: return field_at(a.index)->scenario->id;
    case ACTIVITY_CHAPTER: return story_at(a.index)->id;
    case ACTIVITY_PROBLEM: return catalog_at(a.index)->mission.id;
    case ACTIVITY_EXERCISE: return memories_at(a.index)->mission.id;
    default: return "";
    }
}

int activity_find(ActivityKind kind, const char *id)
{
    for (int i = 0; i < activity_count(kind); i++) {
        if (strcmp(activity_id((Activity){kind, i}), id) == 0) {
            return i;
        }
    }
    return -1;
}

bool activity_done(Activity a)
{
    switch (a.kind) {
    case ACTIVITY_MISSION: return progress()->missions[a.index].passes > 0;
    case ACTIVITY_FIELD: return progress()->fields[a.index].wins > 0;
    case ACTIVITY_CHAPTER: return story_is_cleared(story_progress(), a.index);
    case ACTIVITY_PROBLEM: return catalog_progress()->entry[a.index].solved;
    case ACTIVITY_EXERCISE: return memories_progress()->entry[a.index].done;
    default: return false;
    }
}

bool activity_tried(Activity a)
{
    return activity_done(a) || (a.kind == ACTIVITY_MISSION && progress()->missions[a.index].failures > 0);
}

bool activity_solid(Activity a)
{
    return a.kind == ACTIVITY_MISSION ? brain_solid(progress(), a.index) : activity_done(a);
}
