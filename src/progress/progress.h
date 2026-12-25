#ifndef RATOS_PROGRESS_H
#define RATOS_PROGRESS_H

#include "progress/brain.h"

/* The campaign's progress in the open save, shared by RatStudio, the
 * Arena and the desk. Loaded on first use; in memory without a save. */

Brain *progress(void);
void progress_save(void);

/* Drops it without saving: another save is about to be opened. */
void progress_forget(void);

#endif
