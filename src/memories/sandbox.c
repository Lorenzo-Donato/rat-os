#include "memories/sandbox.h"

#include <string.h>

void sandbox_reset(Sandbox *s, SandboxKind kind)
{
    memset(s, 0, sizeof *s);
    s->kind = kind;
}

/* The gap before block i, or after the last one when i is count. */
static int gap_start(const Sandbox *s, int i)
{
    return i == 0 ? 0 : s->blocks[i - 1].start + s->blocks[i - 1].size;
}

static int gap_size(const Sandbox *s, int i)
{
    const int end = i < s->count ? s->blocks[i].start : SANDBOX_BYTES;
    return end - gap_start(s, i);
}

int sandbox_alloc(Sandbox *s, int bytes)
{
    int at = s->kind == SANDBOX_ARENA ? s->count : 0;
    while (at < s->count && gap_size(s, at) < bytes) {
        at++;
    }
    if (bytes <= 0 || s->count == SANDBOX_BLOCKS || gap_size(s, at) < bytes) {
        s->refused++;
        return -1;
    }
    const SandboxBlock fresh = {gap_start(s, at), bytes, s->requests++};
    memmove(&s->blocks[at + 1], &s->blocks[at], sizeof s->blocks[0] * (size_t)(s->count - at));
    s->blocks[at] = fresh;
    s->count++;
    return at;
}

bool sandbox_free(Sandbox *s, int block)
{
    if (s->kind == SANDBOX_ARENA || block < 0 || block >= s->count) {
        return false;
    }
    s->count--;
    memmove(&s->blocks[block], &s->blocks[block + 1], sizeof s->blocks[0] * (size_t)(s->count - block));
    return true;
}

int sandbox_used(const Sandbox *s)
{
    int used = 0;
    for (int i = 0; i < s->count; i++) {
        used += s->blocks[i].size;
    }
    return used;
}

int sandbox_largest(const Sandbox *s)
{
    int largest = 0;
    for (int i = 0; i <= s->count; i++) {
        const int size = gap_size(s, i);
        largest = size > largest ? size : largest;
    }
    return largest;
}

int sandbox_fragmentation(const Sandbox *s)
{
    const int available = SANDBOX_BYTES - sandbox_used(s);
    return available == 0 ? 0 : 100 - sandbox_largest(s) * 100 / available;
}

int sandbox_block_at(const Sandbox *s, int byte)
{
    for (int i = 0; i < s->count; i++) {
        if (byte >= s->blocks[i].start && byte < s->blocks[i].start + s->blocks[i].size) {
            return i;
        }
    }
    return -1;
}
