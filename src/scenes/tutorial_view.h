#ifndef RATOS_TUTORIAL_VIEW_H
#define RATOS_TUTORIAL_VIEW_H

#include "app/app.h"

/* R-07's box over RatStudio and the Arena, while the tour lasts. */

/* Returns true if the tutorial took this frame's keys. */
bool tutorial_input(App *app, double dt);
void tutorial_draw(App *app);

#endif
