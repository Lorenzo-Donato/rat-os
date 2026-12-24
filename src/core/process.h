#ifndef RATOS_PROCESS_H
#define RATOS_PROCESS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Another program of the game's, running beside it. Its standard output is
 * kept, as much as fits; it gets no input. Nothing here waits for it. */
typedef struct {
    bool started;
    intptr_t child, pipe;  /* what the system calls them */
    double since;
    int exit_code;         /* after it ended; -1 if it was stopped or crashed */
    char text[2048];
    size_t used;
} Process;

/* program is a path, and args, without it, ends in NULL. The arguments are
 * the game's own words: no spaces and no quotes. */
bool process_start(Process *p, const char *program, const char *const *args);
bool process_running(Process *p);         /* reads what it wrote; false once it ended */
double process_seconds(const Process *p); /* since it started, by the clock on the wall */
void process_stop(Process *p);            /* ends it, if it is still running */

#endif
