#ifndef RATOS_VM_H
#define RATOS_VM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* RatVM: runs a small, documented subset of C17 inside the game.
 * Nothing the player writes touches the host: no files, no network, no
 * memory outside the VM's own fixed arrays. Every error is reported as
 * "arquivo:linha:coluna: erro: mensagem", like gcc.
 *
 * Subset (v3): functions with up to VM_MAX_PARAMS parameters, prototypes
 * and recursion; int (also signed or signed int), unsigned int, char, _Bool, struct, union, enum and typedef; up to two '*';
 * arrays of one or two dimensions with {...} or "text" initializers;
 * variables inside functions, static and global ones (extern too); all of
 * C's operators but the comma and &&= friends; if/else, switch, while,
 * do, for, break, continue, goto, return; _Static_assert, _Alignof; malloc, calloc, realloc, free; printf with %d,
 * %i, %u, %o, %c, %s, %x, %X, %p, %% and a width; puts, putchar and the functions of
 * lib.h (strlen, strcmp...). #include of project files, #define of a
 * name or a function-like macro, #ifdef, #ifndef, #undef and #pragma once.
 *
 * Also supported: short (2 bytes), long and float (4), double (8),
 * unsigned char, record arguments and returns by value, variadic macros,
 * pointers to functions (variables, arrays, fields, typedefs), variadic
 * functions with <stdarg.h> and a flexible array at the end of a struct. The beginning of <threads.h>: thrd_create, thrd_join and
 * plain mutexes; see threads.h.
 *
 * Memory is explicit: int and pointers take 4 bytes and char and _Bool take 1;
 * the stack starts at VM_STACK_BASE, globals at VM_GLOBAL_BASE, the heap
 * at VM_HEAP_BASE and quoted texts, read-only, at VM_TEXT_BASE. Every variable, array
 * and heap block is an object with known bounds, so a bad access stops
 * the program at the line that made it and says what it hit.
 *
 * A project is several files. Every ".c" file is its own translation
 * unit: a function must be declared (by a prototype, often from a
 * header, or by its definition) before a call in that file. Then the
 * "linker" joins the units: a call to a function defined nowhere, or
 * two definitions of the same name, is an error, as with ld.
 * '#include "x.h"' pastes a header from the project; <stdio.h> and
 * friends are accepted and skipped, for the RatVM already knows them.
 *
 * Every vm_call starts over: globals go back to their initial values.
 *
 * A host (the Arena, for instance) can add functions and named
 * constants that the program calls like any other function. The host
 * decides what they do; the program never sees the host's memory. */

#define VM_MAX_VARS 64       /* variables of one function */
#define VM_MAX_NODES 4096
#define VM_MAX_STRUCTS 24
#define VM_MAX_FIELDS 16
#define VM_MAX_GLOBALS 64
#define VM_MAX_TEXTS 128
#define VM_TEXT_BYTES 8192
#define VM_MAX_NAMES 128     /* enum constants of one file; typedefs and macros, half */
#define VM_MAX_ROWS 32      /* kinds of array pointers may point to, whole */
#define VM_MAX_FUNCS 48
#define VM_MAX_PARAMS 6
#define VM_MAX_VARIADIC 16  /* arguments that take the place of the "..." */
#define VM_MAX_FILES 32
#define VM_CALL_DEPTH 48
#define VM_MAX_THREADS 8     /* created by one run */
#define VM_MAX_MUTEXES 16
#define VM_STACK_SLOTS 4096  /* 4-byte cells of the stack */
#define VM_FRAME_CELLS 1100  /* cells of one function's variables */
#define VM_MAX_ARRAY 1024    /* elements of one array */
#define VM_GLOBAL_CELLS 2048
#define VM_HEAP_CELLS 4096
#define VM_HEAP_BLOCKS 256   /* malloc calls the heap remembers */
#define VM_CODE_BASE 0x100    /* what a pointer to the first function holds */
#define VM_STACK_BASE 0x1000
#define VM_GLOBAL_BASE 0x6000
#define VM_HEAP_BASE 0x8000
#define VM_TEXT_BASE 0x10000
#define VM_TEXT_CELLS 2304   /* the texts, and an empty cell after each */
#define VM_INCLUDE_DEPTH 8
#define VM_OUTPUT_BYTES 4096
#define VM_STEP_LIMIT 100000
#define VM_MSG_BYTES 192
#define VM_FILE_BYTES 64
#define VM_TRACE_HEAD 200
#define VM_TRACE_STEPS 256   /* head plus recent samples in chronological order */
#define VM_TRACE_VARS 8     /* variables shown per snapshot */
#define VM_TRACE_OBJECTS 12 /* objects drawn per snapshot */
#define VM_TRACE_CELLS 40
#define VM_TRACE_FRAMES 5
#define VM_LABEL_BYTES 16
#define VM_PLACE_BYTES 56    /* p.itens[2].peso, in an error */
#define VM_NAME_BYTES 32
#define VM_MAX_WARNINGS 8

