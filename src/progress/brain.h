#ifndef RATOS_BRAIN_H
#define RATOS_BRAIN_H

#include "core/mission.h"

/* RatBrain: remembers every attempt at the campaign and answers what the
 * player knows, what to do next and which mistake keeps coming back. It
 * suggests; it never locks a mission. Pressing F5 again on the same
 * program teaches it nothing: neither a pass nor a failure counts twice. */

typedef enum { HABIT_SYNTAX, HABIT_OUTPUT, HABIT_LOOP, HABIT_MEMORY, HABIT_RUNTIME, HABIT_FORMAT, HABIT_COUNT } Habit;

#define BRAIN_MISSIONS 128
#define BRAIN_FIELDS 32
#define BRAIN_SOLUTIONS 4

typedef struct {
    int passes;
    int failures;         /* all of them */
    int failures_before;  /* before the first pass */
    int failures_in_row;  /* since the last pass */
    int best_steps;       /* 0 before the first pass */
    int solutions;        /* passes with a program unlike the ones before it */
    uint32_t solved[BRAIN_SOLUTIONS]; /* the shapes of the latest of them */
    uint32_t failed;      /* the shape of the last attempt, if it failed */
} MissionRecord;

/* A field of the Arena, won by the player's program. */
typedef struct {
    int wins;
    int best_turns;       /* 0 before the first win */
} FieldRecord;

typedef struct {
    MissionRecord missions[BRAIN_MISSIONS]; /* like mission_at */
    int habits[HABIT_COUNT];
    int last;             /* the mission open last */
    FieldRecord fields[BRAIN_FIELDS];       /* like field_at */
    int field;            /* the field open last */
} Brain;

void brain_record(Brain *b, int mission, const MissionReport *rep);

void brain_record_win(Brain *b, int field, int turns);

/* 0 to 100: how much of a concept's missions passed, and how easily. */
int brain_mastery(const Brain *b, Concept c);

/* A mission passed without enough failures to be worth a review. */
bool brain_solid(const Brain *b, int mission);

typedef enum { ADVICE_NEXT, ADVICE_REVIEW, ADVICE_DONE } AdviceKind;

typedef struct {
    AdviceKind kind;
    int mission;  /* the one to go on with */
    int review;   /* ADVICE_REVIEW: the one to redo first */
} Advice;

/* After several failures in a row, suggests redoing the weakest earlier
 * concept before insisting. */
Advice brain_advice(const Brain *b);

/* Help grows with the failures in a row: first a question about the
 * mistake, then what is happening, then the mission's own hint. */
typedef enum { HELP_NONE, HELP_QUESTION, HELP_TELL, HELP_HINT } HelpLevel;
HelpLevel brain_help(const Brain *b, int mission);

/* The most frequent mistake, or HABIT_COUNT if none repeats. */
Habit brain_habit(const Brain *b);

bool brain_save(const char *path, const Brain *b);
bool brain_load(const char *path, Brain *b);
bool brain_load_from(const char *path, Brain *b, int *source);

#endif
