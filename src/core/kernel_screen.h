#ifndef RATOS_KERNEL_SCREEN_H
#define RATOS_KERNEL_SCREEN_H

#include "core/mission.h"

/* What the missions of act 11 and their usual slips compute: the small text
 * screen where the RatVM tries the player's part of the RatKernel. */

enum { SCREEN_COLUMNS = 8, SCREEN_ROWS = 4, SCREEN_CELLS = SCREEN_COLUMNS * SCREEN_ROWS };

/* A letter, as a byte, and its color. */
static inline unsigned screen_cell(int letter, int color)
{
    return ((unsigned)color << 8 | ((unsigned)letter & 0xFF)) & 0xFFFF;
}

/* What writing does with '\n' (one more letter, if nothing is said) and
 * with the end of the screen. */
typedef struct {
    bool breaks;   /* '\n' goes to the next line */
    bool drops;    /* '\n' goes one line down, in the same column */
    bool stops;    /* at the end; or else writes over the last cell */
} ScreenHabit;

/* The output of escreve for a case: pos, color, n and the letters. */
void screen_print(const MissionInput *in, ScreenHabit habit, char *out, size_t size);

/* n in base 2 to 16; out has room for 33. */
void screen_number(uint32_t n, int base, char *out);

#endif
