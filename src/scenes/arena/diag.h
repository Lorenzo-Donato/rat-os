#ifndef RATOS_ARENA_DIAG_H
#define RATOS_ARENA_DIAG_H

#include "core/i18n.h"
#include "scenes/arena/session.h"

/* F3 Diagnostics: what every rat decided, the build, the match history. */

void diag_input(ArenaSession *s, App *app);
void diag_draw(ArenaSession *s, Grid *g);
StrId diag_help(void);

#endif
