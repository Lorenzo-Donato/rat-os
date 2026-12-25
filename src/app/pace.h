#ifndef RATOS_PACE_H
#define RATOS_PACE_H

#include <stdbool.h>

/* How long the frames of a --soak take, and what the slowest ones were
 * doing. Off in a normal game, where every call returns at once. */

typedef enum {
    PACE_UPDATE,   /* the scene and its rules, and what they saved */
    PACE_GRID,     /* writing the cells */
    PACE_PICTURE,  /* drawing them, and the wait for the screen */
    PACE_PARTS
} PacePart;

void pace_start(bool on);
void pace_frame_begin(void);
void pace_done(PacePart part);     /* the part that ends now */
void pace_frame_end(int scene);

/* One line with the totals, then the slowest frames. */
void pace_report(bool crt, bool audio, bool music);

#endif
