#include "term/font.h"
#include "term/font_terminus16.h"

_Static_assert(FONT_TERMINUS16_WIDTH == FONT_CELL_W, "font width must match the cell");
_Static_assert(FONT_TERMINUS16_HEIGHT == FONT_CELL_H, "font height must match the cell");

static int lookup(uint32_t cp)
{
    int lo = 0;
    int hi = FONT_TERMINUS16_MAPPINGS - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        uint32_t key = font_terminus16_map[mid][0];
        if (key == cp) {
            return (int)font_terminus16_map[mid][1];
        }
        if (key < cp) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return -1;
}

int font_glyph_count(void)
{
    return FONT_TERMINUS16_GLYPHS;
}

int font_has_glyph(uint32_t cp)
{
    return lookup(cp) >= 0;
}

int font_glyph_index(uint32_t cp)
{
    int index = lookup(cp);
    if (index < 0) {
        index = lookup('?');
    }
    return index < 0 ? 0 : index;
}

const uint8_t *font_glyph_rows(int glyph_index)
{
    if (glyph_index < 0 || glyph_index >= FONT_TERMINUS16_GLYPHS) {
        glyph_index = 0;
    }
    return font_terminus16_bitmaps[glyph_index];
}
