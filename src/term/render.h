#ifndef RATOS_RENDER_H
#define RATOS_RENDER_H

#include <stdbool.h>

#include "raylib.h"
#include "term/grid.h"

typedef struct {
    Texture2D atlas; /* every font glyph, white on transparent */
    int atlas_cols;
} TermRenderer;

typedef struct {
    double time;
    bool high_contrast;
    bool reduce_motion;
} RenderOptions;

Color palette_color(PaletteIndex index, bool high_contrast);

bool term_renderer_init(TermRenderer *renderer);
void term_renderer_free(TermRenderer *renderer);

/* Draws the grid at the origin of the current render target, one
 * FONT_CELL_W x FONT_CELL_H block per cell, crisp and undistorted. */
void term_renderer_draw(const TermRenderer *renderer, const Grid *grid, const RenderOptions *options);

#endif
