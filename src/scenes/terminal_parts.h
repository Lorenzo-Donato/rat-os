#ifndef RATOS_TERMINAL_PARTS_H
#define RATOS_TERMINAL_PARTS_H

#include <stdbool.h>

#include "app/app.h"
#include "core/i18n.h"
#include "shell/line.h"
#include "shell/shell.h"
#include "term/palette.h"

/* What the files of the terminal share: its rows, and the line being typed. */

#define TERM_COLS 58     /* what fits beside the memory window, as it comes */
#define LINES 512
#define LINE_COLS 200    /* a longer line is kept in parts */

typedef struct {
    char lines[LINES][LINE_COLS * 4 + 1];
    PaletteIndex colors[LINES];
    int count, start;
    int back, visible, cols; /* in rows of the screen, as last drawn */
    unsigned printed;
    LineInput input;
    double since_enter;
    bool open;       /* greeted: coming back keeps what was printed */
} Terminal;

extern Terminal terminal;
void terminal_print(const char *text, PaletteIndex color);
void terminal_print_shell(void *ctx, const char *text, ShellTone tone);
extern Shell shell;
const char *terminal_prompt(void);
void terminal_run(App *app, const char *line);
void terminal_kernel(App *app); /* terminal_kernel.c */

#endif
