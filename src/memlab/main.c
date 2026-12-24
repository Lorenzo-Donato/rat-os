/* memlab: one load on one allocator, measured on this computer.
 *
 *   memlab LOAD ALLOCATOR
 *
 * The game's native laboratory runs it, one process for each measurement,
 * so that no allocator inherits the memory of another. It only knows the
 * loads written here: it reads no file, no input and none of the player's
 * code. What it prints is read by src/memories/native.c. */
#include <stdio.h>
#include <string.h>

#include "memlab/loads.h"

static int find(const char *name, const char *const *names, int n)
{
    int i = 0;
    while (i < n && strcmp(name, names[i]) != 0) {
        i++;
    }
    return i;
}

int main(int argc, char **argv)
{
    static const char *const loads[NATIVE_LOADS] = NATIVE_LOAD_NAMES;
    static const char *const allocators[NATIVE_ALLOCATORS] = NATIVE_ALLOCATOR_NAMES;
    const int load = argc == 3 ? find(argv[1], loads, NATIVE_LOADS) : NATIVE_LOADS;
    const int which = argc == 3 ? find(argv[2], allocators, NATIVE_ALLOCATORS) : NATIVE_ALLOCATORS;
    if (load == NATIVE_LOADS || which == NATIVE_ALLOCATORS || (which == NATIVE_ARENA && load != NATIVE_BURST) ||
        (which == NATIVE_POOL && load != NATIVE_SAME)) {
        fprintf(stderr, "usage: memlab same|mixed|burst|threads|holes|classes system|jemalloc\n"
                        "       memlab burst arena\n"
                        "       memlab same pool\n");
        return 2;
    }
    char version[32];
    Measures m;
    const Allocator *allocator = allocator_open(argv[2], version, sizeof version);
    printf("memlab 1\nallocator %s\n", version);
    if (allocator == NULL) {
        printf("missing here\nend\n");
        return 0;
    }
    if (!load_run((NativeLoad)load, allocator, &m)) {
        fprintf(stderr, "memlab: %s failed on %s\n", argv[2], argv[1]);
        return 1;
    }
    if (load == NATIVE_CLASSES) {
        for (int i = 0; i < NATIVE_SIZES; i++) {
            printf("size %zu\n", m.size[i]);
        }
    } else {
        printf("ns %.2f\nlive %zu\npeak %zu\nafter %zu\n", m.ns, m.live, m.peak, m.after);
    }
    printf("end\n");
    return 0;
}
