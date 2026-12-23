#include "term/grid.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "term/utf8.h"

/* Undoes the curvature of the glass. */
static void flatten(float curvature, float *u, float *v)
{
    const float x = *u - 0.5f, y = *v - 0.5f;
    const float scale = 1.0f + curvature * (x * x + y * y);
    *u = 0.5f + x * scale;
    *v = 0.5f + y * scale;
}

bool grid_point(const Grid *grid, float u, float v, float curvature, int *col, int *row)
{
    flatten(curvature, &u, &v);
    if (!(u >= 0 && u < 1 && v >= 0 && v < 1)) return false;
    *col = (int)(u * (float)grid->cols);
    *row = (int)(v * (float)grid->rows);
    return true;
}

static int nearest_of(float share, int count)
{
    const float at = share * (float)count;
    return !(at > 0) ? 0 : at >= (float)count ? count - 1 : (int)at;
}

void grid_nearest(const Grid *grid, float u, float v, float curvature, int *col, int *row)
{
    flatten(curvature, &u, &v);
    *col = nearest_of(u, grid->cols);
    *row = nearest_of(v, grid->rows);
}

bool grid_init(Grid *grid, int cols, int rows)
{
    grid->cols = 0;
    grid->rows = 0;
    grid->cells = NULL;
    grid->clipped = false;
    if (cols <= 0 || rows <= 0) {
        return false;
    }
    grid->cells = calloc((size_t)cols * (size_t)rows, sizeof(Cell));
    if (grid->cells == NULL) {
        return false;
    }
    grid->cols = cols;
    grid->rows = rows;
    grid_clear(grid, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    return true;
}

void grid_free(Grid *grid)
{
    free(grid->cells);
    grid->cells = NULL;
    grid->cols = 0;
    grid->rows = 0;
}

Cell *grid_at(Grid *grid, int x, int y)
{
    if (x < 0 || y < 0 || x >= grid->cols || y >= grid->rows) {
        return NULL;
    }
    return &grid->cells[(size_t)y * (size_t)grid->cols + (size_t)x];
}

const Cell *grid_at_const(const Grid *grid, int x, int y)
{
    return grid_at((Grid *)grid, x, y);
}

void grid_clear(Grid *grid, Style style)
{
    size_t n = (size_t)grid->cols * (size_t)grid->rows;
    grid_unclip(grid);
    for (size_t i = 0; i < n; i++) {
        grid->cells[i].cp = ' ';
        grid->cells[i].style = style;
    }
}

void grid_put(Grid *grid, int x, int y, uint32_t cp, Style style)
{
    Cell *cell = grid_at(grid, x, y);
    const bool cut = grid->clipped && (x < grid->clip_x || x >= grid->clip_x + grid->clip_w ||
                                       y < grid->clip_y || y >= grid->clip_y + grid->clip_h);
    if (cell != NULL && !cut) {
        cell->cp = cp;
        cell->style = style;
    }
}

int grid_print_n(Grid *grid, int x, int y, const char *utf8, int max_cols, Style style)
{
    int col = 0;
    uint32_t cp;
    size_t used;
    while (col < max_cols && (used = utf8_decode(utf8, &cp)) > 0) {
        utf8 += used;
        grid_put(grid, x + col, y, cp, style);
        col++;
    }
    return col;
}

int grid_print(Grid *grid, int x, int y, const char *utf8, Style style)
{
    return grid_print_n(grid, x, y, utf8, 1 << 30, style);
}

void grid_fill(Grid *grid, int x, int y, int w, int h, uint32_t cp, Style style)
{
    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            grid_put(grid, col, row, cp, style);
        }
    }
}

void grid_hline(Grid *grid, int x, int y, int w, uint32_t cp, Style style)
{
    grid_fill(grid, x, y, w, 1, cp, style);
}

/* corners: top-left, top-right, bottom-left, bottom-right, horizontal, vertical */
static const uint32_t box_chars[3][6] = {
    [BOX_SINGLE] = {0x250C, 0x2510, 0x2514, 0x2518, 0x2500, 0x2502},
    [BOX_DOUBLE] = {0x2554, 0x2557, 0x255A, 0x255D, 0x2550, 0x2551},
    [BOX_HEAVY]  = {0x250F, 0x2513, 0x2517, 0x251B, 0x2501, 0x2503},
};

