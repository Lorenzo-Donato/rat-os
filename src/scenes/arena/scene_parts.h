#ifndef RATOS_SCENE_PARTS_H
#define RATOS_SCENE_PARTS_H

#include "arena/arena.h"
#include "arena/match.h"
#include "scenes/arena/run_desk.h"
#include "scenes/arena/session.h"
#include "term/grid.h"

/* What the files of the Arena's scene share. */

/* A transcript is data, never a live run. Keep the active session (including
 * code, rewind checkpoints and progression) completely outside the viewer. */
typedef struct {
    Match record;
    Arena frame;
    Playback play;
} Viewer;

extern ArenaSession arena_session;
extern Viewer *arena_viewer;
void viewer_close(void);
void viewer_load(void);
void viewer_update(double dt);
void viewer_draw(Grid *g);

#endif
