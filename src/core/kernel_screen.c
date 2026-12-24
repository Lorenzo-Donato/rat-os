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

void screen_roll(const MissionInput *in, RollHabit habit, char *out, size_t size)
{
    size_t used = 0;
    for (int y = 0; y < SCREEN_ROWS; y++) {
        bool last = y == SCREEN_ROWS - 1;
        bool blank = last && habit != ROLL_KEEPS_LAST;
        int from = last || habit == ROLL_SMEARS ? SCREEN_ROWS - 1 : y + 1; /* the row that ends up here */
        char row[SCREEN_COLUMNS + 1] = {0};
        for (int x = 0; x < SCREEN_COLUMNS; x++) {
            row[x] = (char)(blank ? '.' : 'A' + ((int)in->v[1] + from * SCREEN_COLUMNS + x) % 26);
        }
        int color = !blank ? 1 + from : habit == ROLL_DARK ? 0 : (int)in->v[0];
        used += (size_t)snprintf(out + used, size - used, "%s cor %d\n", row, color);
    }
}

void screen_place(const MissionInput *in, char *out, size_t size)
{
    static const char *const files[] = {"a.c", "disco.c", "kernel.c"};
    snprintf(out, size, "%s:%d", files[in->v[1]], (int)in->v[0]);
}

void screen_panic(const MissionInput *in, PanicHabit habit, char *out, size_t size)
{
    char cells[PANIC_CELLS];
    char place[32];
    int letters = (int)in->v[2];
    int start = habit.breaks ? PANIC_COLUMNS : letters;
    int written = letters;
    memset(cells, habit.clears ? '.' : 'x', sizeof cells);
    for (int i = 0; i < letters; i++) {
        cells[i] = (char)in->v[3 + i];
    }
    if (habit.where) {
        screen_place(in, place, sizeof place);
        memcpy(cells + start, place, strlen(place));
        written += (int)strlen(place);
    }
    size_t used = 0;
    for (int y = 0; y < PANIC_ROWS; y++) {
        used += (size_t)snprintf(out + used, size - used, "%.*s\n", PANIC_COLUMNS, cells + y * PANIC_COLUMNS);
    }
    snprintf(out + used, size - used, "Fora da cor: %d\n", habit.clears ? 0 : PANIC_CELLS - written);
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
