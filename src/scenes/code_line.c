#include "scenes/code_line.h"

#include <stdio.h>

#include "term/utf8.h"

Style code_style(Highlight h, PaletteIndex bg)
{
    switch (h) {
    case HL_KEYWORD: return style_of(PAL_AMBER, bg, ATTR_NONE);
    case HL_COMMENT: return style_of(PAL_NOTE, bg, ATTR_NONE);
    case HL_STRING:
    case HL_NUMBER:
    case HL_PREPROC: return style_of(PAL_PHOSPHOR, bg, ATTR_NONE);
    case HL_API: return style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    case HL_MOVE: return style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    case HL_CARGO: return style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE);
    case HL_DOWN: return style_of(PAL_BG, PAL_FAULT, ATTR_NONE);
    case HL_UP: return style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
    case HL_GOAL: return style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
    case HL_FIGHT: return style_of(PAL_FAULT, PAL_CIRCUIT, ATTR_NONE);
    default: return style_of(PAL_SIGNAL, bg, ATTR_NONE);
    }
}

void code_line_draw(Grid *g, int x, int y, int left, int cols, const char *line, const unsigned char *kinds,
                    PaletteIndex bg)
{
    uint32_t cp;
    size_t used;
    size_t at = 0;
    for (int col = 0; (used = utf8_decode(line + at, &cp)) > 0 && col - left < cols; col++, at += used) {
        if (col >= left) {
            grid_put(g, x + col - left, y, cp, code_style((Highlight)kinds[at], bg));
        }
    }
}

void code_turns_draw(Grid *g, int right, int y, int turns, PaletteIndex bg)
{
    if (turns > 0) {
        char text[16];
        int n = snprintf(text, sizeof text, " \xc3\x97%d" /* × */, turns) - 1;
        grid_print(g, right - n, y, text, style_of(PAL_AMBER, bg, ATTR_NONE));
    }
}
