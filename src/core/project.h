#ifndef RATOS_PROJECT_H
#define RATOS_PROJECT_H

#include <stdbool.h>

#include "core/worktree.h"

/* The Arena's project, shared by the shell on the desk (ls, cd, cat...)
 * and the Arena's Worktree. Loaded on first use from the data folder
 * (arena.wt, or its .bak if damaged); a new player gets the starter. */

typedef struct {
    Worktree wt;
    char path[512];     /* empty when nothing is saved (--no-save) */
    bool loaded;
    bool from_backup;   /* the main file was damaged; the .bak was used */
} Project;

/* persist=false keeps everything in memory, for tests and smoke runs. */
Project *project_arena(bool persist);

/* Saves if the project has a path. Returns false on I/O failure. */
bool project_save(Project *p);

#endif
