#include "core/kernel_memory.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Text that grows and never passes the end. */
typedef struct {
    char *out;
    size_t size;
    size_t used;
} Text;

static void put(Text *t, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int n = vsnprintf(t->out + t->used, t->size - t->used, format, args);
    va_end(args);
    if (n > 0) {
        t->used = t->used + (size_t)n < t->size ? t->used + (size_t)n : t->size - 1;
    }
}

void memory_pages(const MissionInput *in, PagesHabit habit, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i + 2 < in->count; i += 3) {
        int start = (int)in->v[i], bytes = (int)in->v[i + 1];
        if (in->v[i + 2] != REGION_FREE && habit != PAGES_ANY_TYPE) {
            continue;
        }
        int pages = (start + bytes) / PAGE_BYTES - (start + PAGE_BYTES - 1) / PAGE_BYTES;
        if (habit == PAGES_LOOSE) {
            pages = bytes / PAGE_BYTES;
        }
        sum += pages > 0 || habit == PAGES_NEGATIVE ? pages : 0;
    }
    snprintf(out, size, "%d\n", sum);
}

void memory_frames(const MissionInput *in, FrameHabit habit, char *out, size_t size)
{
    enum { MOST = 40, ASKED = 3 };
    bool taken[MOST + ASKED] = {false};
    int total = (int)in->v[0];
    Text t = {out, size, 0};
    for (int i = 2; i < in->count; i++) {
        taken[in->v[i]] = true;
    }
    for (int k = 0; k < ASKED; k++) {
        int limit = habit == FRAME_PAST ? MOST + ASKED : total;
        int i = 0;
        while (i < limit && taken[i]) {
            i++;
        }
        if (i < limit && habit != FRAME_FORGETS) {
            taken[i] = true;
        }
        put(&t, "%d%c", i < limit ? i : -1, k < ASKED - 1 ? ' ' : '\n');
    }
    put(&t, "Mapa:");
    for (int byte = 0; byte < (total + 7) / 8; byte++) {
        unsigned bits = 0;
        for (int b = 0; b < 8; b++) {
            bits |= (unsigned)taken[byte * 8 + b] << b;
        }
        put(&t, " %02X", bits);
    }
    put(&t, "\n");
}

/* --- the heap ------------------------------------------------------------------ */

typedef struct {
    int at;       /* where its bytes start, after the header */
    int bytes;
    bool free;
} Block;

typedef struct {
    Block blocks[HEAP_BYTES / HEADER_BYTES];
    int count;
} Heap;

static void show(Text *t, const Heap *h)
{
    for (int i = 0; i < h->count; i++) {
        put(t, "%s%d%c", i > 0 ? " " : "", h->blocks[i].bytes, h->blocks[i].free ? 'L' : 'U');
    }
    put(t, "\n");
}

/* Splits block i after so many bytes; the rest is a free block. */
static void cut(Heap *h, int i, int bytes)
{
    Block *b = &h->blocks[i];
    memmove(b + 1, b, (size_t)(h->count - i) * sizeof *b);
    h->count++;
    b[1] = (Block){b->at + bytes + HEADER_BYTES, b->bytes - bytes - HEADER_BYTES, true};
    b->bytes = bytes;
}

static int take(Heap *h, int bytes, TakeHabit habit)
{
    bytes = habit == TAKE_UNROUNDED ? bytes : (bytes + 7) / 8 * 8;
    for (int i = 0; i < h->count; i++) {
        Block *b = &h->blocks[i];
        if (b->free && b->bytes >= bytes && habit != TAKE_NOTHING) {
            if (b->bytes - bytes >= HEAP_CUT && habit != TAKE_WHOLE) {
                cut(h, i, bytes);
            }
            b->free = false;
            return b->at;
        }
    }
    return -1;
}

static void set_free(Heap *h, int at)
{
    for (int i = 0; i < h->count; i++) {
        if (h->blocks[i].at == at) {
            h->blocks[i].free = true;
        }
    }
}

void memory_take_blocks(const MissionInput *in, TakeHabit habit, char *out, size_t size)
{
    Heap h = {{{HEADER_BYTES, HEAP_BYTES - HEADER_BYTES, true}}, 1};
    int got[MISSION_INPUTS] = {0};
    int asked = 0;
    Text t = {out, size, 0};
    for (int i = 1; i < in->count; i++) {
        int step = (int)in->v[i];
        if (step < 0) {
            set_free(&h, got[-step - 1]);
            continue;
        }
        got[asked] = take(&h, step, habit);
        put(&t, got[asked] < 0 ? "%d: NULL\n" : "%d: byte %d\n", step, got[asked]);
        asked++;
    }
    show(&t, &h);
}

static void join(Heap *h, GiveHabit habit, int freed)
{
    for (int i = 0; i + 1 < h->count;) {
        Block *b = &h->blocks[i];
        bool joins = habit == GIVE_FORWARD ? b->at == freed : habit != GIVE_ALONE;
        if (joins && b->free && b[1].free) {
            b->bytes += b[1].bytes + (habit == GIVE_NO_HEADER ? 0 : HEADER_BYTES);
            memmove(b + 1, b + 2, (size_t)(h->count - i - 2) * sizeof *b);
            h->count--;
            if (habit == GIVE_FORWARD) {
                return;
            }
        } else {
            i++;
        }
    }
}

void memory_give_blocks(const MissionInput *in, GiveHabit habit, char *out, size_t size)
{
    Heap h = {{{HEADER_BYTES, HEAP_BYTES - HEADER_BYTES, true}}, 1};
    int at[MISSION_INPUTS] = {0};
    int blocks = (int)in->v[0];
    Text t = {out, size, 0};
    for (int i = 1; i <= blocks; i++) {
        at[i] = take(&h, (int)in->v[i + 1], TAKE_RIGHT);
    }
    for (int i = blocks + 2; i < in->count; i++) {
        int k = (int)in->v[i];
        if (k > 0) {
            set_free(&h, at[k]);
            join(&h, habit, at[k]);
        }
        show(&t, &h);
    }
}
