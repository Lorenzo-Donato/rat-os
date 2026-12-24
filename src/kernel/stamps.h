#ifndef RATOS_KERNEL_STAMPS_H
#define RATOS_KERNEL_STAMPS_H

#include <stdbool.h>

#include "kernel/files.h"

/* What the game last wrote in a kernel folder, one stamp for each file. A
 * file that still has its stamp is the game's, and may be brought up to
 * date; any other belongs to the player. */

enum { STAMPS = 64 };
#define STAMPS_FILE "ratkernel.stamps"

typedef struct {
    struct {
        char name[KERNEL_NAME_BYTES];
        unsigned sum;
    } list[STAMPS];
    int count;
} Stamps;

/* With no file, or a broken one, nothing has a stamp. */
void stamps_load(Stamps *s, const char *folder);
bool stamps_save(const Stamps *s, const char *folder);

bool stamps_fit(const Stamps *s, const char *name, const char *text);
void stamps_put(Stamps *s, const char *name, const char *text);

#endif
