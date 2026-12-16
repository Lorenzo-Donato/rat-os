#ifndef RATOS_PROJECT_H
#define RATOS_PROJECT_H

#include <stdbool.h>

#include "core/worktree.h"

/* The Arena's project, shared by the shell on the desk (ls, cd, cat...)
 * and the Arena's Worktree. Loaded on first use from the data folder
 * (arena.wt of the open save, or its .bak if damaged); a new player gets the starter. */

typedef struct {
    Worktree wt;
    char path[512];     /* empty when nothing is saved (--no-save) */
    bool loaded;
    bool from_backup;   /* the main file was damaged; the .bak was used */
} Project;

/* From the open save; in memory when there is none. */
Project *project_arena(void);

/* Drops it without saving: another save is about to be opened. */
void project_forget(void);

/* Saves if the project has a path. Returns false on I/O failure. */
bool project_save(Project *p);

#endif
