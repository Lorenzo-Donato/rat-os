#ifndef RATOS_FONT_H
#define RATOS_FONT_H

#include <stdint.h>

/* The embedded 8x16 bitmap font (Terminus, OFL 1.1), as glyph rows. */
#define FONT_CELL_W 8
#define FONT_CELL_H 16

int font_glyph_count(void);

/* Glyph index for a codepoint. Codepoints the font lacks map to the
 * glyph for '?', so missing characters are visible instead of silent. */
int font_glyph_index(uint32_t cp);

/* True if the font has its own glyph for cp. */
int font_has_glyph(uint32_t cp);

/* One byte per pixel row, most significant bit = leftmost pixel. */
const uint8_t *font_glyph_rows(int glyph_index);

#endif
