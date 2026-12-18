#ifndef RATOS_FEEDBACK_H
#define RATOS_FEEDBACK_H

#include "arena/arena.h"

typedef enum { ABOUT_ALL, ABOUT_TROUBLE, ABOUT_FIGHT, ABOUT_HAUL, ABOUT_WORK, ABOUT_ROUND, ABOUT_TOLD, ABOUTS } About;

typedef enum { TONE_TEXT, TONE_DIM, TONE_WARM, TONE_FAULT } FeedbackTone;
typedef struct {
    About about;
    FeedbackTone tone;
    int own, other;
} FeedbackRule;

typedef struct {
    int built, repaired, reinforced, ruined;
    int turn, priority;
    ArenaEvent highlight;
} BattleFeedback;

void feedback_result(const Arena *a, char *out, size_t size);
FeedbackRule feedback_rule(EventKind kind);
bool feedback_visible(const Arena *a, const ArenaEvent *ev);
int feedback_priority(const Arena *a, const ArenaEvent *ev);
void feedback_record(BattleFeedback *f, const Arena *a, const ArenaEvent *ev);

#endif
