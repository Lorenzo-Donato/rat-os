#include "core/kernel_devices.h"

#include <stdio.h>

void device_entry(const MissionInput *in, EntryHabit habit, char *out, size_t size)
{
    uint32_t address = (uint32_t)in->v[0];
    unsigned low = address & 0xFFFF, high = address >> 16;
    unsigned first = habit == ENTRY_SWAPPED ? high : low;
    unsigned last = habit == ENTRY_NO_HIGH ? 0 : habit == ENTRY_RIGHT ? high : low;
    snprintf(out, size, "%04X 0008 8E00 %04X\n", first, last);
}

void device_clock(const MissionInput *in, ClockHabit habit, char *out, size_t size)
{
    int seconds = (int)in->v[0] / CLOCK_TICKS;
    int hours = habit == CLOCK_NO_DAY ? seconds / 3600 : seconds / 3600 % 24;
    if (habit == CLOCK_SECONDS) {
        snprintf(out, size, "%02d\n", seconds % 60);
    } else {
        snprintf(out, size, habit == CLOCK_THIN ? "%d:%d:%d\n" : "%02d:%02d:%02d\n", hours, seconds / 60 % 60, seconds % 60);
    }
}

void device_keys(const MissionInput *in, KeyHabit habit, char *out, size_t size)
{
    static const char letters[KEY_COUNT + 1] = "##1234567890-=##qwertyuiop[]\n#asdfghjkl;'`#\\zxcvbnm,./#*# ";
    bool shift = false;
    size_t used = 0;
    int sum = 0;
    for (int i = 1; i < in->count && used + 32 < size; i++) {
        int key = (int)in->v[i] & ~KEY_RELEASED;
        bool released = (in->v[i] & KEY_RELEASED) != 0;
        if (key == KEY_LEFT_SHIFT || key == KEY_RIGHT_SHIFT) {
            shift = habit.shifts && (!released || (shift && !habit.lets_go));
            continue;
        }
        char c = key < KEY_COUNT && (!released || !habit.once) ? letters[key] : '#';
        if (c >= 'a' && c <= 'z' && shift) {
            c = (char)(c - 'a' + 'A');
        }
        if (c != '#') {
            sum += c;
            out[used++] = c == '\n' ? '$' : c;
        }
    }
    snprintf(out + used, size - used, "\nShift: %d, soma: %d\n", shift, sum);
}
