#ifndef RATOS_COACH_PARTS_H
#define RATOS_COACH_PARTS_H

#include "guide/coach.h"

typedef struct {
    CoachTask *items;
    int count;
} TaskList;

typedef struct {
    Finding *items;
    int count;
} FindingList;

/* The text comes from fmt. A full list keeps what it has. */
void coach_task(TaskList *l, Duty duty, bool done, const char *fmt, ...);

/* A new finding, blank but for what is said; NULL when the list is full. */
Finding *coach_found(FindingList *l, FoundKind kind, const char *fmt, ...);

/* Fills the rest of one. f may be NULL. */
void coach_explain(Finding *f, const char *effect, const char *how, const char *why);

#endif
