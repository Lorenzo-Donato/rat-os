#ifndef RATOS_ACTIVITY_H
#define RATOS_ACTIVITY_H

#include <stdbool.h>

/* Something the player can do in any module, asked the same questions:
 * was it tried, was it done, was it done well. The answers come from the
 * progress each module already keeps; nothing is recorded here. */

typedef enum {
    ACTIVITY_MISSION,   /* like mission_at */
    ACTIVITY_FIELD,     /* like field_at */
    ACTIVITY_CHAPTER,   /* of the story, like story_at */
    ACTIVITY_PROBLEM,   /* of the catalog, like catalog_at */
    ACTIVITY_EXERCISE,  /* of Rat Memories, like memories_at */
    ACTIVITY_KINDS
} ActivityKind;

typedef struct {
    ActivityKind kind;
    int index;
} Activity;

int activity_count(ActivityKind kind);
int activity_find(ActivityKind kind, const char *id);  /* index or -1 */
const char *activity_id(Activity a);

bool activity_tried(Activity a);
bool activity_done(Activity a);

/* Done, and without the many failures that would leave a doubt. */
bool activity_solid(Activity a);

#endif
