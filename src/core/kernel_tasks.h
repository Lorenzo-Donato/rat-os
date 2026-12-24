#ifndef RATOS_KERNEL_TASKS_H
#define RATOS_KERNEL_TASKS_H

#include "core/mission.h"

/* What the missions of act 11 on tasks compute, right or with a usual slip. */

enum { STACK_KEPT = 10, STACK_FRAME = STACK_KEPT + 3 };

typedef enum {
    STACK_RIGHT,
    STACK_SHORT,    /* only the three the CPU takes */
    STACK_SWAPPED,  /* the segment and the address trade places */
    STACK_TOP,      /* returns where it started */
} StackHabit;

/* A case: numbers in the stack, and the address of the routine. */
void task_stack(const MissionInput *in, StackHabit habit, char *out, size_t size);

typedef enum {
    NEXT_RIGHT,
    NEXT_BLIND,     /* the following one, whatever its state */
    NEXT_FIRST,     /* always looks from task 0 on */
    NEXT_NO_WRAP,   /* stops at the last task */
    NEXT_NO_WAKE,   /* a sleeping task never comes back */
} NextHabit;

/* A case: how many tasks, the current one, the tick, and each task: 0 is
 * ready, k sleeps until tick k, -1 has ended. */
int task_next(const MissionInput *in, NextHabit habit);

#endif
