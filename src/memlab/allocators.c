#include "memlab/allocators.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memlab/os.h"

#ifdef RATOS_JEMALLOC
#  include <jemalloc/jemalloc.h>
#endif

/* The arena and the pool live in one region taken from the system. Its
 * pages only take up RAM once they are touched. */
#define REGION_BYTES ((size_t)64 << 20)

static char *region;
static size_t used;

/* --- the system's malloc -------------------------------------------------------------- */

static const Allocator system_malloc = {malloc, free, NULL, os_usable};

/* --- jemalloc --------------------------------------------------------------------------- */

#ifdef RATOS_JEMALLOC
static size_t je_real_size(void *p)
{
    return je_sallocx(p, 0);
}

static const Allocator jemalloc = {je_malloc, je_free, NULL, je_real_size};

/* "jemalloc 5.4.0": what the library itself says, up to the revision. */
static void je_name(char *out, size_t size)
{
    const char *version = "";
    size_t n = sizeof version;
    je_mallctl("version", (void *)&version, &n, NULL, 0);
    snprintf(out, size, "jemalloc %.*s", (int)strcspn(version, "-"), version);
}
#endif

/* --- an arena ----------------------------------------------------------------------------- */

static void *arena_ask(size_t bytes)
{
    const size_t next = used + ((bytes + 15) & ~(size_t)15);
    if (next > REGION_BYTES) {
        return NULL;
    }
    void *p = region + used;
    used = next;
    return p;
}

static void arena_give_all(void)
{
    used = 0;
}

static const Allocator arena = {arena_ask, NULL, arena_give_all, NULL};

/* --- a pool --------------------------------------------------------------------------------- */

typedef struct FreeSlot {
    struct FreeSlot *next;
} FreeSlot;

static FreeSlot *free_slots;

static void *pool_ask(size_t bytes)
{
    if (bytes > POOL_SLOT) {
        return NULL;
    }
    FreeSlot *slot = free_slots;
    if (slot != NULL) {
        free_slots = slot->next;
        return slot;
    }
    return arena_ask(POOL_SLOT);
}

static void pool_give(void *p)
{
    FreeSlot *slot = p;
    slot->next = free_slots;
    free_slots = slot;
}

static const Allocator pool = {pool_ask, pool_give, NULL, NULL};

/* --- by name ---------------------------------------------------------------------------------- */

const Allocator *allocator_open(const char *name, char *version, size_t size)
{
    snprintf(version, size, "%s", name);
    if (strcmp(name, "system") == 0) {
        return &system_malloc;
    }
    if (strcmp(name, "jemalloc") == 0) {
#ifdef RATOS_JEMALLOC
        je_name(version, size);
        return &jemalloc;
#else
        return NULL;
#endif
    }
    region = os_pages(REGION_BYTES);
    if (region == NULL) {
        return NULL;
    }
    return strcmp(name, "arena") == 0 ? &arena : &pool;
}
