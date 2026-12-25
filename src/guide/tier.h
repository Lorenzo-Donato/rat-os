#ifndef RATOS_TIER_H
#define RATOS_TIER_H

#include "guide/activity.h"

/* How much an activity expects the player to do alone. It is worked out
 * from what the activity is (its act, its module, the kind of exercise),
 * so new content has a tier without a table to fill. It says what to
 * expect, and locks nothing. */
typedef enum { TIER_INTRO, TIER_GUIDED, TIER_ALONE, TIER_TUNING, TIER_MASTERY, TIER_COUNT } Tier;

Tier tier_of(Activity a);
const char *tier_name(Tier t);

#endif
