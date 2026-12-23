#ifndef RATOS_GRID_H
#define RATOS_GRID_H

#include <stdbool.h>
#include <stdint.h>

#include "term/palette.h"

/* Everything RatOS shows is a cell in this grid: text, windows, rats,
 * memory maps. The grid holds information only; how it looks on screen
 * (CRT glow, scanlines) is decided later by the renderer. */

enum {
    ATTR_NONE    = 0,
    ATTR_BLINK   = 1 << 0, /* blinks about once a second (off in reduced motion) */
    ATTR_REVERSE = 1 << 1, /* swap foreground and background */
    ATTR_SHAKE   = 1 << 2, /* trembles by a pixel (decoration only, off in reduced motion) */
};

typedef struct {
    uint8_t fg;   /* PaletteIndex */
    uint8_t bg;   /* PaletteIndex */
    uint8_t attr; /* ATTR_* flags */
} Style;

typedef struct {
    uint32_t cp; /* Unicode codepoint */
    Style style;
} Cell;

typedef struct {
    int cols;
    int rows;
    Cell *cells;
    bool clipped;                        /* see grid_pane */
    int clip_x, clip_y, clip_w, clip_h;
} Grid;

typedef struct {
    int x, y;              /* the cell under the mouse; -1 outside the grid */
    bool down, pressed;    /* the left button, inside the grid */
    float wheel;
    int near_x, near_y;    /* the nearest cell, wherever the mouse is */
    bool held;             /* the left button, wherever the mouse is */
    bool right, right_pressed;
} GridPointer;

/* Coordinates relative to the picture, before the CRT shader samples it. */
bool grid_point(const Grid *grid, float u, float v, float curvature, int *col, int *row);

/* The same, or the nearest cell when it is outside. */
void grid_nearest(const Grid *grid, float u, float v, float curvature, int *col, int *row);

typedef enum {
    BOX_SINGLE,
    BOX_DOUBLE,
    BOX_HEAVY,
} BoxStyle;

static inline Style style_of(PaletteIndex fg, PaletteIndex bg, uint8_t attr)
{
    Style s = {(uint8_t)fg, (uint8_t)bg, attr};
    return s;
}

bool grid_init(Grid *grid, int cols, int rows);

/* Writes the characters and then every cell's style to a text file, so
 * two builds can be compared without a window. */
bool grid_dump(const Grid *grid, const char *path);

void grid_free(Grid *grid);

/* Cell at (x, y), or NULL outside the grid. */
Cell *grid_at(Grid *grid, int x, int y);
const Cell *grid_at_const(const Grid *grid, int x, int y);

void grid_clear(Grid *grid, Style style);
void grid_put(Grid *grid, int x, int y, uint32_t cp, Style style);

/* Writes a UTF-8 string from (x, y) on one row, clipped to the grid.
 * Returns the number of columns the text takes, clipped or not. */
int grid_print(Grid *grid, int x, int y, const char *utf8, Style style);

/* Like grid_print, but writes at most max_cols codepoints. */
int grid_print_n(Grid *grid, int x, int y, const char *utf8, int max_cols, Style style);

/* Word-wraps text into width columns from (x, y), using at most
 * max_lines rows; '\n' starts a new line. Returns the rows used. */
/* Returns rows processed, including skipped rows. NULL measures without drawing. */
int grid_print_slice(Grid *g, int x, int y, int width, int skip, int max_lines, const char *text, Style style);
int grid_print_wrapped(Grid *grid, int x, int y, int width, int max_lines, const char *text, Style style);

void grid_fill(Grid *grid, int x, int y, int w, int h, uint32_t cp, Style style);
void grid_hline(Grid *grid, int x, int y, int w, uint32_t cp, Style style);
void grid_box(Grid *grid, int x, int y, int w, int h, BoxStyle box, Style style);

/* A box with " title " set into its top border and a cleared interior. */
void grid_window(Grid *grid, int x, int y, int w, int h, const char *title, BoxStyle box, Style style);

/* A window whose content stays inside: until the next window, or
 * grid_unclip, nothing is written on its border or beyond. */
void grid_pane(Grid *grid, int x, int y, int w, int h, const char *title, BoxStyle box, Style style);
void grid_clip(Grid *grid, int x, int y, int w, int h); /* the same, for a window already there */
void grid_unclip(Grid *grid);

/* Draws a picture of '#' pixels with half blocks: each cell holds two
 * pixels stacked vertically. Rows are strings of equal length. */
void grid_pixels(Grid *grid, int x, int y, const char *const *rows, int row_count, Style style);

#endif
