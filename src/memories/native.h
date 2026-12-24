#ifndef RATOS_MEMORIES_NATIVE_H
#define RATOS_MEMORIES_NATIVE_H

#include <stdbool.h>

#include "core/process.h"
#include "memories/native_names.h"

/* The native laboratory: real allocators at work on this computer. The game
 * starts memlab, a program of its own beside it, once for each allocator,
 * and reads what it measured. memlab only knows the loads named in
 * native_names.h: nothing the player writes ever reaches it. */

typedef enum {
    NATIVE_IDLE,     /* not run yet */
    NATIVE_WAITING,
    NATIVE_RUNNING,
    NATIVE_DONE,
    NATIVE_UNFIT,    /* this allocator cannot serve this load */
    NATIVE_MISSING,  /* this build has no such allocator */
    NATIVE_FAILED,
} NativeState;

typedef struct {
    NativeState state;
    char version[24];
    double ns;                  /* of a request and its return, a middling round */
    long long live;             /* bytes asked for and in use, at most */
    long long peak, after;      /* memory taken from the system: at most, and at the end */
    int size[NATIVE_SIZES];     /* what each of the sizes asked for really gets */
} NativeResult;

typedef struct {
    char program[600];
    NativeResult result[NATIVE_LOADS][NATIVE_ALLOCATORS];
    bool running;
    int load, allocator;        /* what is running */
    Process process;
} NativeLab;

bool native_fits(int load, int allocator);

/* Reads what memlab printed. False if it is cut or is not its text. */
bool native_read(const char *text, NativeResult *out);

/* folder ends with its separator. */
void native_open(NativeLab *lab, const char *folder);
void native_start(NativeLab *lab, int load);  /* all the allocators, one after the other */
void native_step(NativeLab *lab);             /* once a frame; it never waits */
void native_stop(NativeLab *lab);

#endif