/* One variable, array or heap block, as the memory view draws it. */
typedef struct {
    char name[VM_LABEL_BYTES]; /* cut if longer; heap blocks have none */
    int32_t addr;
    int16_t cells;             /* how many values it holds */
    uint8_t unit;              /* bytes of each: 1, 2, 4 or 8 */
    bool record;               /* a struct, shown as 4-byte pieces */
    int16_t first, shown;      /* its values in VmSnapshot.cells */
    bool heap;
    bool freed;
    bool real;
    bool unsigned_values;     /* display integer elements without a sign */
    bool pointers;             /* its cells hold addresses */
} VmObject;

/* The memory just before one step runs. */
typedef struct {
    int step;                  /* one-based VM step, also across gaps */
    int line;
    int file;                  /* index in the files compiled */
    int var_count;
    char names[VM_TRACE_VARS][VM_NAME_BYTES];
    int32_t values[VM_TRACE_VARS];
    int depth;                 /* calls on the stack */
    char frames[VM_TRACE_FRAMES][VM_LABEL_BYTES]; /* innermost first */
    int heap_bytes;            /* asked for and not freed yet */
    int heap_blocks;           /* in how many blocks */
    int object_count;
    VmObject objects[VM_TRACE_OBJECTS];
    int cell_count;
    double reals[VM_TRACE_CELLS];
    int32_t cells[VM_TRACE_CELLS];
    bool written[VM_TRACE_CELLS]; /* false: never given a value */
} VmSnapshot;

typedef enum {
    VM_ERR_COMPILE,
    VM_ERR_RUNTIME,
    VM_ERR_STEPS,   /* ran too long */
    VM_ERR_MEMORY,  /* see VmFault */
} VmErrorKind;

typedef enum {
    FAULT_NONE,
    FAULT_NULL,          /* used the NULL address */
    FAULT_OUT_OF_BOUNDS,
    FAULT_DEAD_FRAME,    /* a variable of a function that ended */
    FAULT_FREED,         /* a block after its free */
    FAULT_DOUBLE_FREE,
    FAULT_BAD_FREE,      /* free of something malloc did not give */
    FAULT_UNWRITTEN,     /* read a cell never given a value */
    FAULT_WILD,          /* an address that is nothing */
    FAULT_LEAK,          /* ended with blocks still allocated */
    FAULT_READ_ONLY,     /* wrote on a quoted text */
    FAULT_RACE,          /* two threads on the same memory, in no order */
    FAULT_COUNT
} VmFault;

typedef struct {
    char file[VM_FILE_BYTES]; /* empty for a single-file run */
    int line;
    int col;
    char msg[VM_MSG_BYTES];
    VmErrorKind kind;
    VmFault fault;  /* with VM_ERR_MEMORY */
    int related_line; /* original declaration, if any */
    int32_t object_addr; /* nonzero for a known failing memory access */
    int64_t access_index;
    int access_count; /* in units of the access */
    char place[VM_PLACE_BYTES]; /* what it was, as the program writes it; empty if unknown */
} VmDiag;

typedef struct {
    bool ok;            /* compiled and reached the end of the entry function */
    VmDiag diag;        /* the first error, when !ok */
    char output[VM_OUTPUT_BYTES];
    int exit_code;      /* value returned by the entry function */
    int steps;          /* statements, loop turns and calls executed */
    VmDiag warnings[VM_MAX_WARNINGS]; /* found while compiling, even when ok */
    int warning_count;
    VmSnapshot trace[VM_TRACE_STEPS];
    int trace_count;    /* snapshots stored in trace */
    bool trace_truncated; /* the run had more steps than trace holds */
    VmSnapshot last;    /* the memory when the run stopped */
    int peak_heap_bytes; /* maximum simultaneously allocated payload, excluding padding */
    int heap_requests;   /* calls to malloc, calloc and realloc, refused ones too */
    int threads;         /* created with thrd_create */
    bool printed_variable; /* a printf argument evaluated a variable or indirect access */
    int leaked_blocks;  /* malloc without free, when ok */
    VmDiag leak;        /* the first of them: where it was allocated */
} VmResult;

/* One source file of a project. name is its path in the project. */
typedef struct {
    const char *name;
    const char *text;
} VmFile;

/* A host function. It may stop the program with vm_host_fail. */
typedef int32_t (*VmHostFn)(void *ctx, const int32_t *args, int argc);

typedef struct {
    const char *name;
    int argc;
    bool returns_void;
    VmHostFn fn;
} VmHostFunc;

typedef struct {
    const char *name;
    int32_t value;
} VmConst;

typedef struct {
    const VmHostFunc *funcs;
    int func_count;
    const VmConst *consts;
    int const_count;
    void *ctx;   /* passed to every host function */
    int firm;    /* functions from this index on give way to one of the program's
                  * with the same name: names the host came up with later. 0: none do */
} VmHost;

/* Compiles and runs one file: int main(void). */
void vm_run(const char *source, VmResult *out);

