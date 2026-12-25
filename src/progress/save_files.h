#ifndef RATOS_SAVE_FILES_H
#define RATOS_SAVE_FILES_H

#include <stdbool.h>
#include <stddef.h>

/* Every file a save may hold, by index, for saves_init. False past the
 * last. A file left out would be forgotten when its save is deleted, and
 * a save with only that file would look like a free slot. */
bool save_file_name(int i, char *out, size_t size);

#endif
