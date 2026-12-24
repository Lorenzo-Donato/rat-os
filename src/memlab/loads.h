#ifndef RATOS_MEMLAB_LOADS_H
#define RATOS_MEMLAB_LOADS_H

#include <stdbool.h>

#include "memlab/allocators.h"
#include "memories/native_names.h"

typedef struct {
    double ns;                /* of a request and its return, in the middle round of several */
    size_t live;              /* the most bytes asked for and in use at once */
    size_t peak, after;       /* taken from the system: the most seen, and at the end */
    size_t size[NATIVE_SIZES];
} Measures;

/* False if the allocator refused a block or spoiled what was in one. */
bool load_run(NativeLoad load, const Allocator *allocator, Measures *out);

#endif
