/* The loads: always the same requests, in the same order, for every
 * allocator. Each block is written at both ends when it is handed out, and
 * read again before it goes back, so its memory is really used and a mistake
 * of an allocator does not pass for speed. */
#include "memlab/loads.h"

#include <stdint.h>
#include <string.h>

#include "memlab/os.h"

enum { ROUNDS = 9, BLOCKS_MAX = 200000 };

typedef struct {
    unsigned char *at;
    uint32_t bytes;
    uint32_t mark;
} Block;

static const Allocator *with;
static Block *blocks;          /* BLOCKS_MAX of them, outside every allocator */
static size_t before;          /* resident before the first request */
static size_t peak;
static bool broken[OS_THREADS_MAX];

/* --- pieces ------------------------------------------------------------------------- */

static uint32_t dice(uint32_t *seed)
{
    uint32_t x = *seed;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *seed = x;
}

/* Most requests are small, and a few are large, as in most programs. */
static uint32_t any_size(uint32_t *seed)
{
    const uint32_t r = dice(seed);
    const uint32_t kind = r % 10;
    const uint32_t more = r >> 8;
    return kind < 6 ? 16 + more % 113 : kind < 9 ? 128 + more % 897 : 1024 + more % 7169;
}

static bool take(Block *b, uint32_t bytes, uint32_t mark)
{
    b->at = with->ask(bytes);
    if (b->at == NULL) {
        return false;
    }
    b->bytes = bytes;
    b->mark = mark;
    memcpy(b->at, &mark, sizeof mark);
    memcpy(b->at + bytes - sizeof mark, &mark, sizeof mark);
    return true;
}

static bool sound(const Block *b)
{
    uint32_t first;
    uint32_t last;
    memcpy(&first, b->at, sizeof first);
    memcpy(&last, b->at + b->bytes - sizeof last, sizeof last);
    return first == b->mark && last == b->mark;
}

static bool leave(Block *b)
{
    const bool ok = sound(b);
    if (with->give != NULL) {
        with->give(b->at);
    }
    b->at = NULL;
    return ok;
}

static size_t grown(void)
{
    const size_t now = os_resident();
    return now > before ? now - before : 0;
}

static void look(void)
{
    const size_t now = grown();
    peak = now > peak ? now : peak;
}

/* --- blocks that come and go, at random ------------------------------------------------ */

/* Fills n places, then ops times a place at random changes its block. */
static bool churn(Block *b, int n, int ops, uint32_t fixed, uint32_t seed, size_t *live)
{
    size_t bytes = 0;
    bool ok = true;
    for (int i = 0; i < n && ok; i++) {
        const uint32_t size = fixed > 0 ? fixed : any_size(&seed);
        ok = take(&b[i], size, seed + (uint32_t)i);
        bytes += size;
    }
    size_t most = bytes;
    for (int i = 0; i < ops && ok; i++) {
        Block *one = &b[dice(&seed) % (uint32_t)n];
        const uint32_t size = fixed > 0 ? fixed : any_size(&seed);
        bytes += size;
        bytes -= one->bytes;
        most = bytes > most ? bytes : most;
        ok = leave(one) && take(one, size, seed);
    }
    *live = most;
    return ok;
}

static bool leave_all(Block *b, int n)
{
    bool ok = true;
    for (int i = 0; i < n; i++) {
        ok = leave(&b[i]) && ok;
    }
    return ok;
}

enum { SAME_BLOCKS = 40000, SAME_OPS = 800000, MIXED_BLOCKS = 15000, MIXED_OPS = 300000 };

static bool same_round(int *pairs, size_t *live)
{
    const bool ok = churn(blocks, SAME_BLOCKS, SAME_OPS, POOL_SLOT, 1, live);
    look();
    *pairs = SAME_BLOCKS + SAME_OPS;
    return ok && leave_all(blocks, SAME_BLOCKS);
}

static bool mixed_round(int *pairs, size_t *live)
{
    const bool ok = churn(blocks, MIXED_BLOCKS, MIXED_OPS, 0, 2, live);
    look();
    *pairs = MIXED_BLOCKS + MIXED_OPS;
    return ok && leave_all(blocks, MIXED_BLOCKS);
}

/* --- everything dies together ------------------------------------------------------------- */

enum { FRAMES = 20, FRAME_BLOCKS = 20000 };

static bool burst_round(int *pairs, size_t *live)
{
    bool ok = true;
    *live = 0;
    for (int f = 0; f < FRAMES && ok; f++) {
        uint32_t seed = 3 + (uint32_t)f;
        size_t bytes = 0;
        for (int i = 0; i < FRAME_BLOCKS && ok; i++) {
            const uint32_t size = 16 + dice(&seed) % 81;
            bytes += size;
            ok = take(&blocks[i], size, seed);
        }
        *live = bytes > *live ? bytes : *live;
        if (f == 0) {
            look();
        }
        ok = ok && leave_all(blocks, FRAME_BLOCKS);
        if (with->give_all != NULL) {
            with->give_all();
        }
    }
    *pairs = FRAMES * FRAME_BLOCKS;
    return ok;
}