void grid_box(Grid *grid, int x, int y, int w, int h, BoxStyle box, Style style)
{
    if (w < 2 || h < 2) {
        return;
    }
    const uint32_t *c = box_chars[box];
    grid_hline(grid, x + 1, y, w - 2, c[4], style);
    grid_hline(grid, x + 1, y + h - 1, w - 2, c[4], style);
    for (int row = y + 1; row < y + h - 1; row++) {
        grid_put(grid, x, row, c[5], style);
        grid_put(grid, x + w - 1, row, c[5], style);
    }
    grid_put(grid, x, y, c[0], style);
    grid_put(grid, x + w - 1, y, c[1], style);
    grid_put(grid, x, y + h - 1, c[2], style);
    grid_put(grid, x + w - 1, y + h - 1, c[3], style);
}

void grid_window(Grid *grid, int x, int y, int w, int h, const char *title, BoxStyle box, Style style)
{
    Style inner = style_of((PaletteIndex)style.fg, (PaletteIndex)style.bg, ATTR_NONE);
    grid_unclip(grid);
    grid_fill(grid, x + 1, y + 1, w - 2, h - 2, ' ', inner);
    grid_box(grid, x, y, w, h, box, style);
    if (title != NULL && title[0] != 0 && w > 6) {
        int room = w - 6;
        grid_put(grid, x + 2, y, ' ', inner);
        int used = grid_print_n(grid, x + 3, y, title, room, inner);
        grid_put(grid, x + 3 + used, y, ' ', inner);
    }
}

void grid_pane(Grid *grid, int x, int y, int w, int h, const char *title, BoxStyle box, Style style)
{
    grid_window(grid, x, y, w, h, title, box, style);
    grid_clip(grid, x, y, w, h);
}

void grid_clip(Grid *grid, int x, int y, int w, int h)
{
    grid->clipped = true;
    grid->clip_x = x + 1;
    grid->clip_y = y + 1;
    grid->clip_w = w - 2;
    grid->clip_h = h - 2;
}

void grid_unclip(Grid *grid)
{
    grid->clipped = false;
}

void grid_pixels(Grid *grid, int x, int y, const char *const *rows, int row_count, Style style)
{
    for (int r = 0; r < row_count; r += 2) {
        const char *upper = rows[r];
        const char *lower = (r + 1 < row_count) ? rows[r + 1] : NULL;
        size_t width = strlen(upper);
        for (size_t c = 0; c < width; c++) {
            bool top = upper[c] == '#';
            bool bottom = lower != NULL && c < strlen(lower) && lower[c] == '#';
            uint32_t cp = top && bottom ? 0x2588 /* █ */
                        : top           ? 0x2580 /* ▀ */
                        : bottom        ? 0x2584 /* ▄ */
                                        : 0;
            if (cp != 0) {
                grid_put(grid, x + (int)c, y + r / 2, cp, style);
            }
        }
    }
}

int grid_print_wrapped(Grid *g, int x, int y, int width, int max_lines, const char *text, Style style)
{
    return grid_print_slice(g, x, y, width, 0, max_lines, text, style);
}

int grid_print_slice(Grid *g, int x, int y, int width, int skip, int max_lines, const char *text, Style style)
{
    int line = 0;
    int col = 0;
    const char *p = text;
    while (*p != 0 && line < skip + max_lines) {
        if (*p == '\n') {
            line++;
            col = 0;
            p++;
            continue;
        }
        if (*p == ' ') {
            p++;
            continue;
        }
        char word[160];
        size_t n = 0;
        while (*p != 0 && *p != ' ' && *p != '\n' && n + 1 < sizeof word) {
            word[n++] = *p++;
        }
        word[n] = 0;
        int wlen = (int)utf8_length(word);
        if (col > 0 && col + 1 + wlen > width) {
            line++;
            col = 0;
            if (line >= skip + max_lines) {
                break;
            }
        }
        if (col > 0) {
            col++;
        }
        if (line >= skip && g != NULL) grid_print(g, x + col, y + line - skip, word, style);
        col += wlen;
    }
    return line + (col > 0 ? 1 : 0);
}

bool grid_dump(const Grid *grid, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return false;
    }
    for (int y = 0; y < grid->rows; y++) {
        for (int x = 0; x < grid->cols; x++) {
            char glyph[8] = "";
            utf8_encode(grid_at_const(grid, x, y)->cp, glyph);
            fputs(glyph, f);
        }
        fputc('\n', f);
    }
    for (int y = 0; y < grid->rows; y++) {
        for (int x = 0; x < grid->cols; x++) {
            Style s = grid_at_const(grid, x, y)->style;
            fprintf(f, "%x%x%x ", s.fg, s.bg, s.attr);
        }
        fputc('\n', f);
    }
    return fclose(f) == 0;
}
