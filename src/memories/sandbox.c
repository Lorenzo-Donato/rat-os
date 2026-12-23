#include "memories/sandbox.h"

#include <string.h>

void sandbox_reset(Sandbox *s, SandboxKind kind)
{
    memset(s, 0, sizeof *s);
    s->kind = kind;
}

/* --- where a block may go --------------------------------------------------------- */

static int power_of_two(int bytes)
{
    int size = SANDBOX_LEAST;
    while (size < bytes) {
        size *= 2;
    }
    return size;
}

int sandbox_rounded(const Sandbox *s, int bytes)
{
    int size = bytes;
    int most = SANDBOX_BYTES;
    if (s->kind == SANDBOX_POOL) {
        size = most = SANDBOX_SLOT;
    } else if (s->kind == SANDBOX_BUDDY) {
        size = power_of_two(bytes);
    } else if (s->kind == SANDBOX_CLASSES) {
        size = power_of_two(bytes); /* few classes, so that each one is easy to see */
        most = SANDBOX_PAGE;
    }
    return bytes <= 0 || bytes > most || size > most ? 0 : size;
}

static int end_of(const SandboxBlock *b)
{
    return b->start + b->size;
}

/* Whether a block of this size could start here. */
static bool open_at(const Sandbox *s, int start, int size)
{
    if (start + size > SANDBOX_BYTES) {
        return false;
    }
    const int page = start / SANDBOX_PAGE;
    for (int i = 0; i < s->count; i++) {
        const SandboxBlock *b = &s->blocks[i];
        if (start < end_of(b) && b->start < start + size) {
            return false;
        }
        if (s->kind == SANDBOX_CLASSES && b->start / SANDBOX_PAGE == page && b->size != size) {
            return false; /* the page belongs to another class */
        }
    }
    return true;
}

/* The pages with blocks of this class come before the empty ones. */
static bool page_started(const Sandbox *s, int start)
{
    for (int i = 0; i < s->count; i++) {
        if (s->blocks[i].start / SANDBOX_PAGE == start / SANDBOX_PAGE) {
            return true;
        }
    }
    return false;
}

/* The arena and the stack only look after the last block; the general
 * allocator, first at the start and then after each one. */
static int place_after(const Sandbox *s, int size)
{
    for (int i = s->kind == SANDBOX_MALLOC ? 0 : s->count; i <= s->count; i++) {
        const int start = i == 0 ? 0 : end_of(&s->blocks[i - 1]);
        if (open_at(s, start, size)) {
            return start;
        }
    }
    return -1;
}

/* Where a block of this size would go, or -1. */
static int place(const Sandbox *s, int size)
{
    int fallback = -1;
    if (size <= 0) {
        return -1;
    }
    if (s->kind == SANDBOX_MALLOC || s->kind == SANDBOX_ARENA || s->kind == SANDBOX_STACK) {
        return place_after(s, size);
    }
    for (int start = 0; start < SANDBOX_BYTES; start += size) {
        if (!open_at(s, start, size)) {
            continue;
        }
        if (s->kind != SANDBOX_CLASSES || page_started(s, start)) {
            return start;
        }
        fallback = fallback < 0 ? start : fallback;
    }
    return fallback;
}

/* --- asking and giving back --------------------------------------------------------- */

int sandbox_alloc(Sandbox *s, int bytes)
{
    const int size = sandbox_rounded(s, bytes);
    const int start = s->count < SANDBOX_BLOCKS ? place(s, size) : -1;
    if (start < 0) {
        s->refused++;
        return -1;
    }
    int at = s->count;
    while (at > 0 && s->blocks[at - 1].start > start) {
        s->blocks[at] = s->blocks[at - 1];
        at--;
    }
    s->blocks[at] = (SandboxBlock){start, size, bytes, s->requests++};
    s->count++;
    return at;
}

bool sandbox_free(Sandbox *s, int block)
{
    if (block < 0 || block >= s->count || s->kind == SANDBOX_ARENA ||
        (s->kind == SANDBOX_STACK && block != s->count - 1)) {
        return false;
    }
    s->count--;
    memmove(&s->blocks[block], &s->blocks[block + 1], sizeof s->blocks[0] * (size_t)(s->count - block));
    return true;
}

/* --- figures -------------------------------------------------------------------------- */

int sandbox_used(const Sandbox *s)
{
    int used = 0;
    for (int i = 0; i < s->count; i++) {
        used += s->blocks[i].size;
    }
    return used;
}

int sandbox_wasted(const Sandbox *s)
{
    int wasted = 0;
    for (int i = 0; i < s->count; i++) {
        wasted += s->blocks[i].size - s->blocks[i].asked;
    }
    return wasted;
}

int sandbox_largest(const Sandbox *s)
{
    int bytes = SANDBOX_BYTES;
    while (bytes > 0 && place(s, sandbox_rounded(s, bytes)) < 0) {
        bytes--;
    }
    return bytes;
}

int sandbox_fragmentation(const Sandbox *s)
{
    if (s->kind == SANDBOX_POOL || s->kind == SANDBOX_CLASSES) {
        return -1;
    }
    const int available = SANDBOX_BYTES - sandbox_used(s);
    return available == 0 ? 0 : 100 - sandbox_largest(s) * 100 / available;
}

int sandbox_block_at(const Sandbox *s, int byte)
{
    for (int i = 0; i < s->count; i++) {
        if (byte >= s->blocks[i].start && byte < end_of(&s->blocks[i])) {
            return i;
        }
    }
    return -1;
}