/* Compiles a project. Only one program is active at a time. The
 * returned id is active until the next compile, run or activation. Returns 0
 * on failure, with the error in out->diag. Warnings go to out either way.
 * The host must stay alive while the program is called. */
int vm_compile(const VmFile *files, int file_count, const VmHost *host, VmResult *out);

/* Reactivate one of the last two builds with the same stable host.
 * Only compiled code and source metadata survive, never runtime memory.
 * On a miss the active program is unchanged. */
bool vm_activate(int program, const VmHost *host);

/* What the last program compiled is made of, file by file (an index in
 * files). For a host that asks for a technique, not for a spelling. */
typedef struct {
    int variables;        /* declared */
    int loops;            /* for, while, do */
    int whiles;           /* while */
    int fors;             /* for */
    int branches;         /* if, ?:, switch */
    int ternaries;        /* ?: */
    int modulos;          /* % */
    int arrays;           /* local array declarations */
    int pointer_ops;      /* dereferences and pointer arithmetic */
    int ler_calls;        /* distinct ler() calls in the file */
    int functions;        /* functions defined in the file */
    int allocations;      /* calls to malloc, calloc and realloc */
    int bit_ops;          /* & | ^ ~ << >> and their assignments */
    int indirect_calls;   /* calls through a pointer to a function */
    int type_puns;        /* casts that strict aliasing forbids */
    int hosted_uses;      /* what needs a system underneath: printf, malloc, strlen,
                           * threads, the host's functions and their headers */
    bool uses_calloc;     /* at least one calloc call */
    bool recursive;       /* a function calls itself directly or indirectly */
    bool nested_loops;    /* a loop inside another loop */
    bool prints_variable; /* a printf shows a value that came from a variable */
    uint32_t includes;    /* bit i: includes the project's file i */
    uint32_t shape;       /* the same for programs that differ only in names,
                           * comments and layout */
} VmFacts;
void vm_facts(int file, VmFacts *out);

/* True if the compiled program defines the function. */
bool vm_has_function(int program, const char *name);

/* The functions a program defines, by index. False past the last. */
typedef struct {
    char name[VM_NAME_BYTES];
    char file[VM_FILE_BYTES];
    int file_index;       /* as in the coverage */
    int line;
    bool is_static;       /* vm_call cannot reach it */
    int params;
    bool returns;         /* a value */
} VmFunction;
bool vm_function_at(int program, int index, VmFunction *out);

/* Runs one function of a compiled program from a fresh stack. Stops
 * with an error after step_limit steps (0 means VM_STEP_LIMIT). */
void vm_call(int program, const char *name, const int32_t *args, int argc, int step_limit, VmResult *out);

/* The same for "void name(int *cells, int count)": the program works on a
 * copy lent to it, and what it left there comes back. False if the
 * function takes something else. */
bool vm_takes_array(int program, const char *name);
void vm_call_with_array(int program, const char *name, int32_t *cells, int count, int step_limit, VmResult *out);

/* Which lines ran, for a host that wants to light them up. Files and
 * lines beyond the limits are not recorded. */
#define VM_COVER_FILES 8
#define VM_COVER_LINES 512
typedef struct {
    uint8_t ran[VM_COVER_FILES][VM_COVER_LINES / 8];
    uint16_t steps[VM_COVER_FILES][VM_COVER_LINES]; /* taken on the line */
    uint16_t turns[VM_COVER_FILES][VM_COVER_LINES]; /* of the loop that starts on the line */
    uint16_t calls[VM_MAX_FUNCS];  /* times each function was called */
    uint16_t allocs[VM_MAX_FUNCS]; /* heap blocks each one asked for */
} VmCoverage;

/* Every vm_call from now on adds its lines to c; NULL stops recording. */
void vm_record_lines(VmCoverage *c);
bool vm_line_ran(const VmCoverage *c, int file, int line);
int vm_line_turns(const VmCoverage *c, int file, int line); /* 0 if no loop went around there */

/* Every host function called from now on sets called[its index in the
 * host] to 1; NULL stops recording. */
void vm_record_host(uint8_t *called);

/* Called by a host function to stop the program with an error at the
 * call. Never returns. */
#if defined(_MSC_VER)
__declspec(noreturn)
#else
_Noreturn
#endif
void vm_host_fail(const char *fmt, ...);

/* Where the host call running now is in the source: its line, or 0
 * outside one, and its file, counted as the coverage does, or -1. */
int vm_host_line(void);
int vm_host_file(void);

/* Steps the call to the program has taken so far. */
int vm_host_steps(void);

/* The memory at that moment, for a host function that wants to show why
 * the program called it. */
void vm_host_memory(VmSnapshot *out);

/* "arquivo:linha:coluna: erro: mensagem". When the diagnostic names its
 * own file (projects), that name is used instead of filename. */
void vm_format_warning(const VmDiag *d, const char *filename, char *out, size_t size);
void vm_format_diag(const VmDiag *d, const char *filename, char *out, size_t size);

#endif
