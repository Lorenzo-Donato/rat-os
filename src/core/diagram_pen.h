#ifndef RATOS_DIAGRAM_PEN_H
#define RATOS_DIAGRAM_PEN_H

#include <stdbool.h>
#include <stdint.h>

#include "core/i18n.h"
#include "term/grid.h"
#include "term/palette.h"

/* What R-07 draws the whiteboard with. Nothing leaves the clip box. */

Style diagram_ink(PaletteIndex fg);
Style pen_badge(PaletteIndex fg, PaletteIndex bg);
void pen_put(Grid *g, int x, int y, uint32_t cp, Style st,
                 int bx, int by, int bw, int bh);
void pen_print(Grid *g, int x, int y, const char *s, Style st,
                   int bx, int by, int bw, int bh);
void pen_box(Grid *g, int x, int y, int w, int h, const char *title,
              PaletteIndex border, int bx, int by, int bw, int bh);
void pen_mem_cell(Grid *g, int x, int y, int w, const char *addr,
                   const char *val, const char *label,
                   PaletteIndex col, bool active,
                   int bx, int by, int bw, int bh);
void pen_arrow_h(Grid *g, int x1, int x2, int y, PaletteIndex col,
                  int bx, int by, int bw, int bh);
void pen_wire_elbow(Grid *g, int x1, int y1, int x2, int y2, PaletteIndex col,
                     int bx, int by, int bw, int bh);
void pen_byte_strip(Grid *g, int x, int y, int bytes, const char *label,
                     PaletteIndex col, bool active,
                     int bx, int by, int bw, int bh);
void pen_rat_artist(Grid *g, int x, int y, int frame,
                     int bx, int by, int bw, int bh);

/* Where a whiteboard is drawn, and which of its frames. */
typedef struct {
    int x, y, w, h;
    int frame;
    Lang lang;
} Board;

void draw_full_functions(Grid *g, const Board *b);
void draw_full_patterns(Grid *g, const Board *b);
void draw_full_threads(Grid *g, const Board *b);
void draw_full_bits(Grid *g, const Board *b);
void draw_full_callbacks(Grid *g, const Board *b);
void draw_full_data(Grid *g, const Board *b);
void draw_full_passing(Grid *g, const Board *b);
void draw_full_texts(Grid *g, const Board *b);

#endif
