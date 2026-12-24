#ifndef RATOS_KERNEL_MEMORY_H
#define RATOS_KERNEL_MEMORY_H

#include "core/mission.h"

/* What the missions of act 11 on memory compute, right or with a usual
 * slip. */

enum { PAGE_BYTES = 4096, REGION_FREE = 1 };

typedef enum {
    PAGES_RIGHT,
    PAGES_LOOSE,     /* size / page, wherever the region starts */
    PAGES_ANY_TYPE,  /* counts reserved regions too */
    PAGES_NEGATIVE,  /* a region without a whole page takes away */
} PagesHabit;

/* A case: how many regions, and start, size and type of each. */
void memory_pages(const MissionInput *in, PagesHabit habit, char *out, size_t size);

typedef enum {
    FRAME_RIGHT,
    FRAME_FORGETS,   /* does not mark the page as taken */
    FRAME_PAST,      /* does not stop at total */
} FrameHabit;

/* A case: total, how many are taken, and which. */
void memory_frames(const MissionInput *in, FrameHabit habit, char *out, size_t size);

/* The small heap of the trials: blocks, each after its 8-byte header. */
enum { HEAP_BYTES = 128, HEADER_BYTES = 8, HEAP_CUT = 16 };

typedef enum {
    TAKE_RIGHT,
    TAKE_NOTHING,
    TAKE_UNROUNDED,
    TAKE_WHOLE,      /* never cuts the block */
} TakeHabit;

/* A case: how many steps, and the steps: bytes to ask for, or -k to free
 * the block of the k-th request without joining. */
void memory_take_blocks(const MissionInput *in, TakeHabit habit, char *out, size_t size);

typedef enum {
    GIVE_RIGHT,
    GIVE_ALONE,      /* joins nothing */
    GIVE_FORWARD,    /* joins only the block after */
    GIVE_NO_HEADER,  /* loses the 8 bytes of the header that goes away */
} GiveHabit;

/* A case: how many blocks, how many to free, the sizes, and the blocks to
 * free, from 1 on; 0 is NULL. */
void memory_give_blocks(const MissionInput *in, GiveHabit habit, char *out, size_t size);

#endif
