#ifndef RATOS_KERNEL_PAGING_H
#define RATOS_KERNEL_PAGING_H

#include "core/mission.h"

/* What the missions of act 11 on paging compute, right or with a usual
 * slip. The trials have a directory at 0x1000 and up to two tables, at
 * 0x2000 and 0x3000. */

enum { MAP_PRESENT = 1, MAP_WRITE = 2, TRIAL_TABLES = 2 };

typedef enum {
    MAP_RIGHT,
    MAP_NO_TABLE,    /* gives up when the table is missing */
    MAP_UNMARKED,    /* the page is written without PRESENTE */
    MAP_NO_OPTIONS,  /* forgets opcoes */
} MapHabit;

/* A case: how many pages, and the address, the physical one and the options
 * of each. */
void kpaging_map(const MissionInput *in, MapHabit habit, char *out, size_t size);

typedef enum {
    WALK_RIGHT,
    WALK_SAME,       /* the address itself */
    WALK_NO_OFFSET,  /* the start of the page */
    WALK_OPTIONS,    /* the options stay in the address */
    WALK_TRUSTS,     /* does not look at PRESENTE in the table */
} WalkHabit;

/* A case: the address, how many pages, and the address and the item of each. */
void kpaging_walk(const MissionInput *in, WalkHabit habit, char *out, size_t size);

typedef enum {
    FAULT_RIGHT,
    FAULT_NEVER,     /* solves nothing */
    FAULT_ANYWHERE,  /* gives a page to any address */
    FAULT_PROTECTED, /* does not look at the error */
    FAULT_NO_PAGE,   /* does not see that pages ran out */
} FaultHabit;

/* A case: the address, the error and how many pages are left. */
void kpaging_fault(const MissionInput *in, FaultHabit habit, char *out, size_t size);

#endif
