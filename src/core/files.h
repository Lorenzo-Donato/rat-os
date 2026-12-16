#ifndef RATOS_FILES_H
#define RATOS_FILES_H

#include <stdbool.h>
#include <stddef.h>

/* The few things the game does with the player's small text files. */

bool file_exists(const char *path);
bool file_make_dir(const char *path);   /* true if it is there afterwards */

/* Writes path.tmp and then renames it, so a crash never leaves half a
 * file where a whole one was. */
bool file_write(const char *path, const char *text);

/* Reads the whole file, NUL-terminated. False if missing or too big. */
bool file_read(const char *path, char *out, size_t size);

#endif
