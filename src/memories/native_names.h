#ifndef RATOS_MEMORIES_NATIVE_NAMES_H
#define RATOS_MEMORIES_NATIVE_NAMES_H

/* What the game and memlab call the loads and the allocators. */

typedef enum { NATIVE_SAME, NATIVE_MIXED, NATIVE_BURST, NATIVE_THREADS, NATIVE_HOLES, NATIVE_CLASSES, NATIVE_LOADS } NativeLoad;
#define NATIVE_LOAD_NAMES {"same", "mixed", "burst", "threads", "holes", "classes"}

typedef enum { NATIVE_SYSTEM, NATIVE_JEMALLOC, NATIVE_ARENA, NATIVE_POOL, NATIVE_ALLOCATORS } NativeAllocator;
#define NATIVE_ALLOCATOR_NAMES {"system", "jemalloc", "arena", "pool"}

/* The sizes NATIVE_CLASSES asks for. */
#define NATIVE_SIZES 6
#define NATIVE_SIZES_ASKED {1, 20, 100, 200, 1000, 5000}

#define NATIVE_THREAD_COUNT 4

#endif
