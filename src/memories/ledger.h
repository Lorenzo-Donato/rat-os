#ifndef RATOS_MEMORIES_LEDGER_H
#define RATOS_MEMORIES_LEDGER_H

#include "vm/vm.h"

/* What a run did to the heap, in order: read from its trace, for the
 * debugger to list. */

typedef struct {
    int step;        /* in the trace: the last snapshot before the change */
    int line, file;  /* the line that made it */
    int bytes;       /* more (> 0) or fewer (< 0) than before */
    int blocks;      /* the same */
    int after;       /* bytes allocated from there on */
} HeapEvent;

#define LEDGER_MAX 64

/* Returns how many, at most max. A realloc is one event. Between samples
 * of a long trace, several changes may show as one. */
int heap_ledger(const VmResult *vm, HeapEvent *out, int max);

/* The event the player is at or has just passed, on this step; -1 before
 * the first. */
int heap_ledger_at(const HeapEvent *events, int count, int step);

/* The step where the next change shows (dir > 0), or the one before
 * (dir < 0); from itself when there is none. */
int heap_ledger_jump(const HeapEvent *events, int count, int step, int dir);

#endif
