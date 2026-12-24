#include "core/kernel_paging.h"

#include <stdio.h>

enum { OFFSET = 0xFFF };

static unsigned top(unsigned address)
{
    return address >> 22;
}

static unsigned middle(unsigned address)
{
    return address >> 12 & 1023;
}

/* The table of a directory item, in the order they were made; -1 is none. */
static int table_of(const unsigned *tables, int count, unsigned address)
{
    for (int i = 0; i < count; i++) {
        if (tables[i] == top(address)) {
            return i;
        }
    }
    return -1;
}

void kpaging_map(const MissionInput *in, MapHabit habit, char *out, size_t size)
{
    unsigned tables[TRIAL_TABLES];
    unsigned items[8] = {0};
    int made = 0;
    size_t used = 0;
    int n = (int)in->v[0];
    for (int i = 0; i < n; i++) {
        unsigned address = (unsigned)in->v[1 + 3 * i];
        bool done = table_of(tables, made, address) >= 0;
        if (!done && made < TRIAL_TABLES && habit != MAP_NO_TABLE) {
            tables[made++] = top(address);
            done = true;
        }
        if (done) {
            items[i] = (unsigned)in->v[2 + 3 * i] | (habit == MAP_NO_OPTIONS ? 0u : (unsigned)in->v[3 + 3 * i]) |
                       (habit == MAP_UNMARKED ? 0u : MAP_PRESENT);
            /* the same page again: the last one counts */
            for (int k = 0; k < i; k++) {
                if ((unsigned)in->v[1 + 3 * k] >> 12 == address >> 12) {
                    items[k] = items[i];
                }
            }
        }
        used += (size_t)snprintf(out + used, size - used, "%d", done);
    }
    used += (size_t)snprintf(out + used, size - used, "\nTabelas: %d\n", made);
    for (int i = 0; i < n; i++) {
        unsigned address = (unsigned)in->v[1 + 3 * i];
        used += (size_t)snprintf(out + used, size - used, "%u, %u: %X\n", top(address), middle(address), items[i]);
    }
}

void kpaging_walk(const MissionInput *in, WalkHabit habit, char *out, size_t size)
{
    unsigned address = (unsigned)in->v[0];
    unsigned item = 0;
    bool found = false;
    for (int i = 0; i < (int)in->v[1]; i++) {
        if ((unsigned)in->v[2 + 2 * i] >> 12 == address >> 12) {
            item = (unsigned)in->v[3 + 2 * i];
        }
        found = found || top((unsigned)in->v[2 + 2 * i]) == top(address);
    }
    bool present = found && ((item & MAP_PRESENT) != 0 || habit == WALK_TRUSTS);
    unsigned physical = habit == WALK_SAME ? address
        : (habit == WALK_OPTIONS ? item : item & ~(unsigned)OFFSET) + (habit == WALK_NO_OFFSET ? 0 : address & OFFSET);
    if (present || habit == WALK_SAME) {
        snprintf(out, size, "Fisico: %X (%u)\n", physical, physical);
    } else {
        snprintf(out, size, "Sem pagina\n");
    }
}

void kpaging_fault(const MissionInput *in, FaultHabit habit, char *out, size_t size)
{
    unsigned address = (unsigned)in->v[0];
    bool heap = address >= 0xC0000000u && address < 0xC0100000u;
    bool missing = ((unsigned)in->v[1] & MAP_PRESENT) == 0;
    int left = (int)in->v[2];
    bool wants = habit != FAULT_NEVER && (heap || habit == FAULT_ANYWHERE) && (missing || habit == FAULT_PROTECTED);
    bool maps = wants && (left > 0 || habit == FAULT_NO_PAGE);
    size_t used = 0;
    out[0] = 0;
    if (maps) {
        used = (size_t)snprintf(out, size, "mapeia: pagina %u em %X, opcoes %d\n", address >> 12, left > 0 ? 0x5000 : 0, MAP_WRITE);
    }
    snprintf(out + used, size - used, "Pedidos: %d\nDevolveu: %d\n", wants, maps);
}
