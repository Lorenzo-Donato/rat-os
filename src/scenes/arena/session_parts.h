#ifndef RATOS_SESSION_PARTS_H
#define RATOS_SESSION_PARTS_H

#include "app/app.h"
#include "scenes/arena/session.h"

/* What the files of the session share. */

void session_tell_turn(ArenaSession *s);
void session_finish_match(ArenaSession *s, App *app);

#endif
