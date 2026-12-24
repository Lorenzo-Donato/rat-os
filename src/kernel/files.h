#ifndef RATOS_KERNEL_FILES_H
#define RATOS_KERNEL_FILES_H

#include <stdbool.h>
#include <stddef.h>

#include "core/i18n.h"

/* The part of the RatKernel that comes ready: the files of kernel/, in the
 * root of the repository, carried inside the game. They are written once
 * for both languages:
 *   a comment line marked @pt or @en belongs to that language only;
 *   name.pt.h and name.en.h are the same file, name.h, in each language;
 *   LEIAME.md is Portuguese and README.md is English. */

typedef struct {
    const char *name;
    const char *text;
} KernelFile;

extern const KernelFile kernel_embedded[];
extern const int kernel_embedded_count;

#define KERNEL_FILE_BYTES 16384
#define KERNEL_NAME_BYTES 32

/* The file as that language gets it. False if it does not get this one. */
bool kernel_file(int i, Lang lang, char *name, size_t name_size, char *text, size_t size);

#endif
