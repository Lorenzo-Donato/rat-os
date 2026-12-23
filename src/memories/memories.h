#ifndef RATOS_MEMORIES_H
#define RATOS_MEMORIES_H

#include "core/mission.h"

/* Rat Memories: a module apart from the campaign, about managing memory
 * in C. Its chapters keep the numbers of the whole plan (docs/MEMORIAS.md),
 * of which this version has the ones below. Nothing in it is locked. */

typedef enum {
    MEM_LEARN,     /* a commented example to run and walk through */
    MEM_PREDICT,   /* say what happens before running it */
    MEM_REPAIR,    /* a program with a memory mistake */
    MEM_BUILD,     /* write it from the brief */
    MEM_OPTIMIZE,  /* a right program to make cheaper, by what the VM measured */
    MEM_MODE_COUNT
} MemoryMode;

/* What a MEM_PREDICT asks. The answer is never written down: it is what
 * the RatVM says when it runs the program. */
typedef enum {
    ASK_NOTHING,
    ASK_OUTPUT,        /* what it prints */
    ASK_LINE,          /* the line where the machine stops it */
    ASK_PEAK_BYTES,    /* the most it had allocated at once */
    ASK_LEAKED_BYTES,  /* what it never freed */
} MemoryAsk;

typedef struct {
    MemoryMode mode;
    MemoryAsk ask;
    /* MEM_OPTIMIZE has one of these limits, and the other is 0. */
    int max_requests;             /* calls to malloc, calloc and realloc in one run */
    int max_steps;                /* RatVM steps of an average run */
    const char *why[LANG_COUNT];  /* after it is done: what was at stake, and when to choose otherwise */
    Mission mission;
} MemoryExercise;

typedef struct {
    int number;                      /* in the whole plan */
    const char *name;                /* the same in both languages */
    const char *topic[LANG_COUNT];
    const char *sector[LANG_COUNT];  /* the part of the archive it brings back */
    const char *const *theory;       /* a page for each language, in the handbook's markup */
    const MemoryExercise *exercises;
    int count;
} MemoryChapter;

#define MEMORIES_CHAPTERS 12
#define MEMORIES_EXERCISES 60
#define MEMORIES_PLANNED_CHAPTERS 16

const MemoryChapter *memories_chapter(int chapter);

/* Exercises count through the chapters, in order. */
const MemoryExercise *memories_at(int exercise);
int memories_find(const char *id);              /* index or -1 */
int memories_chapter_of(int exercise);
int memories_first(int chapter);                /* its first exercise */
const char *memories_starter(int exercise, Lang lang);

/* "04.03" */
void memories_label(int exercise, char *out, size_t size);

/* Where the player's text is kept: "mem_four.c". */
void memories_file_name(int exercise, char *out, size_t size);

#endif
