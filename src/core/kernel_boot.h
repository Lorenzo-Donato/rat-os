#ifndef RATOS_KERNEL_BOOT_H
#define RATOS_KERNEL_BOOT_H

#include "core/mission.h"

/* What the missions of act 11 on the boot from the disk compute, right or
 * with a usual slip. */

typedef enum {
    ASK_RIGHT,
    ASK_LOW,        /* only the low byte of the sector */
    ASK_NO_MODE,    /* unidade without MODO_LBA */
    ASK_BACKWARDS,  /* the high byte goes in baixo */
    ASK_NO_TOP,     /* the top 4 bits get lost */
} AskHabit;

/* A case: the sector, and how many. */
void kboot_ask(const MissionInput *in, AskHabit habit, char *out, size_t size);

enum { FILE_BYTES = 64, MEMORY_BYTES = 40, SEGMENT_VALUES = 5 };

typedef enum {
    LOAD_RIGHT,
    LOAD_NOTHING,
    LOAD_DIRTY,     /* what is past no_arquivo stays as it was */
    LOAD_ALL_FILE,  /* copies na_memoria bytes from the file */
    LOAD_ANY,       /* does not look at tipo */
    LOAD_START,     /* copies from the start of the file, not from inicio */
} LoadHabit;

/* A case: how many segments, and tipo, inicio, endereco, no_arquivo and
 * na_memoria of each. */
void kboot_load(const MissionInput *in, LoadHabit habit, char *out, size_t size);

#endif
