/* Boxes, memory cells, arrows and the artist of the whiteboard. */
#include <stdio.h>

#include "core/diagram_pen.h"
#include "term/utf8.h"

/* --- Low-level Rat Whiteboard drawing primitives ------------------------------ */

Style diagram_ink(PaletteIndex fg)
{
    return style_of(fg, PAL_BG, ATTR_NONE);
}

Style pen_badge(PaletteIndex fg, PaletteIndex bg)
{
    return style_of(fg, bg, ATTR_NONE);
}

void pen_put(Grid *g, int x, int y, uint32_t cp, Style st,
                 int bx, int by, int bw, int bh)
{
    if (x >= bx && x < bx + bw && y >= by && y < by + bh) {
        grid_put(g, x, y, cp, st);
    }
}

void pen_print(Grid *g, int x, int y, const char *s, Style st,
                   int bx, int by, int bw, int bh)
{
    if (y < by || y >= by + bh || x >= bx + bw || s == NULL) return;
    int avail = (bx + bw) - x;
    if (avail > 0) {
        grid_print_n(g, x, y, s, avail, st);
    }
}

/* Draws a crisp box-drawing rectangle with optional centered/left title. */
void pen_box(Grid *g, int x, int y, int w, int h, const char *title,
              PaletteIndex border, int bx, int by, int bw, int bh)
{
    if (w < 2 || h < 2) return;
    Style st = diagram_ink(border);
    pen_put(g, x, y, 0x250C /* ┌ */, st, bx, by, bw, bh);
    pen_put(g, x + w - 1, y, 0x2510 /* ┐ */, st, bx, by, bw, bh);
    pen_put(g, x, y + h - 1, 0x2514 /* └ */, st, bx, by, bw, bh);
    pen_put(g, x + w - 1, y + h - 1, 0x2518 /* ┘ */, st, bx, by, bw, bh);
    for (int col = x + 1; col < x + w - 1; col++) {
        pen_put(g, col, y, 0x2500 /* ─ */, st, bx, by, bw, bh);
        pen_put(g, col, y + h - 1, 0x2500, st, bx, by, bw, bh);
    }
    for (int row = y + 1; row < y + h - 1; row++) {
        pen_put(g, x, row, 0x2502 /* │ */, st, bx, by, bw, bh);
        pen_put(g, x + w - 1, row, 0x2502, st, bx, by, bw, bh);
    }
    if (title != NULL && title[0] != 0 && w > 4) {
        char buf[64];
        snprintf(buf, sizeof buf, " %s ", title);
        int clip_x = x > bx ? x : bx;
        int clip_r = (x + w - 1) < (bx + bw) ? (x + w - 1) : (bx + bw);
        if (clip_r > clip_x) {
            pen_print(g, x + 2, y, buf, diagram_ink(border), clip_x, by, clip_r - clip_x, bh);
        }
    }
}

/* Draws one labeled memory cell: hex addr on top, [ val ] box, var name below. */
void pen_mem_cell(Grid *g, int x, int y, int w, const char *addr,
                   const char *val, const char *label,
                   PaletteIndex col, bool active,
                   int bx, int by, int bw, int bh)
{
    if (addr != NULL && addr[0] != 0) {
        pen_print(g, x, y, addr, diagram_ink(PAL_DIM), bx, by, bw, bh);
    }
    pen_box(g, x, y + 1, w, 3, NULL, active ? PAL_SIGNAL : col, bx, by, bw, bh);
    if (val != NULL) {
        Style vst = active ? pen_badge(PAL_BG, PAL_SIGNAL) : diagram_ink(col);
        for (int c = x + 1; c < x + w - 1; c++) {
            pen_put(g, c, y + 2, ' ', vst, bx, by, bw, bh);
        }
        int vlen = (int)utf8_length(val);
        int vx = x + 1 + ((w - 2 - vlen) > 0 ? (w - 2 - vlen) / 2 : 0);
        pen_print(g, vx, y + 2, val, vst, bx, by, bw, bh);
    }
    if (label != NULL && label[0] != 0) {
        pen_print(g, x, y + 4, label, diagram_ink(active ? PAL_SIGNAL : PAL_PHOSPHOR), bx, by, bw, bh);
    }
}

