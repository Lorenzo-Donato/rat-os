#ifndef RATOS_CODE_LINE_H
#define RATOS_CODE_LINE_H

#include "core/highlight.h"
#include "term/grid.h"

/* One line of C in color, the same in the editor, the Arena's code lens
 * and the manual. The Arena's operations carry the colors they have on
 * the map: steps bright, cargo amber, bites red. */

Style code_style(Highlight h, PaletteIndex bg);

/* Draws at most cols characters of a line from the column left on. kinds
 * comes from highlight_line. */
void code_line_draw(Grid *g, int x, int y, int left, int cols, const char *line, const unsigned char *kinds,
                    PaletteIndex bg);

/* How many times the loop on this line went around, at the right end. */
void code_turns_draw(Grid *g, int right, int y, int turns, PaletteIndex bg);

#endif
