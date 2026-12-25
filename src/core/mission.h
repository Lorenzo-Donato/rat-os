#ifndef RATOS_MISSION_H
#define RATOS_MISSION_H

#include "core/diff.h"
#include "core/i18n.h"
#include "vm/vm.h"

/* A mission runs the player's code on many inputs and compares what it
 * prints with what the reference computes. Any correct strategy passes;
 * a wrong one gets the first input where it fails, as a counterexample.
 * The inputs reach the program through ler(), one value per call.
 *
 * A technique is asked for only when it is what the mission teaches, and
 * it is looked up in the compiled program, never in the text. How fast
 * the program is never fails it: that only changes what the farm yields. */

typedef enum {
    CONCEPT_VARIABLES,
    CONCEPT_CONDITIONS,
    CONCEPT_LOOPS,
    CONCEPT_FUNCTIONS,
    CONCEPT_ARRAYS,
    CONCEPT_POINTERS,
    CONCEPT_HEAP,
    CONCEPT_STRUCTURES,
    CONCEPT_ALGORITHMS,
    CONCEPT_THREADS,
    CONCEPT_BITS,
    CONCEPT_CALLBACKS,
    CONCEPT_DATA,
    CONCEPT_COUNT
} Concept;

#define MISSION_INPUTS 24
#define MISSION_CASES 24        /* the same for every program: steps are compared on these */
#define MISSION_EXTRA_CASES 24  /* drawn from the program's own text */

/* What the code must do besides printing the right answer. */
typedef enum {
    NEED_NOTHING,
    NEED_SHOWN_VARIABLE,  /* printf shows a variable, not a typed result */
    NEED_HEADER,          /* includes the mission's header */
    NEED_HEAP,            /* asks malloc or calloc for memory */
    NEED_GROWTH,          /* asks for memory more than once, as the data arrives */
    NEED_THREAD,          /* gives work to a thread */
    NEED_THREADS,         /* to two of them, at least */
    NEED_BITS,            /* works on bits: & | ^ ~ << >> */
    NEED_CALLBACK,        /* calls through a pointer to a function */
    NEED_NO_PUN,          /* reads no value through the address of another type */
    NEED_FREESTANDING,    /* uses nothing that needs a system underneath */
} MissionNeed;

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
    const char *starter;   /* Portuguese starter code (default) */
    const char *starter_en; /* English starter code (variables + comments); NULL falls back to starter */
    const char *function;  /* the function asked for, or NULL for a program */
    const VmFile *files;   /* compiled with the player's file */
    int file_count;
    /* Fills case i, small and telling first. NULL: one case, no inputs. */
    void (*make)(int i, uint32_t *rng, MissionInput *in);
    void (*expect)(const MissionInput *in, char *out, size_t size);
    /* When more than one answer is right: true if got, which is not what
     * expect wrote, is another of them. NULL: there is only one. */
    bool (*accepts)(const MissionInput *in, const char *got);
    MissionNeed need;
    int empty_case;        /* one-based fixed input with zero items, or 0 if not applicable */
    bool drawing;          /* the spaces of the output are part of the answer */
    bool shows_exit;       /* what main returned is a last line of the output, as a terminal would show */
    int par;               /* RatVM steps of a good program, per case */
} Mission;

typedef enum {
    MISSION_PASSED,
    MISSION_VM_ERROR,       /* did not compile, or stopped while running */
    MISSION_MISSING_CONCEPT, /* right answer, without what the mission trains */
    MISSION_WRONG_OUTPUT,
    MISSION_FORMAT,         /* right numbers, written another way */
    MISSION_LEAKED,
} MissionStatus;

struct Slip; /* core/teaching.h */

typedef struct {
    MissionStatus status;
    VmResult vm;            /* the failing run, or the first one */
    MissionInput input;     /* what that run read */
    int cases;              /* inputs tried */
    int correct_outputs;    /* before leak and technique checks, excluding the trace replay */
    bool demonstrated;      /* evidence of the requested technique, even on a failed case */
    int steps;              /* average per case, when passed */
    int peak_heap_bytes;    /* maximum over the cases actually run */
    int heap_requests;      /* the most in one case: malloc, calloc and realloc calls */
    int planned;            /* how many inputs there were to try */
    uint32_t shape;         /* of the player's program (VmFacts); 0 is unknown */
    VmFacts facts;          /* what that program is made of, if it compiled */
    OutputDiff diff;        /* with WRONG_OUTPUT and FORMAT */
    const struct Slip *slip; /* the usual mistake it makes, or NULL */
    char feedback[640];     /* in the player's language */
} MissionReport;

/* What kind of mistake a report is about, for the player and RatBrain. */
typedef enum {
    MISTAKE_NONE,
    MISTAKE_SYNTAX,
    MISTAKE_LOGIC,
    MISTAKE_FORMAT,
    MISTAKE_MEMORY,
    MISTAKE_ENDLESS,    /* ran out of steps */
    MISTAKE_RUNTIME,    /* stopped midway for another reason */
    MISTAKE_GOAL,       /* missing concept */
} Mistake;
Mistake mission_mistake(const MissionReport *rep);

/* What the memory fault that ended the run means, or NULL. */
const char *mission_fault_lesson(const MissionReport *rep);

/* How a variable of the player's that ends up in the output got there:
 * "soma: 0 → 3 → 8 → 9". False if no variable tells such a story. */
bool mission_story(const MissionReport *rep, char *out, size_t size);

/* Compares two outputs the way this mission does. */
void mission_diff(const Mission *m, const char *want, const char *got, OutputDiff *out);

/* The line of a mission with shows_exit. */
#define MISSION_EXIT_LINE "[saida: %d]\n"

void mission_check(const Mission *m, const char *source, MissionReport *rep);

/* Only compiles, for the editor to mark mistakes while the player types.
 * Returns false, with the error in diag, if the player's file has one. */
bool mission_compiles(const Mission *m, const char *source, VmDiag *diag);

/* The same, with what the player's file is made of. The facts are blank if
 * the program did not compile, even when the mistake is not in that file. */
bool mission_look(const Mission *m, const char *source, VmDiag *diag, VmFacts *facts);

/* True if the text alone already shows the technique the mission trains;
 * some only a run can tell, and then it is false. */
bool mission_shows_need(const Mission *m, const VmFacts *facts);

/* Case i of those everybody gets: what goes in and what should come out. */
void mission_example(const Mission *m, int i, MissionInput *in, char *out, size_t size);

/* "limita(3, 5, 9)" or "3, 5, 9"; "" without inputs. */
void mission_input_text(const Mission *m, const MissionInput *in, char *out, size_t size);

/* The campaign, in order. */
int mission_count(void);
const Mission *mission_at(int i);
int mission_find(const char *id);     /* index or -1 */
const char *mission_starter(const Mission *m, Lang lang);

/* Where the player's code for a mission is saved: "missao-racao.c". */
void mission_file_name(int mission, char *out, size_t size);

#endif
