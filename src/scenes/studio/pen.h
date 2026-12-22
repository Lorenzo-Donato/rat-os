#ifndef RATOS_STUDIO_PEN_H
#define RATOS_STUDIO_PEN_H

#include "core/i18n.h"
#include "scenes/studio/views.h"

/* Writes sections down the panel beside the editor, and never past its
 * last row. */

static inline int panel_text_w(const Grid *g) { return studio_panel_w(g) - 4; }

typedef struct {
    Grid *g;
    int y;
    int last;   /* the last row it may use */
} Pen;

Style pen_ink(PaletteIndex color);
void pen_text(Pen *pen, int max_lines, const char *text, PaletteIndex color);

/* A dim title over the text, after a blank row. Nothing is written if
 * the whole text does not fit: half an explanation confuses. Returns
 * whether it did. */
bool pen_section(Pen *pen, const char *title, const char *text, PaletteIndex color);

#endif
