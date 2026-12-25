#ifndef RATOS_RUN_FILES_H
#define RATOS_RUN_FILES_H

#include "arena/run_code.h"
#include "core/i18n.h"

/* What a run does to the files of the player's project. A module's file
 * comes with the module, the task's file with the round, and they leave
 * when the run or the round does. Nothing the player wrote is thrown
 * away: it goes to a folder the build does not read, and comes back when
 * the same module, or the very same task, does. */

#define RUN_SHELF "guardados"

typedef struct {
    char opened[2][WT_PATH_BYTES]; /* files that just came: the task's and a module's; "" if none */
    bool returned;                 /* the module's came back from the shelf, as it was left */
    char shelved[WT_PATH_BYTES];   /* a file of the player's own that had words of a module */
} RunFiles;

/* Makes the project match the state of the run: files of modules the
 * colony has not are shelved, those it has are there, and so is the task
 * of the round. Doing it again changes nothing. False if the project has
 * no room for them. */
bool run_files_sync(Worktree *wt, const Arena *a, CodeHelp help, RunFiles *out);

/* At the start of a run the colony has no module: what uses their words
 * would not build, so it is shelved and, if it came with the project,
 * given back as it was at first. */
void run_files_unlock(Worktree *wt, const Arena *a, RunFiles *out);

/* A file of the run as it comes to the player now, in that language. False
 * if the run gives no such file. */
bool run_file_given(const Arena *a, CodeHelp help, const char *file, Lang lang, char *out, size_t size);

#endif
