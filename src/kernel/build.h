#ifndef RATOS_KERNEL_BUILD_H
#define RATOS_KERNEL_BUILD_H

#include <stdbool.h>

#include "kernel/files.h"
#include "kernel/parts.h"

/* Puts the player's parts and the ready ones in a folder that a real
 * toolchain compiles and QEMU starts. The game writes the folder and stops
 * there: compiling it is the player's own step, outside the game. */

typedef enum {
    KERNEL_NO_SAVE,     /* nothing is saved in this game, so there is no folder */
    KERNEL_PARTS_OPEN,  /* one of the first parts is not ready: see parts */
    KERNEL_CLASH,       /* the parts do not go together: see diag */
    KERNEL_NOT_WRITTEN, /* the disk refused */
    KERNEL_WRITTEN,
} KernelBuildState;

typedef struct {
    KernelBuildState state;
    KernelPartState parts[KERNEL_PARTS];
    int missing;                       /* parts not ready; the kernel starts without them */
    VmDiag diag;
    char folder[700];
    int kept;                          /* files the player changed there, left alone */
    char kept_name[KERNEL_NAME_BYTES]; /* the first of them */
} KernelBuild;

/* Writes into folder, which is made if missing. The player's parts replace
 * the ones there (the old ones stay as .bak), and a NULL one is left as
 * it is. Before writing, checks the effective set of parts: the new sources
 * and the files already in folder that a NULL leaves behind. If they do not
 * link, writes nothing and ends in KERNEL_CLASH with diag filled. A ready
 * file the player changed belongs to the player now; one that is as the game
 * wrote it is brought up to date. Fills state, kept and folder. */
void kernel_write(const char *folder, const char *const sources[KERNEL_PARTS], Lang lang, KernelBuild *out);

/* All of it, from the missions of the open save. */
void kernel_build(Lang lang, KernelBuild *out);

#endif
