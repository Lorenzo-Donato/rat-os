#ifndef RATOS_TEACHING_H
#define RATOS_TEACHING_H

#include "core/i18n.h"
#include "core/mission.h"

/* What R-07 knows about each mission: the idea before the first run, the
 * usual slips, how to work out a counterexample, and why a solution
 * works.
 *
 * A slip is a way of thinking that gives a wrong answer ("the sum starts
 * at n"). It is written as a program would be: a function that computes
 * what that thinking prints. The player's program is compared with it on
 * every input, so the diagnosis depends on what the code does and never
 * on how it is spelled. */

typedef struct Slip {
    void (*output)(const MissionInput *in, char *out, size_t size);
    const char *ask[LANG_COUNT];   /* first: a question that points at it */
    const char *tell[LANG_COUNT];  /* later: what is happening, in words */
} Slip;

typedef struct {
    const char *id;                 /* of the mission */
    const char *lesson[LANG_COUNT]; /* the idea, and how to start */
    const char *why[LANG_COUNT];    /* why a solution works: the invariant */
    const char *other[LANG_COUNT];  /* a different way to get there */
    const Slip *slips;
    int slip_count;
    /* Works the answer out by hand for one input, in the player's language. */
    void (*explain)(const MissionInput *in, char *out, size_t size);
    bool loop;                      /* why talks about a loop */
} Teaching;

/* "ponteiros": what a concept is called. */
StrId concept_name(Concept c);

const Teaching *teaching_of(int mission);
const Teaching *teaching_for(const Mission *m);

/* Code-aware explanations after a pass: recognizes how the player solved
 * the mission (recursion vs loop, modulo vs subtraction vs brute force,
 * ternary, calloc, single ler(), etc.) so "why" matches their code and
 * "another way" always proposes an approach they did not already write. */
const char *teaching_why(const Teaching *t, const Mission *m, const MissionReport *rep, Lang lang);
const char *teaching_other(const Teaching *t, const Mission *m, const MissionReport *rep, Lang lang);

#endif
