#include "guide/tier.h"

#include "arena/fields.h"
#include "core/catalog.h"
#include "core/i18n.h"
#include "core/mission.h"
#include "guide/trail.h"
#include "memories/memories.h"
#include "story/story.h"

#define FIRST_ACTS 2    /* one idea at a time, a line or two to write */
#define LAST_ACTS 10    /* threads, and the kernel */

static int act_of(StageKind kind, int index)
{
    const int at = trail_of(kind, index);
    return at >= 0 ? trail_at(at).act : 0;
}

static Tier in_the_trail(StageKind kind, int index)
{
    const int act = act_of(kind, index);
    if (act <= FIRST_ACTS) {
        return TIER_INTRO;
    }
    return act >= LAST_ACTS ? TIER_MASTERY : TIER_GUIDED;
}

/* The two chapters of small maps teach; the last one asks for everything. */
static Tier chapter_tier(int index)
{
    if (index < 2) {
        return TIER_INTRO;
    }
    return index == story_count() - 1 ? TIER_MASTERY : TIER_ALONE;
}

static Tier exercise_tier(int index)
{
    static const Tier tiers[] = {
        [MEM_LEARN] = TIER_INTRO, [MEM_PREDICT] = TIER_GUIDED, [MEM_REPAIR] = TIER_GUIDED,
        [MEM_BUILD] = TIER_ALONE, [MEM_OPTIMIZE] = TIER_TUNING,
    };
    return tiers[memories_at(index)->mode];
}

Tier tier_of(Activity a)
{
    switch (a.kind) {
    case ACTIVITY_MISSION: return in_the_trail(STAGE_MISSION, a.index);
    case ACTIVITY_FIELD: return field_at(a.index)->lesson ? in_the_trail(STAGE_FIELD, a.index) : TIER_ALONE;
    case ACTIVITY_CHAPTER: return chapter_tier(a.index);
    case ACTIVITY_PROBLEM: return catalog_at(a.index)->diff == CAT_HARD ? TIER_MASTERY : TIER_ALONE;
    default: return exercise_tier(a.index);
    }
}

const char *tier_name(Tier t)
{
    static const StrId names[TIER_COUNT] = {S_MN_TIER_INTRO, S_MN_TIER_GUIDED, S_MN_TIER_ALONE, S_MN_TIER_TUNING, S_MN_TIER_MASTERY};
    return tr(names[t]);
}
