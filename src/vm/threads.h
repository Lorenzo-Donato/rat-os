#ifndef RATOS_VM_THREADS_H
#define RATOS_VM_THREADS_H

#include "vm/program.h"

/* Internal to the RatVM: the beginning of C17's <threads.h>.
 *
 * A thread runs when someone waits for it, from start to end. That is one
 * of the orders C allows, always the same one, so a program gives the same
 * answer every time. What could go wrong in the other orders is found
 * another way: every byte remembers who used it last, and two threads that
 * use the same one, with nothing (a create, a join or a mutex) putting one
 * before the other, are a data race. The program stops at the second use,
 * and is told about the first. */

typedef enum { THR_CREATE, THR_JOIN, THR_MTX_INIT, THR_MTX_LOCK, THR_MTX_UNLOCK, THR_MTX_DESTROY, THR_COUNT } ThreadCall;

int thr_find(const char *name);              /* a ThreadCall, or -1 */
int thr_argc(int call);
const char *thr_name(int call);

void thr_reset(void);
int32_t thr_call(const Node *n);             /* an N_THREAD */
void thr_finish(void);                       /* main returned: every thread was waited for */
int thr_created(void);

/* --- who used each byte --- */

typedef enum { AREA_STACK, AREA_HEAP, AREA_GLOBALS } ThreadArea;

extern bool thr_watching;                    /* a thread exists: uses are recorded */
void thr_use(ThreadArea area, int byte, int bytes, bool writes, const char *name, const Node *at);
void thr_forget(ThreadArea area, int cell, int cells); /* a new object lives there */

#endif
