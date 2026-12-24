#ifndef RATOS_SCENES_NEXT_STEP_H
#define RATOS_SCENES_NEXT_STEP_H

#include <stddef.h>

#include "app/app.h"

/* Where R-07 suggests going now, for every screen that says it: the desk,
 * the terminal, the Academy and the route. */

typedef struct {
    int lesson;   /* a module of the Academy, or -1 */
    int step;     /* of the route, or -1; both are -1 when it is complete */
} NextStep;

NextStep next_step_now(const App *app);

/* "História · Capítulo 2: patrulha (0/1)", in the player's language. */
void next_step_name(NextStep s, char *out, size_t size);
const char *next_step_why(NextStep s);
void next_step_open(App *app, NextStep s);

/* Opens a step of the route at its first activity not done yet. */
void next_step_open_at(App *app, int step);

/* Once a frame: says so when the suggested step was just finished. */
void next_step_watch(App *app);

#endif
