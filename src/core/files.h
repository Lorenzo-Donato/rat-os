#ifndef RATOS_FILES_H
#define RATOS_FILES_H

#include <stdbool.h>
#include <stddef.h>

/* The few things the game does with the player's small text files. */

bool file_exists(const char *path);
bool file_make_dir(const char *path);   /* true if it is there afterwards */

/* Sync before rotating path to .bak. Stage in .new when a previous
 * .tmp survives. A failed final sync can leave the new file visible.
 * Writes nothing when the file already has this text and has a .bak. */
bool file_write(const char *path, const char *text);

/* The writes since the program began, and how long the disk took. */
typedef struct {
    int writes;
    double seconds;
} FileWork;
FileWork file_work(void);

/* Reads the whole file, NUL-terminated. False if missing or too big. */
bool file_read(const char *path, char *out, size_t size);

/* The same, or its .bak when the file is gone. */
bool file_read_or_backup(const char *path, char *out, size_t size);

/* Records are the game's own small files (the campaign, the farm). They
 * end with a line that sums up the rest, so a cut or scrambled file is
 * noticed and the .bak is read in its place. Files from before this line
 * existed must have a recognized legacy layout. A sealed .tmp is the last resort if
 * neither committed copy survives. */
bool file_write_record(const char *path, const char *text);
/* Reject an unreadable payload and continue with the next generation.
 * source, when non-NULL, receives 0 for path, 1 for .bak and 2 for .tmp. */
typedef bool (*RecordReader)(void *ctx, char *text);
bool file_load_record_from(const char *path, char *out, size_t size, RecordReader accept, void *ctx, int *source);
bool file_load_record(const char *path, char *out, size_t size, RecordReader accept, void *ctx);
bool file_read_record(const char *path, char *out, size_t size);

/* Deletes the file, its .bak and its .tmp. */
void file_remove_all(const char *path);

#endif
