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

/* The text comes from fmt. A full list keeps what it has, and gives NULL. */
CoachTask *coach_task(TaskList *l, Duty duty, bool done, const char *fmt, ...);

/* The reason and the way to check. t may be NULL. */
void coach_reason(CoachTask *t, StrId why, StrId check);

/* What to do about it, and how it stands. t may be NULL. */
void coach_say(CoachTask *t, StrId how, StrId seen);

/* "bot.c, line 7: move(WEST);"; without a file, only the line. */
void coach_where(CoachTask *t, const char *file, int line, const char *code);

/* The place to write, and the mistake the compiler sees in the text now:
 * the two first tasks of whoever writes code. written: nothing is left
 * to write there, however the text looks. */
void coach_todo(TaskList *l, const LiveCode *live, const char *file, bool written);
/* What is written there and did not run yet, all or in part. */
void coach_tried(TaskList *l, const LiveCode *live, const char *file);
void coach_mistake(TaskList *l, const LiveCode *live, const char *file);

/* How the match stands, for a task not done yet: where the rat is and what
 * it has to reach, or what the defeat came from; in a battle, the score. */
void coach_match_seen(const MatchCase *c, CoachTask *t);
void coach_match_unplayed(const Arena *a, CoachTask *t); /* and that no turn has run */
void coach_battle_score(const Arena *a, char *out, size_t size);
void coach_battle_seen(const Arena *a, CoachTask *t);

/* A new finding, blank but for what is said; NULL when the list is full. */
Finding *coach_found(FindingList *l, FoundKind kind, const char *fmt, ...);

/* Fills the rest of one. f may be NULL. */
void coach_explain(Finding *f, const char *effect, const char *how, const char *why);

#endif
