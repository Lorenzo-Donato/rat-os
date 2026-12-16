#ifndef RATOS_MISSION_H
#define RATOS_MISSION_H

#include "core/i18n.h"
#include "vm/vm.h"

/* A mission runs the player's code on many inputs and compares what it
 * prints with what the reference computes. Any correct strategy passes;
 * a wrong one gets the first input where it fails, as a counterexample.
 * The inputs reach the program through ler(), one value per call. */

typedef enum {
    CONCEPT_VARIABLES,
    CONCEPT_CONDITIONS,
    CONCEPT_LOOPS,
    CONCEPT_FUNCTIONS,
    CONCEPT_ARRAYS,
    CONCEPT_POINTERS,
    CONCEPT_HEAP,
    CONCEPT_COUNT
} Concept;

#define MISSION_INPUTS 24
#define MISSION_CASES 24

typedef struct {
    int32_t v[MISSION_INPUTS];
    int count;
} MissionInput;

typedef struct {
    const char *id;        /* names the save file; never changes */
    int act;
    Concept concept;
    const char *title[LANG_COUNT];
    const char *brief[LANG_COUNT];
    const char *hint[LANG_COUNT];  /* shown after a few failures */
    const char *starter;   /* the code the player begins with */
    const char *function;  /* the function asked for, or NULL for a program */
    const VmFile *files;   /* compiled with the player's file */
    int file_count;
    /* Fills case i, small and telling first. NULL: one case, no inputs. */
    void (*make)(int i, uint32_t *rng, MissionInput *in);
    void (*expect)(const MissionInput *in, char *out, size_t size);
    const char *must_use;  /* only when the concept itself is the goal */
    const char *forbidden; /* the answer typed into a string */
    int par;               /* RatVM steps of a good program, per case */
} Mission;

typedef enum {
    MISSION_PASSED,
    MISSION_VM_ERROR,       /* did not compile, or stopped while running */
    MISSION_MISSING_CONCEPT,
    MISSION_HARDCODED,
    MISSION_WRONG_OUTPUT,
    MISSION_LEAKED,
} MissionStatus;

typedef struct {
    MissionStatus status;
    VmResult vm;            /* the failing run, or the first one */
    MissionInput input;     /* what that run read */
    int cases;              /* inputs tried */
    int steps;              /* average per case, when passed */
    char feedback[640];     /* in the player's language */
} MissionReport;

void mission_check(const Mission *m, const char *source, MissionReport *rep);

/* Only compiles, for the editor to mark mistakes while the player types.
 * Returns false, with the error in diag, if the player's file has one. */
bool mission_compiles(const Mission *m, const char *source, VmDiag *diag);

/* "limita(3, 5, 9)" or "3, 5, 9"; "" without inputs. */
void mission_input_text(const Mission *m, const MissionInput *in, char *out, size_t size);

/* The campaign, in order. */
int mission_count(void);
const Mission *mission_at(int i);
int mission_find(const char *id);     /* index or -1 */

/* Where the player's code for a mission is saved: "missao-racao.c". */
void mission_file_name(int mission, char *out, size_t size);

#endif
