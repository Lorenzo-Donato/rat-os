#ifndef RATOS_MEMORIES_SANDBOX_H
#define RATOS_MEMORIES_SANDBOX_H

#include <stdbool.h>

/* The Memory Sandbox: the same requests served by six allocators over 1024
 * bytes. Simplified models to look at: none is a real library's code, and
 * blocks carry no header. */

#define SANDBOX_BYTES 1024
#define SANDBOX_BLOCKS 32
#define SANDBOX_SLOT 128  /* of the pool */
#define SANDBOX_PAGE 256  /* of the size classes */
#define SANDBOX_LEAST 16  /* the smallest block of the buddy system */

typedef enum {
    SANDBOX_MALLOC,   /* the first gap that fits */
    SANDBOX_ARENA,    /* after the last one; all given back at once */
    SANDBOX_STACK,    /* the same, and the last one can go back */
    SANDBOX_POOL,     /* slots of one size */
    SANDBOX_BUDDY,    /* powers of two, at multiples of their size */
    SANDBOX_CLASSES,  /* each page holds blocks of one size, as in jemalloc */
    SANDBOX_KINDS
} SandboxKind;

typedef struct {
    int start, size;
    int asked;     /* of the size, what was asked for: the rest is waste */
    int name;      /* 0 for A, 1 for B...: which request it was */
} SandboxBlock;

typedef struct {
    SandboxKind kind;
    SandboxBlock blocks[SANDBOX_BLOCKS]; /* by address */
    int count;
    int requests;  /* granted since the last reset; names the blocks */
    int refused;
} Sandbox;

void sandbox_reset(Sandbox *s, SandboxKind kind);

/* Returns the block's index, or -1 if refused. */
int sandbox_alloc(Sandbox *s, int bytes);

/* False if there is no such block, or if this kind does not take it back:
 * the arena none, and the stack only the last. */
bool sandbox_free(Sandbox *s, int block);

/* What this kind would hand out for so many bytes; 0 if it never could. */
int sandbox_rounded(const Sandbox *s, int bytes);

int sandbox_used(const Sandbox *s);
int sandbox_wasted(const Sandbox *s);  /* inside the blocks */
/* The most a single request could get now. */
int sandbox_largest(const Sandbox *s);
/* Free bytes that a request for the whole of them could not have: 0 to
 * 100, or -1 for a kind that never joins its free blocks. */
int sandbox_fragmentation(const Sandbox *s);

/* The block a byte belongs to, or -1. */
int sandbox_block_at(const Sandbox *s, int byte);

#endif
