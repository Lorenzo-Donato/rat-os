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

#endif
