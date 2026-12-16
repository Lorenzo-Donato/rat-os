#ifndef RATOS_RECORD_H
#define RATOS_RECORD_H

#include <stdbool.h>

#include "raylib.h"

/* Records the game: PATH gets the window's frames as raw RGBA, 60 a
 * second, and PATH.wav the sounds at the moments they were played. PATH
 * may be a pipe, so a video encoder can read it meanwhile. */

bool record_open(const char *path);
bool record_on(void);
void record_frame(void);              /* after the frame is drawn */
void record_sound(const Wave *wave);  /* starts with the next frame */
void record_close(void);

#endif
