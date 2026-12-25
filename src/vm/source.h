#ifndef RATOS_VM_SOURCE_H
#define RATOS_VM_SOURCE_H

#include <setjmp.h>
#include <stdarg.h>

#include "vm/vm.h"

/* Internal to the RatVM: the files being compiled and the one way to
 * stop. A failure records a diagnostic and jumps back to the entry point
 * that set vm_src.escape. */

#if defined(_MSC_VER)
#  define RATOS_NORETURN __declspec(noreturn)
#else
#  define RATOS_NORETURN _Noreturn
#endif

typedef struct {
    char names[VM_MAX_FILES][VM_FILE_BYTES];
    const char *texts[VM_MAX_FILES]; /* valid only while compiling */
    uint32_t included[VM_MAX_FILES]; /* bit i: this file includes file i */
    int hosted[VM_MAX_FILES];        /* system headers a freestanding program does not have */
    int count;
    /* Reset together on compilation, including after a diagnostic longjmp. */
    struct { int expr, unary, stmt, record, unrun; } depth; /* unrun: inside a sizeof */
    jmp_buf escape;
    VmDiag diag;
    VmErrorKind phase; /* what a failure now means */
} VmSource;

/* Keep diagnostics and file indices paired with their compiled code. */
extern int vm_slot;
extern VmSource vm_sources[2];
#define vm_src (vm_sources[vm_slot])

int vm_find_file(const char *name); /* index or -1 */

RATOS_NORETURN void vm_vfail_in(int file, int line, int col, const char *fmt, va_list ap);
RATOS_NORETURN void vm_fail_in(int file, int line, int col, const char *fmt, ...);

#endif
