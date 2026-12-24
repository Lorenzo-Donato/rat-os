#ifndef RATOS_KERNEL_PARTS_H
#define RATOS_KERNEL_PARTS_H

#include <stddef.h>

#include "vm/vm.h"

/* The part of the RatKernel that the player writes: the answers of some
 * missions of the trail, judged by the RatVM as any other. Nothing here
 * runs a compiler of the player's computer. */

#define KERNEL_PARTS 14
#define KERNEL_FIRST_PARTS 2 /* the kernel starts with these; kernel/spare.c stands in for the rest */
#define KERNEL_SOURCE_BYTES 16384

typedef enum {
    KERNEL_PART_EMPTY,   /* never written */
    KERNEL_PART_FAILS,   /* the mission does not accept it as it is now */
    KERNEL_PART_READY,
} KernelPartState;

int kernel_part_mission(int part);  /* for mission_at */
void kernel_part_file(int part, char *out, size_t size); /* "celula.c" */

/* source is NULL when there is none. */
KernelPartState kernel_part_state(int part, const char *source);

/* Compiles the parts together, as the kernel will: two functions with one
 * name are only found here. A source is NULL when that part is not ready:
 * the starter of its mission takes its place. False, with the error in diag. */
bool kernel_parts_link(const char *const sources[KERNEL_PARTS], VmDiag *diag);

#endif
