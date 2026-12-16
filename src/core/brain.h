#ifndef RATOS_BRAIN_H
#define RATOS_BRAIN_H

#include "core/mission.h"

/* RatBrain: remembers every attempt at the campaign and answers what the
 * player knows, what to do next and which mistake keeps coming back. It
 * suggests; it never locks a mission. */

typedef enum { HABIT_SYNTAX, HABIT_OUTPUT, HABIT_LOOP, HABIT_MEMORY, HABIT_RUNTIME, HABIT_COUNT } Habit;

#define BRAIN_MISSIONS 64

typedef struct {
    int passes;
    int failures;         /* all of them */
    int failures_before;  /* before the first pass */
    int failures_in_row;  /* since the last pass */
    int best_steps;       /* 0 before the first pass */
} MissionRecord;

typedef struct {
    MissionRecord missions[BRAIN_MISSIONS]; /* like mission_at */
    int habits[HABIT_COUNT];
    int last;             /* the mission open last */
} Brain;

void brain_record(Brain *b, int mission, const MissionReport *rep);

/* 0 to 100: how much of a concept's missions passed, and how easily. */
int brain_mastery(const Brain *b, Concept c);

typedef enum { ADVICE_NEXT, ADVICE_REVIEW, ADVICE_DONE } AdviceKind;

typedef struct {
    AdviceKind kind;
    int mission;  /* the one to go on with */
    int review;   /* ADVICE_REVIEW: the one to redo first */
} Advice;

/* After several failures in a row, suggests redoing the weakest earlier
 * concept before insisting. */
Advice brain_advice(const Brain *b);

bool brain_wants_hint(const Brain *b, int mission);

/* The most frequent mistake, or HABIT_COUNT if none repeats. */
Habit brain_habit(const Brain *b);

bool brain_save(const char *path, const Brain *b);
bool brain_load(const char *path, Brain *b);

#endif
