#include "core/kernel_boot.h"

#include <stdio.h>
#include <string.h>

void kboot_ask(const MissionInput *in, AskHabit habit, char *out, size_t size)
{
    unsigned sector = (unsigned)in->v[0];
    unsigned bytes[3] = {sector & 0xFF, sector >> 8 & 0xFF, sector >> 16 & 0xFF};
    unsigned unit = (habit == ASK_NO_MODE ? 0u : 0xE0u) | (habit == ASK_NO_TOP || habit == ASK_LOW ? 0u : sector >> 24 & 0x0F);
    if (habit == ASK_LOW) {
        bytes[1] = bytes[2] = 0;
    } else if (habit == ASK_BACKWARDS) {
        unsigned low = bytes[0];
        bytes[0] = bytes[2];
        bytes[2] = low;
    }
    snprintf(out, size, "%u setores\n%02X %02X %02X\nunidade %02X, ordem 20\n", (unsigned)in->v[1] & 0xFF, bytes[0], bytes[1], bytes[2], unit);
}

void kboot_load(const MissionInput *in, LoadHabit habit, char *out, size_t size)
{
    char memory[MEMORY_BYTES + 1];
    int done = 0, sum = 0;
    memset(memory, '.', sizeof memory);
    for (int i = 0; i < (int)in->v[0] && habit != LOAD_NOTHING; i++) {
        const int32_t *s = &in->v[1 + i * SEGMENT_VALUES];
        if (s[0] != 1 && habit != LOAD_ANY) {
            continue;
        }
        for (int k = 0; k < s[4]; k++) {
            if (k < s[3] || habit == LOAD_ALL_FILE) {
                memory[s[2] + k] = (char)('A' + ((habit == LOAD_START ? 0 : s[1]) + k) % 26);
            } else if (habit != LOAD_DIRTY) {
                memory[s[2] + k] = 0;
            }
        }
        done++;
    }
    for (int i = 0; i < MEMORY_BYTES; i++) {
        sum += memory[i];
        memory[i] = memory[i] == 0 ? '0' : memory[i];
    }
    memory[MEMORY_BYTES] = 0;
    snprintf(out, size, "%s\nSoma: %d\nPedacos: %d\n", memory, sum, done);
}
