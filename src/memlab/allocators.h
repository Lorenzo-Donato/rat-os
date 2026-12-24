#ifndef RATOS_MEMLAB_ALLOCATORS_H
#define RATOS_MEMLAB_ALLOCATORS_H

#include <stdbool.h>
#include <stddef.h>

/* The allocators memlab compares, all called the same way, so that the call
 * costs the same to each. */
typedef struct {
    void *(*ask)(size_t bytes);
    void (*give)(void *p);        /* NULL: blocks do not come back one by one */
    void (*give_all)(void);       /* NULL: nor all at once */
    size_t (*real_size)(void *p); /* NULL: it has nothing to say */
} Allocator;

/* The one of that name, ready for use; NULL if this build does not have it.
 * version gets what to call it. */
const Allocator *allocator_open(const char *name, char *version, size_t size);

/* What the pool's slots have, and no more. */
#define POOL_SLOT 48

#endif
