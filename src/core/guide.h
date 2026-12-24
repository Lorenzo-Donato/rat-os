#ifndef RATOS_GUIDE_H
#define RATOS_GUIDE_H

#include <stdbool.h>

#include "core/diagram.h"
#include "core/difficulty.h"
#include "core/i18n.h"
#include "core/tutorial.h"

/* R-07's Academy: interactive onboarding, familiarity check-in, beginner
 * foundations (programming language, programs, execution, text editor sandbox,
 * live Rat Whiteboard diagrams for types/arrays/matrices/pointers/heap/BFS,
 * honest RatVM vs GCC + trade-offs, RatVision/Stack), Arena training playbook,
 * Story Mode guide, and launchers for live tours. */

#define GUIDE_MODULES 10
#define GUIDE_MAX_CARDS 7
#define GUIDE_QUIZ_CHOICES 3
#define GUIDE_CHECKIN_QUESTIONS 3

typedef enum {
    GUIDE_MOD_PROGRAMMING = 0, /* What is a language, a program, and execution */
    GUIDE_MOD_EDITOR      = 1, /* Friendly Text Editor + Hands-On Editor Sandbox */
    GUIDE_MOD_MEMORY      = 2, /* Types, Arrays, Matrices, Pointers & Heap (Live Whiteboard) */
    GUIDE_MOD_RATOS_TERM  = 3, /* How to use RatOS & the Terminal */
    GUIDE_MOD_VISION      = 4, /* RatVision, Stack, Memory & Arena Monitor + Tour */
    GUIDE_MOD_HONESTY     = 5, /* Honest RatVM vs GCC & Trade-offs / Playstyles */
    GUIDE_MOD_CLASSIC     = 6, /* Classic 13-step RatStudio + Arena tour */
    GUIDE_MOD_ARENA       = 7, /* Arena & complete guide on how to train */
    GUIDE_MOD_STORY       = 8, /* Story Mode tutorial (Zero to BFS) */
    GUIDE_MOD_TIPS        = 9, /* Golden shortcuts, laptop keys & RAT-FM */
} GuideModuleId;

typedef struct {
    bool has_quiz;
    const char *question[LANG_COUNT];
    const char *choices[GUIDE_QUIZ_CHOICES][LANG_COUNT];
    int correct; /* 0..GUIDE_QUIZ_CHOICES-1 */
    const char *ok_reply[LANG_COUNT];
    const char *wrong_reply[LANG_COUNT];
} GuideQuiz;

typedef struct {
    const char *heading[LANG_COUNT];
    const char *diagram[LANG_COUNT]; /* optional static ASCII/box-drawing visual (NULL if none) */
    bool has_whiteboard;             /* true to render animated Rat Whiteboard diagram */
    DiagramId whiteboard;            /* which live DiagramId to draw when has_whiteboard is true */
    const char *body[LANG_COUNT];
    GuideQuiz quiz;
    bool launches_tour;      /* true on cards that offer a live interactive tour */
    bool launches_sandbox;   /* true on cards that open the hands-on editor sandbox */
    TutorialTrack tour;      /* which track to launch when launches_tour is true */
    const char *tour_cta[LANG_COUNT];
} GuideCard;

typedef struct {
    const char *id;
    const char *title[LANG_COUNT];
    const char *subtitle[LANG_COUNT];
    const char *summary[LANG_COUNT];
    const GuideCard *cards;
    int card_count;
} GuideModule;

typedef struct {
    int start_module;         /* best module to open first */
    unsigned recommended;     /* bitmask (1u << module_index) */
    Level suggested_level;    /* friendly difficulty suggestion */
    const char *badge[LANG_COUNT];
    const char *welcome[LANG_COUNT];
} GuideRecommendation;

typedef enum {
    GUIDE_ROUTE_TUTORIAL = 0,
    GUIDE_ROUTE_STUDIO,
    GUIDE_ROUTE_STORY,
    GUIDE_ROUTE_ARENA,
    GUIDE_ROUTE_CATALOG,
} GuideRoute;

typedef struct {
    GuideRoute route;
    int tutorial_module;      /* when route == GUIDE_ROUTE_TUTORIAL */
    const char *where[LANG_COUNT];
    const char *rationale[LANG_COUNT];
    const char *next_tip[LANG_COUNT];
} GuideStartPlan;

int guide_module_count(void);
const GuideModule *guide_module(int index);

/* Familiarity quiz questions (0: terminal, 1: text editor, 2: programming) and level labels. */
const char *guide_checkin_question(int q, Lang lang);
const char *guide_checkin_choice(int q, int level, Lang lang);
const char *guide_level_short(int q, int level, Lang lang);

/* Tailored path based on (term_level 0..2, editor_level 0..2, code_level 0..2). */
GuideRecommendation guide_recommend(int term_level, int editor_level, int code_level);

/* Intelligent starting-point & contextual next-step advisor combining
 * familiarity, chosen difficulty, and actual progress. */
GuideStartPlan guide_start_plan(int term_level, int editor_level, int code_level, Level diff,
                                int studio_done, int story_done, int catalog_done);

#endif
