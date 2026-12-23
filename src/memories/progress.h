#ifndef RATOS_MEMORIES_PROGRESS_H
#define RATOS_MEMORIES_PROGRESS_H

#include <stdbool.h>

#include "memories/memories.h"

/* What the player did in Rat Memories, kept in the open save as
 * memorias.dat: a sealed record with its version, like the Catalog's. */

#define MEMORIES_FORMAT 1

typedef struct {
    bool done;
    int best;       /* the lowest memories_cost of a program that passed; -1 until one does */
} MemoryEntry;

typedef struct {
    MemoryEntry entry[MEMORIES_EXERCISES];
    int last;           /* the exercise open last */
    bool incompatible;  /* written by a newer game: shown if possible, never overwritten */
    bool write_failed;
} MemoryProgress;

MemoryProgress *memories_progress(void);
bool memories_save(void);
void memories_forget(void);

/* Records an exercise done, and writes it. True the first time. */
bool memories_record(int exercise, const MissionReport *rep);

int memories_done_in(const MemoryProgress *p, int chapter);
int memories_done(const MemoryProgress *p);

/* The first exercise not done, from the one after this; -1 when all are. */
int memories_next(const MemoryProgress *p, int after);

#endif
