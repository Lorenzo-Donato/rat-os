#ifndef RATOS_TRAIL_H
#define RATOS_TRAIL_H

#include "progress/brain.h"

/* The one path through the game: every mission of RatStudio and every
 * field of the Arena, in teaching order. An idea of C is met in a
 * mission and used against the world in the field that follows. The
 * trail suggests; nothing is locked. */

typedef enum { STAGE_MISSION, STAGE_FIELD } StageKind;

typedef struct {
    StageKind kind;
    int index;                     /* for mission_at or field_at */
    int act;
    const char *idea[LANG_COUNT];  /* what is new here, in a few words */
    const char *title[LANG_COUNT];
} Stage;

int trail_count(void);
Stage trail_at(int i);
/* The stage's text in the player's language. Use these instead of indexing
 * what trail_at returns: MSVC refuses an array inside a returned struct. */
const char *trail_title(int i);
const char *trail_idea(int i);

int trail_of(StageKind kind, int index);       /* its place, from 0 */

bool trail_done(const Brain *b, int i);
int trail_done_count(const Brain *b);
int trail_first_open(const Brain *b);          /* -1 when all are done */

#endif
