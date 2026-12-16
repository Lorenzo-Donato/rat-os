#ifndef RATOS_PALETTE_H
#define RATOS_PALETTE_H

#include <stdbool.h>
#include <stdint.h>

/* Cells store palette indices, never raw colors, so the whole screen can
 * switch to the high-contrast palette (or a future amber monitor) at once. */
typedef enum {
    PAL_BG,       /* near-black terminal background   #080C09 */
    PAL_CIRCUIT,  /* dark circuitry green              #17251B */
    PAL_DIM,      /* faint phosphor, still readable    #568A5E */
    PAL_PHOSPHOR, /* primary phosphor green            #78B878 */
    PAL_SIGNAL,   /* bright readable signal green      #C4E5B5 */
    PAL_AMBER,    /* vintage amber, warnings           #E9B45F */
    PAL_FAULT,    /* critical fault red                #D0625A */
    PAL_NOTE,     /* comments in code, a cool gray     #8FB4BE */
    PAL_COUNT
} PaletteIndex;

typedef struct {
    uint8_t r, g, b;
} Rgb;

Rgb palette_rgb(PaletteIndex index, bool high_contrast);

#endif