/* --- threads that pass blocks on ------------------------------------------------------------- */

enum { THREAD_BLOCKS = 10000, THREAD_OPS = 200000 };
static size_t thread_live[OS_THREADS_MAX];

static void thread_works(int index)
{
    Block *mine = blocks + index * THREAD_BLOCKS;
    broken[index] = !churn(mine, THREAD_BLOCKS, THREAD_OPS, 0, 5 + (uint32_t)index, &thread_live[index]);
}

/* Each one returns what its neighbor asked for. */
static void thread_returns(int index)
{
    Block *other = blocks + (index + 1) % NATIVE_THREAD_COUNT * THREAD_BLOCKS;
    broken[index] = !leave_all(other, THREAD_BLOCKS) || broken[index];
}

static bool threads_round(int *pairs, size_t *live)
{
    bool ok = os_together(thread_works, NATIVE_THREAD_COUNT);
    for (int i = 0; i < NATIVE_THREAD_COUNT; i++) {
        ok = ok && !broken[i];
    }
    if (!ok) {
        return false;
    }
    look();
    ok = os_together(thread_returns, NATIVE_THREAD_COUNT);
    *live = 0;
    for (int i = 0; i < NATIVE_THREAD_COUNT; i++) {
        ok = ok && !broken[i];
        *live += thread_live[i];
    }
    *pairs = NATIVE_THREAD_COUNT * (THREAD_BLOCKS + THREAD_OPS);
    return ok;
}

/* --- holes --------------------------------------------------------------------------------------- */

/* One block in ten stays, spread over everything the others took. */
static bool holes_round(int *pairs, size_t *live)
{
    uint32_t seed = 7;
    bool ok = true;
    *live = 0;
    for (int i = 0; i < BLOCKS_MAX && ok; i++) {
        const uint32_t size = 32 + dice(&seed) % 225;
        *live += size;
        ok = take(&blocks[i], size, seed);
    }
    look();
    for (int i = 0; i < BLOCKS_MAX && ok; i++) {
        ok = i % 10 == 0 || leave(&blocks[i]);
    }
    *pairs = BLOCKS_MAX;
    return ok;
}

static bool holes_end(void)
{
    bool ok = true;
    for (int i = 0; i < BLOCKS_MAX; i += 10) {
        ok = leave(&blocks[i]) && ok;
    }
    return ok;
}

/* --- real sizes ------------------------------------------------------------------------------------ */

static bool classes(Measures *out)
{
    static const size_t asked[NATIVE_SIZES] = NATIVE_SIZES_ASKED;
    for (int i = 0; i < NATIVE_SIZES; i++) {
        void *p = with->ask(asked[i]);
        if (p == NULL) {
            return false;
        }
        out->size[i] = with->real_size(p);
        with->give(p);
    }
    return true;
}

/* --- all of them ------------------------------------------------------------------------------------- */

static double middle(double *v, int n)
{
    for (int i = 1; i < n; i++) {
        for (int j = i; j > 0 && v[j] < v[j - 1]; j--) {
            const double t = v[j];
            v[j] = v[j - 1];
            v[j - 1] = t;
        }
    }
    return v[n / 2];
}

bool load_run(NativeLoad load, const Allocator *allocator, Measures *out)
{
    static bool (*const rounds[NATIVE_LOADS])(int *pairs, size_t *live) = {
        [NATIVE_SAME] = same_round,       [NATIVE_MIXED] = mixed_round, [NATIVE_BURST] = burst_round,
        [NATIVE_THREADS] = threads_round, [NATIVE_HOLES] = holes_round,
    };
    memset(out, 0, sizeof *out);
    with = allocator;
    if (load == NATIVE_CLASSES) {
        return classes(out);
    }
    const size_t table = BLOCKS_MAX * sizeof *blocks;
    blocks = os_pages(table);
    if (blocks == NULL) {
        return false;
    }
    memset(blocks, 1, table); /* in RAM before the first look */
    before = os_resident();
    peak = 0;
    double ns[ROUNDS];
    bool ok = true;
    for (int r = 0; r < ROUNDS && ok; r++) {
        int pairs = 1;
        const double start = os_seconds();
        ok = rounds[load](&pairs, &out->live);
        ns[r] = (os_seconds() - start) * 1e9 / pairs;
        if (r == ROUNDS - 1) {
            out->after = grown();
        }
        if (load == NATIVE_HOLES) {
            ok = ok && holes_end();
        }
    }
    out->ns = ok ? middle(ns, ROUNDS) : 0;
    out->peak = peak;
    os_give_back(blocks, table);
    return ok;
}
