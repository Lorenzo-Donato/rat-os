#ifndef RATOS_TOPICS_H
#define RATOS_TOPICS_H

#include "guide/activity.h"

/* The concepts of the Handbook, and the activities that teach each one.
 * A topic is a page of the Handbook; a page without a topic (keys, the
 * terminal, the whole Arena) is no lesson, and is always shown. */

#define TOPICS_MOST 64
#define TOPIC_ACTIVITIES_MOST 160

int topic_count(void);
const char *topic_page(int topic);
int topic_find(const char *page);   /* index or -1: always shown */

/* Fills out, which holds TOPIC_ACTIVITIES_MOST, and returns how many. */
int topic_activities(int topic, Activity *out);
bool topic_teaches(int topic, Activity a);

/* The page to read about an activity, or NULL. */
const char *topic_page_of(Activity a);

/* A mission of RatStudio that trains by itself the idea of a page that an
 * activity uses: the closest one, or the first not done yet, or the
 * first; -1 if there is none. */
int topic_practice(const char *page, Activity a);

#define TOPIC_NEEDS_MOST 4

/* The pages to know before this one. They are a suggestion: nothing is
 * locked. A test asks that the trail teaches each of them first. */
int topic_needs(const char *page, const char *out[TOPIC_NEEDS_MOST]);

#endif