/* Draws a horizontal arrow from x1 to x2 at row y. */
void pen_arrow_h(Grid *g, int x1, int x2, int y, PaletteIndex col,
                  int bx, int by, int bw, int bh)
{
    Style st = diagram_ink(col);
    if (x2 >= x1) {
        for (int c = x1; c < x2; c++) {
            pen_put(g, c, y, 0x2500 /* ─ */, st, bx, by, bw, bh);
        }
        pen_put(g, x2, y, 0x25B8 /* ▸ */, st, bx, by, bw, bh);
    } else {
        for (int c = x2 + 1; c <= x1; c++) {
            pen_put(g, c, y, 0x2500 /* ─ */, st, bx, by, bw, bh);
        }
        pen_put(g, x2, y, 0x25C2 /* ◂ */, st, bx, by, bw, bh);
    }
}

/* Draws a right-angle wire (x1,y1) -> (x1,y2) -> (x2,y2) ending with arrow. */
void pen_wire_elbow(Grid *g, int x1, int y1, int x2, int y2, PaletteIndex col,
                     int bx, int by, int bw, int bh)
{
    Style st = diagram_ink(col);
    int dy = y2 >= y1 ? 1 : -1;
    for (int r = y1; r != y2; r += dy) {
        pen_put(g, x1, r, 0x2502 /* │ */, st, bx, by, bw, bh);
    }
    uint32_t corner = (dy > 0) ? (x2 >= x1 ? 0x2514u /* └ */ : 0x2518u /* ┘ */)
                               : (x2 >= x1 ? 0x250Cu /* ┌ */ : 0x2510u /* ┐ */);
    pen_put(g, x1, y2, corner, st, bx, by, bw, bh);
    if (x2 > x1) {
        pen_arrow_h(g, x1 + 1, x2, y2, col, bx, by, bw, bh);
    } else if (x2 < x1) {
        pen_arrow_h(g, x1 - 1, x2, y2, col, bx, by, bw, bh);
    }
}

/* Draws a proportional byte strip: e.g. [B|B|B|B] for 4 bytes. */
void pen_byte_strip(Grid *g, int x, int y, int bytes, const char *label,
                     PaletteIndex col, bool active,
                     int bx, int by, int bw, int bh)
{
    Style st = diagram_ink(active ? PAL_SIGNAL : col);
    pen_print(g, x, y, label, diagram_ink(active ? PAL_SIGNAL : PAL_PHOSPHOR), bx, by, bw, bh);
    int cx = x + 15;
    pen_put(g, cx++, y, '[', st, bx, by, bw, bh);
    for (int b = 0; b < bytes; b++) {
        pen_put(g, cx++, y, active ? 0x2588 /* █ */ : 0x2593 /* ▓ */, st, bx, by, bw, bh);
        if (b + 1 < bytes) {
            pen_put(g, cx++, y, '|', diagram_ink(PAL_DIM), bx, by, bw, bh);
        }
    }
    pen_put(g, cx++, y, ']', st, bx, by, bw, bh);
    char info[24];
    snprintf(info, sizeof info, " %d B", bytes);
    pen_print(g, cx, y, info, diagram_ink(PAL_AMBER), bx, by, bw, bh);
}

/* Draws an animated little helper rat holding chalk at the whiteboard! */
void pen_rat_artist(Grid *g, int x, int y, int frame,
                     int bx, int by, int bw, int bh)
{
    const char *eyes = (frame % 3 == 1) ? "(^o^)" : "(o.o)";
    const char *arm  = (frame % 2 == 0) ? ">v<~/" : ">v<~-";
    pen_print(g, x, y,     "(\\_/)", diagram_ink(PAL_PHOSPHOR), bx, by, bw, bh);
    pen_print(g, x, y + 1, eyes,     diagram_ink(PAL_SIGNAL),   bx, by, bw, bh);
    pen_print(g, x, y + 2, arm,      diagram_ink(PAL_AMBER),    bx, by, bw, bh);
}
