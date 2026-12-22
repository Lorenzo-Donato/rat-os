#ifndef RATOS_TUTORIAL_H
#define RATOS_TUTORIAL_H

#include <stdbool.h>

#include "core/i18n.h"

/* R-07's tour: the essentials of RatStudio and of the Arena, in a few
 * minutes. It is a mode of its own, entered from the title screen: no
 * save is open, so nothing done in it counts for the campaign, and
 * leaving it goes back to the title.
 *
 * Each step asks for one thing and waits until the player really does
 * it; the scenes report what happened with tutorial_event. When it goes
 * wrong, R-07 reacts to what went wrong. */

typedef enum {
    TE_CONTINUE,       /* ENTER on a step that only talks */
    TE_RUN,
    TE_PASS,
    TE_FAIL_SYNTAX,    /* the mission did not pass, and why */
    TE_FAIL_OUTPUT,
    TE_FAIL_FORMAT,
    TE_FAIL_OTHER,
    TE_EXPLAIN,
    TE_MEMORY,
    TE_STEP,
    TE_COMPLETE,
    TE_ENTER_ARENA,
    TE_BY_HAND,        /* drove a rat with the arrows */
    TE_WS_CODE,
    TE_REFUSED,        /* the rules refused what the program asked */
    TE_BUILD_FAIL,
    TE_FIELD_WON,
    TE_FIELD_LOST,
    TE_HANDBOOK,
    TE_TERM_HELP,      /* typed ajuda/help in the terminal */
    TE_TERM_TAB,       /* used Tab completion in the terminal */
    TE_TERM_CMD,       /* ran a file or radio command in the terminal */
    TE_ARENA_PICKER,   /* opened P (independent practice picker) */
    TE_WS_DIAG,        /* switched to F3 Diagnostics in the Arena */
    TE_WS_DOCS,        /* switched to F4 API Docs in the Arena */
    TE_STORY_SELECT,   /* navigated chapters in Story Mode */
    TE_BREAKPOINT,     /* toggled a breakpoint with Ctrl+B in RatStudio */
    TE_NEVER,
} TutorialEvent;

typedef enum { AT_ANY, AT_STUDIO, AT_ARENA, AT_DESK, AT_STORY } TutorialPlace;

typedef enum {
    TRACK_CLASSIC,     /* classic 13-step RatStudio + Arena tour */
    TRACK_TERMINAL,    /* hands-on RatOS & Terminal tour on the Desk */
    TRACK_ARENA,       /* hands-on Arena & training loop tour */
    TRACK_STORY,       /* hands-on Story Mode tour */
    TRACK_VISION,      /* hands-on RatVision, Stack & Memory Visualizer tour */
    TRACK_COUNT,
} TutorialTrack;

/* What R-07 says when something else happens. */
typedef struct {
    TutorialEvent when;
    const char *text[LANG_COUNT];
} Reaction;

#define TUTORIAL_REACTIONS 4

typedef struct {
    TutorialPlace place;
    TutorialEvent done;
    const char *text[LANG_COUNT];
    const char *ask[LANG_COUNT];     /* what to do, in one line */
    Reaction reactions[TUTORIAL_REACTIONS];
    int reaction_count;
} TutorialStep;

typedef struct {
    bool on;
    TutorialTrack track;
    bool keep_save;  /* true for contextual tours launched inside a game */
    int step;
    int scroll;      /* first visible line of this speech */
    int reaction;    /* 0: the step's own text; otherwise 1 + its index */
    bool folded;     /* the box is one line, out of the way */
    bool leaving;    /* asking whether to leave */
} Tutorial;

void tutorial_start(Tutorial *t, int step);
void tutorial_start_track(Tutorial *t, TutorialTrack track, int step, bool keep_save);
int tutorial_count(void);
int tutorial_track_count(TutorialTrack track);
const TutorialStep *tutorial_step(const Tutorial *t); /* NULL when off */
const char *tutorial_text(const Tutorial *t, Lang lang); /* what R-07 says now */

/* Returns true if the step or what R-07 says changed. After the last
 * step the tour is off. */
bool tutorial_event(Tutorial *t, TutorialEvent e);

/* Where R-07's box goes on the screen: away from what the step
 * talks about. The text has w - 11 columns and h - 3 rows. */
typedef struct {
    int x, y, w, h;
} TutorialBox;
TutorialBox tutorial_box(const Tutorial *t, TutorialPlace where, int cols, int rows);

/* The first row a scene may not use: where the box starts while the tour
 * lasts, otherwise bottom. Keeps the line being typed in sight. */
int tutorial_floor(const Tutorial *t, TutorialPlace where, int bottom);

/* A step that only talks: the game waits for ENTER. */
bool tutorial_waits(const Tutorial *t);

#endif
