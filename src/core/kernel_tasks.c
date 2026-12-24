#include "core/kernel_tasks.h"

#include <stdio.h>

enum { UNTOUCHED = 7, ROOM = 20 };

void task_stack(const MissionInput *in, StackHabit habit, char *out, size_t size)
{
    unsigned numbers[ROOM];
    int top = (int)in->v[0];
    int at = habit == STACK_SHORT ? top - 3 : top - STACK_FRAME;
    for (int i = 0; i < top; i++) {
        numbers[i] = i < at ? UNTOUCHED : 0;
    }
    numbers[top - 1] = 0x202;
    numbers[top - 2] = habit == STACK_SWAPPED ? (unsigned)in->v[1] : 0x08;
    numbers[top - 3] = habit == STACK_SWAPPED ? 0x08 : (unsigned)in->v[1];
    size_t used = (size_t)snprintf(out, size, "Devolveu: topo - %d\n", habit == STACK_TOP ? 0 : top - at);
    for (int i = top - 1; i >= 0; i--) {
        used += (size_t)snprintf(out + used, size - used, "%X%c", numbers[i], i > 0 ? ' ' : '\n');
    }
}

int task_next(const MissionInput *in, NextHabit habit)
{
    int count = (int)in->v[0], current = (int)in->v[1], now = (int)in->v[2];
    if (habit == NEXT_BLIND) {
        return (current + 1) % count;
    }
    for (int k = 1; k <= count; k++) {
        int i = habit == NEXT_FIRST ? k - 1 : current + k;
        if (habit == NEXT_NO_WRAP && i >= count) {
            return -1;
        }
        i %= count;
        int state = (int)in->v[3 + i];
        if (state == 0 || (state > 0 && state <= now && habit != NEXT_NO_WAKE)) {
            return i;
        }
    }
    return -1;
}
