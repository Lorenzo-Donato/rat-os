#ifndef RATOS_SHELL_H
#define RATOS_SHELL_H

#include <stdbool.h>
#include <stddef.h>

#include "progress/project.h"

/* The desk's file commands: ls, cd, pwd, tree, cat, mkdir, touch, rm
 * [-r], mv, edit and build, over the Arena's project mounted at
 * ~/arena. The operator's home, ~, holds only that folder, and nothing
 * above it can be named. No screen here: lines go to print, so tests
 * can read them. */

typedef enum { TONE_PLAIN, TONE_FOLDER, TONE_GOOD, TONE_ERROR } ShellTone;

typedef struct {
    void (*print)(void *ctx, const char *text, ShellTone tone);
    void *ctx;
    int width;                /* columns ls may use */
    int height;               /* lines cat may print */
    bool in_arena;            /* false at ~, above the project */
    char cwd[WT_PATH_BYTES];  /* inside the project */
    char edit[WT_PATH_BYTES]; /* edit asked for this file; the caller opens it and clears this */
    const char *(*other)(int i); /* commands that are not the shell's, for Tab and
                                  * for guessing typos; NULL past the last */
} Shell;

/* "operador@ratos:~/arena/src$ " */
void shell_prompt(const Shell *sh, char *out, size_t size);

/* Runs a line. Returns false if it is not one of the file commands. */
bool shell_run(Shell *sh, Project *p, const char *line);

/* For a line nobody knows: says why, and what would work instead. */
void shell_explain(Shell *sh, Project *p, const char *line);

/* Tab: completes the last word of line, a command or a path. With more
 * than one way to go on, completes what they share, or lists them. */
void shell_complete(Shell *sh, Project *p, char *line, size_t size);

#endif
