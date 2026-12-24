#include "core/kernel_screen.h"

#include <stdio.h>
#include <string.h>

void screen_print(const MissionInput *in, ScreenHabit habit, char *out, size_t size)
{
    char cells[SCREEN_CELLS];
    bool painted[SCREEN_CELLS] = {false};
    int pos = (int)in->v[0];
    memset(cells, '.', sizeof cells);
    for (int i = 3; i < in->count && pos < SCREEN_CELLS; i++) {
        char c = (char)in->v[i];
        if (c == '\n' && habit.breaks) {
            pos = (pos / SCREEN_COLUMNS + 1) * SCREEN_COLUMNS;
        } else if (c == '\n' && habit.drops) {
            pos += SCREEN_COLUMNS;
        } else {
            cells[pos] = (char)(c < ' ' ? '?' : c); /* nothing to draw */
            painted[pos++] = true;
        }
        if (!habit.stops && pos >= SCREEN_CELLS) {
            pos = SCREEN_CELLS - 1;
        }
    }
    int count = 0;
    size_t used = 0;
    for (int y = 0; y < SCREEN_ROWS; y++) {
        for (int x = 0; x < SCREEN_COLUMNS; x++) {
            count += painted[y * SCREEN_COLUMNS + x];
        }
        used += (size_t)snprintf(out + used, size - used, "%.*s\n", SCREEN_COLUMNS, cells + y * SCREEN_COLUMNS);
    }
    snprintf(out + used, size - used, "Pintadas: %d\nPos: %d\n", count, pos);
}

void screen_number(uint32_t n, int base, char *out)
{
    char backwards[32];
    int count = 0;
    do {
        backwards[count++] = "0123456789ABCDEF"[n % (uint32_t)base];
        n /= (uint32_t)base;
    } while (n > 0);
    while (count > 0) {
        *out++ = backwards[--count];
    }
    *out = 0;
}
