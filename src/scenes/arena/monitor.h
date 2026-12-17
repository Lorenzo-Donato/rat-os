#ifndef RATOS_ARENA_MONITOR_H
#define RATOS_ARENA_MONITOR_H

#include "core/i18n.h"
#include "scenes/arena/session.h"

/* F3 RatMonitor: one question to a tab. What is shown was measured in
 * the match, or is written in its state; and of the rival, only what the
 * colony sees. The tabs follow the same rat as the rest of the Arena. */

void monitor_input(ArenaSession *s, App *app);
void monitor_draw(ArenaSession *s, Grid *g);
void monitor_open_losses(void);  /* where the next visit begins */
StrId monitor_help(const ArenaSession *s);

#endif
