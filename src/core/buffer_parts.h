#ifndef RATOS_BUFFER_PARTS_H
#define RATOS_BUFFER_PARTS_H

#include <stdbool.h>
#include <stddef.h>

#include "core/buffer.h"

/* What the editing commands of the buffer share. */

/* What a modern code editor does for the writer, on top of the plain
 * edits of buffer.c. */

#define WORK_BYTES (BUFFER_MAX_LINES * BUFFER_LINE_BYTES)

extern char buffer_work[WORK_BYTES]; /* the new text of several lines */
int buffer_indent_of(const char *line);
void buffer_work_add(size_t *used, const char *text);
bool buffer_blank(const char *line);
bool buffer_is_case(const char *line);

#endif
