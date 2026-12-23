#ifndef RATOS_SCENES_NOTICE_H
#define RATOS_SCENES_NOTICE_H

#include <stdbool.h>

#include "app/app.h"
#include "core/i18n.h"

/* What a key or the radio just did, over the screen for a moment. */

void notice_say(App *app, StrId what, bool on);
void notice_draw(App *app);
void notice_draw_music(App *app);

#endif
