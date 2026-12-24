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

/* What scrolling leaves, right or with a usual slip. */
typedef enum {
    ROLL_WHOLE,
    ROLL_KEEPS_LAST,  /* the last row is not cleared */
    ROLL_SMEARS,      /* copied from the bottom up, over what was still to copy */
    ROLL_DARK,        /* the last row is blank, but without its color */
} RollHabit;

/* The output of rola for a case: color and first letter. */
void screen_roll(const MissionInput *in, RollHabit habit, char *out, size_t size);

/* The panic has a screen of its own, where a file name fits in a row. */
enum { PANIC_COLUMNS = 16, PANIC_ROWS = 4, PANIC_CELLS = PANIC_COLUMNS * PANIC_ROWS };

typedef struct {
    bool clears;   /* paints the screen before writing */
    bool breaks;   /* goes to the second row to say where */
    bool where;    /* says where */
} PanicHabit;

/* The file:line of a case. */
void screen_place(const MissionInput *in, char *out, size_t size);

/* The output of panico for a case: line, file, n and the letters. */
void screen_panic(const MissionInput *in, PanicHabit habit, char *out, size_t size);

/* n in base 2 to 16; out has room for 33. */
void screen_number(uint32_t n, int base, char *out);

#endif
