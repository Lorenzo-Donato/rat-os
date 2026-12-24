#ifndef RATOS_ROUTE_H
#define RATOS_ROUTE_H

#include <stdbool.h>
#include <stddef.h>

#include "core/i18n.h"

/* The order R-07 suggests for the whole game, across the modules: learn an
 * idea in the RatStudio, use it in the story, go deeper in Rat Memories. The
 * trail orders the missions and fields; the route says when to leave it, and
 * for where. What was done is read from the progress each module keeps, so
 * nothing is recorded here, and an old save is already on its way.
 *
 * It suggests. It locks nothing, and the Arena never asks for it. */

typedef enum {
    ROUTE_TRAIL,      /* missions and fields, like trail_at */
    ROUTE_STORY,      /* chapters, like story_at */
    ROUTE_MEMORIES,   /* exercises, like memories_at */
    ROUTE_DRILLS,     /* of the API training, like drill_at */
    ROUTE_CATALOG,    /* problems, like catalog_at */
    ROUTE_CONQUEST,   /* sectors, like sector_at */
    ROUTE_MODULES
} RouteModule;

typedef struct {
    RouteModule module;
    int first, last;                /* activities of the module, both included */
    int stretch;                    /* of the route, from 0 */
    bool c_basics;                  /* optional for who already programs in C */
    const char *title[LANG_COUNT];
    const char *why[LANG_COUNT];    /* why here, and not before or after */
} RouteStep;

int route_count(void);
RouteStep route_at(int step);
const char *route_title(int step);
const char *route_why(int step);

int route_stretch_count(void);
const char *route_stretch_name(int stretch);
const char *route_module_name(RouteModule m);

int route_size(int step);           /* activities in the step */
int route_done(int step);           /* how many of them were done */
bool route_finished(int step);

/* The first activity of the step not done yet, or its first one. */
int route_activity(int step);
const char *route_activity_title(int step, int activity);

/* The step to suggest now, or -1 when there is none left. */
int route_next(bool knows_c);

#endif
