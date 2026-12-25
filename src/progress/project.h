#ifndef RATOS_PROJECT_H
#define RATOS_PROJECT_H

#include <stdbool.h>

#include "core/history.h"
#include "core/worktree.h"

/* The Arena's project, shared by the shell on the desk (ls, cd, cat...)
 * and the Arena's Worktree. Loaded on first use from the data folder
 * (of the open save, or its .bak if damaged). Each field of the Arena
 * has its own; the one open is progress()->field. */

typedef struct {
    Worktree wt;
    char path[512];     /* empty when nothing is saved (--no-save) */
    bool loaded;
    Versions history;    /* see project_history */
    bool history_loaded;
    bool from_backup;   /* the main file was damaged; the .bak was used */
    bool lost;          /* both were damaged: kept aside as .bad, and started over */
} Project;

/* From the open save; in memory when there is none. */
Project *project_arena(void);

/* Drops it without saving: another save or field is about to be opened. */
void project_forget(void);

/* Saves if the project has a path. Returns false on I/O failure. */
bool project_save(Project *p);

/* Restore a campaign project. Returns the recovery version, 0 if unchanged, -1 on error. */
int project_restart_field(Project *p, int field);

/* A file as the field, chapter or battle gave it. False if it gave none
 * by that name: the file is the player's. */
bool project_given(int field, const char *path, char *out, size_t size);

/* Puts one file back to that text, keeping the others and the previous
 * version. Returns like project_restart_field. */
int project_put_back(Project *p, const char *path, const char *starter);

/* Its versions, read from beside it on first use. */
Versions *project_history(Project *p);
bool project_save_history(Project *p);

#endif
