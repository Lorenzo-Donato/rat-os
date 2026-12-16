#ifndef RATOS_TUTORIAL_H
#define RATOS_TUTORIAL_H

#include <stdbool.h>

#include "core/i18n.h"

/* R-07's tour. Each step asks for one thing and waits until the player
 * really does it in the game; the scenes report what happened with
 * tutorial_event. Nothing is locked: the player may ignore the tour,
 * wander off and come back. */

typedef enum {
    TE_CONTINUE,       /* ENTER on a step that only talks */
    TE_CMD_HELP,
    TE_CMD_CD,
    TE_CMD_LS,
    TE_ENTER_STUDIO,
    TE_ENTER_ARENA,
    TE_RUN,
    TE_PASS,
    TE_FAIL,
    TE_MEMORY,
    TE_STEP,
    TE_OPEN_MISSION,
    TE_COMPLETE,
    TE_MOVE_LINE,
    TE_CAMPAIGN,
    TE_BY_HAND,        /* drove a rat with the arrows */
    TE_WS_CODE,
    TE_FIELD_WON,
    TE_FIELD_LOST,
    TE_HANDBOOK,
    TE_NEVER,          /* for steps without an oops */
} TutorialEvent;

typedef enum { AT_ANY, AT_DESK, AT_STUDIO, AT_ARENA } TutorialPlace;

typedef struct {
    TutorialPlace place;
    TutorialEvent done;
    TutorialEvent oops;              /* shows the oops text instead */
    const char *text[LANG_COUNT];
    const char *ask[LANG_COUNT];     /* what to do, in one line */
    const char *oops_text[LANG_COUNT];
} TutorialStep;

typedef struct {
    int step;                        /* tutorial_count() or more: over */
    bool oops;
} Tutorial;

int tutorial_count(void);
const TutorialStep *tutorial_step(const Tutorial *t); /* NULL when over */

/* Returns true if the step changed or its oops appeared. */
bool tutorial_event(Tutorial *t, TutorialEvent e);

/* Where R-07's box goes on the 100 x 30 screen: away from what the step
 * talks about. The text has w - 11 columns and h - 3 rows. */
typedef struct {
    int x, y, w, h;
} TutorialBox;
TutorialBox tutorial_box(TutorialPlace where);

/* The first row a scene may not use: where the box starts while the tour
 * lasts, otherwise bottom. Keeps the line being typed in sight. */
int tutorial_floor(const Tutorial *t, TutorialPlace where, int bottom);

/* A step that only talks: the game waits for ENTER. */
bool tutorial_waits(const Tutorial *t);

#endif
