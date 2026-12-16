#ifndef RATOS_MISSION_H
#define RATOS_MISSION_H

#include "vm/vm.h"

/* A mission asks for an exact output, and checks how it was reached:
 * the code must use a concept (must_use) and must not type the answer
 * into a string (forbidden). Output alone is not enough. */

typedef struct {
    const char *id;
    const char *title;
    const char *brief;
    const char *starter;     /* the code the player begins with */
    const char *expected;    /* exact output of a correct program */
    const char *must_use;    /* a fragment the source must contain */
    const char *forbidden;   /* a fragment the source must not contain */
} Mission;

typedef enum {
    MISSION_PASSED,
    MISSION_VM_ERROR,
    MISSION_MISSING_CONCEPT,
    MISSION_HARDCODED,
    MISSION_WRONG_OUTPUT,
} MissionStatus;

typedef struct {
    MissionStatus status;
    VmResult vm;
    char feedback[400];   /* what the operator reads, in Portuguese */
} MissionReport;

extern const Mission mission_acordar;

void mission_check(const Mission *m, const char *source, MissionReport *rep);

#endif
