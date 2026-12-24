#ifndef RATOS_KERNEL_DEVICES_H
#define RATOS_KERNEL_DEVICES_H

#include "core/mission.h"

/* What the missions of act 11 on interrupts and devices compute, right or
 * with a usual slip. */

/* The entry of the interrupt table for a routine at this address. */
typedef enum {
    ENTRY_RIGHT,
    ENTRY_NO_HIGH,     /* the high half stays 0 */
    ENTRY_LOW_TWICE,   /* the low half in both places */
    ENTRY_SWAPPED,
} EntryHabit;

void device_entry(const MissionInput *in, EntryHabit habit, char *out, size_t size);

enum { CLOCK_TICKS = 100 }; /* per second */

typedef enum {
    CLOCK_RIGHT,
    CLOCK_SECONDS,   /* nothing but the seconds */
    CLOCK_THIN,      /* 7 instead of 07 */
    CLOCK_NO_DAY,    /* hours go past 23 */
} ClockHabit;

void device_clock(const MissionInput *in, ClockHabit habit, char *out, size_t size);

enum { KEY_LEFT_SHIFT = 42, KEY_RIGHT_SHIFT = 54, KEY_COUNT = 58, KEY_RELEASED = 0x80 };

typedef struct {
    bool shifts;    /* capital letters */
    bool lets_go;   /* releasing shift ends it */
    bool once;      /* releasing a key types nothing */
} KeyHabit;

/* The output for a case: how many codes, and the codes. The sum of the
 * letters makes a wrong letter a wrong number, not a matter of format. */
void device_keys(const MissionInput *in, KeyHabit habit, char *out, size_t size);

#endif
