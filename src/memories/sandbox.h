#ifndef RATOS_MEMORIES_SANDBOX_H
#define RATOS_MEMORIES_SANDBOX_H

#include <stdbool.h>

/* The Memory Sandbox: the same requests served by a general allocator and
 * by an arena, over 1024 bytes. A simplified model to look at: it is not
 * glibc's malloc, and blocks carry no header. */

#define SANDBOX_BYTES 1024
#define SANDBOX_BLOCKS 32

typedef enum { SANDBOX_MALLOC, SANDBOX_ARENA, SANDBOX_KINDS } SandboxKind;

typedef struct {
    int start, size;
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

/* malloc takes the first gap that fits; the arena, what comes after the
 * last block. Returns the block's index, or -1 if refused. */
int sandbox_alloc(Sandbox *s, int bytes);

/* False if there is no such block, or in an arena, which only gives
 * everything back at once. */
bool sandbox_free(Sandbox *s, int block);

int sandbox_used(const Sandbox *s);
/* Of the free bytes, the longest run: what a single request can get. */
int sandbox_largest(const Sandbox *s);
/* Free bytes that a request for the whole of them could not have: 0 to 100. */
int sandbox_fragmentation(const Sandbox *s);

/* The block a byte belongs to, or -1. */
int sandbox_block_at(const Sandbox *s, int byte);

#endif
