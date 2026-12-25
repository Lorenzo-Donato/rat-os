#ifndef RATOS_MENTOR_VIEW_H
#define RATOS_MENTOR_VIEW_H

#include "app/app.h"
#include "guide/coach.h"
#include "guide/ladder.h"

/* R-07 beside any activity (F12): what is left to do, the five hints, the
 * reasons behind the code and what the last run shows. While it is open
 * the scene below waits, and nothing of the player's changes. */

typedef enum { MENTOR_TASKS, MENTOR_HINT, MENTOR_WHY, MENTOR_FOUND, MENTOR_TABS } MentorTab;

#define MENTOR_SUBJECTS 3
#define MENTOR_CODE 16384

/* What a scene says about the activity on it. The rest is the same for
 * every module. */
typedef struct {
    char title[120];
    Subject subjects[MENTOR_SUBJECTS]; /* of the hints; the activity is the first */
    char names[MENTOR_SUBJECTS][80];
    int subject_count;                 /* 0: no activity is open */
    char code[MENTOR_CODE];            /* the player's text now, only to be read */
    CoachTask tasks[COACH_TASKS];
    int task_count;
    Finding found[COACH_FINDINGS];
    int found_count;
    bool ran;                          /* there was something to look at */
} MentorBrief;

/* Each scene that has activities fills one, which comes empty. */
void studio_brief(MentorBrief *b);
void arena_brief(MentorBrief *b);
void memories_brief(MentorBrief *b);
void drill_brief(MentorBrief *b);

void mentor_add_subject(MentorBrief *b, Subject s, const char *name);

void mentor_open(App *app, MentorTab tab);
bool mentor_is_open(void);
void mentor_input(App *app);
void mentor_draw(App *app);

/* The page of the handbook for what is on the screen, or NULL. */
const char *mentor_page(const App *app);

/* One hint more of an activity, in the scene's own panel: the same steps
 * as here, and remembered by both. After the last, none. */
HintLevel mentor_more(Subject s, HintLevel shown);

#endif
