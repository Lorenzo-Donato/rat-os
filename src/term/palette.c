#include "term/palette.h"

static const Rgb standard[PAL_COUNT] = {
    [PAL_BG]       = {0x08, 0x0C, 0x09},
    [PAL_CIRCUIT]  = {0x17, 0x25, 0x1B},
    [PAL_DIM]      = {0x56, 0x8A, 0x5E},
    [PAL_PHOSPHOR] = {0x78, 0xB8, 0x78},
    [PAL_SIGNAL]   = {0xC4, 0xE5, 0xB5},
    [PAL_AMBER]    = {0xE9, 0xB4, 0x5F},
    [PAL_FAULT]    = {0xD0, 0x62, 0x5A},
    [PAL_NOTE]     = {0x8F, 0xB4, 0xBE},
};

/* Same roles, pushed toward maximum contrast against pure black. */
static const Rgb high_contrast_set[PAL_COUNT] = {
    [PAL_BG]       = {0x00, 0x00, 0x00},
    [PAL_CIRCUIT]  = {0x1F, 0x3A, 0x26},
    [PAL_DIM]      = {0xA8, 0xD8, 0xA8},
    [PAL_PHOSPHOR] = {0xDC, 0xF7, 0xD4},
    [PAL_SIGNAL]   = {0xFF, 0xFF, 0xFF},
    [PAL_AMBER]    = {0xFF, 0xD6, 0x8A},
    [PAL_FAULT]    = {0xFF, 0x86, 0x7C},
    [PAL_NOTE]     = {0xC4, 0xEA, 0xF4},
};

Rgb palette_rgb(PaletteIndex index, bool high_contrast)
{
    if ((int)index < 0 || index >= PAL_COUNT) {
        index = PAL_PHOSPHOR;
    }
    return high_contrast ? high_contrast_set[index] : standard[index];
}
