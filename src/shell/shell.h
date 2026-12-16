#ifndef RATOS_SHELL_H
#define RATOS_SHELL_H

#include <stdbool.h>
#include <stddef.h>

#include "core/project.h"

/* The desk's file commands: ls, cd, pwd, tree, cat, mkdir, touch, rm
 * [-r], mv and build, over the Arena's project mounted at ~/arena. No
 * screen here: lines go to print, so tests can read them. */

typedef enum { TONE_PLAIN, TONE_FOLDER, TONE_GOOD, TONE_ERROR } ShellTone;

typedef struct {
    void (*print)(void *ctx, const char *text, ShellTone tone);
    void *ctx;
    int width;                /* columns ls may use */
    int height;               /* lines cat may print */
    bool in_arena;            /* false at ~, above the project */
    char cwd[WT_PATH_BYTES];  /* inside the project */
} Shell;

/* "operador@ratos:~/arena/src$ " */
void shell_prompt(const Shell *sh, char *out, size_t size);

/* Runs a line. Returns false if it is not one of the file commands. */
bool shell_run(Shell *sh, Project *p, const char *line);

#endif
