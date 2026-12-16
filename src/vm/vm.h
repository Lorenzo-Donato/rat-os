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
 * Subset (v1): functions returning int or void with up to VM_MAX_PARAMS
 * int parameters, prototypes and recursion; int variables and the
 * operators + - * / % == != < > <= >= && || ! unary -, if/else, while,
 * for, return, and printf with %d and %%.
 *
 * A project is several files. Every ".c" file is its own translation
 * unit: a function must be declared (by a prototype, often from a
 * header, or by its definition) before a call in that file. Then the
 * "linker" joins the units: a call to a function defined nowhere, or
 * two definitions of the same name, is an error, as with ld.
 * '#include "x.h"' pastes a header from the project; every other line
 * starting with '#' is skipped, so #include <stdio.h> and include guards
 * are accepted.
 *
 * A host (the Arena, for instance) can add functions and named
 * constants that the program calls like any other function. The host
 * decides what they do; the program never sees the host's memory. */

#define VM_MAX_VARS 64       /* variables of one function */
#define VM_MAX_NODES 2048
#define VM_MAX_FUNCS 48
#define VM_MAX_PARAMS 6
#define VM_MAX_FILES 32
#define VM_CALL_DEPTH 48
#define VM_STACK_SLOTS 2048
#define VM_INCLUDE_DEPTH 8
#define VM_OUTPUT_BYTES 4096
#define VM_STEP_LIMIT 100000
#define VM_MSG_BYTES 192
#define VM_FILE_BYTES 64
#define VM_TRACE_STEPS 64   /* snapshots kept from the start of the run */
#define VM_TRACE_VARS 8     /* variables shown per snapshot */
#define VM_NAME_BYTES 32
#define VM_MAX_WARNINGS 8

/* The variables visible just before one step runs. */
typedef struct {
    int line;
    int var_count;
    char names[VM_TRACE_VARS][VM_NAME_BYTES];
    int32_t values[VM_TRACE_VARS];
} VmSnapshot;

typedef struct {
    char file[VM_FILE_BYTES]; /* empty for a single-file run */
    int line;
    int col;
    char msg[VM_MSG_BYTES];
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
} VmHost;

/* Compiles and runs one file: int main(void). */
void vm_run(const char *source, VmResult *out);

/* Compiles a project. Only one program is compiled at a time: the
 * returned id is valid until the next vm_compile or vm_run. Returns 0
 * on failure, with the error in out->diag. Warnings go to out either way.
 * The host must stay alive while the program is called. */
int vm_compile(const VmFile *files, int file_count, const VmHost *host, VmResult *out);

/* True if the compiled program defines the function. */
bool vm_has_function(int program, const char *name);

/* Runs one function of a compiled program from a fresh stack. Stops
 * with an error after step_limit steps (0 means VM_STEP_LIMIT). */
void vm_call(int program, const char *name, const int32_t *args, int argc, int step_limit, VmResult *out);

/* Called by a host function to stop the program with an error at the
 * call. Never returns. */
#if defined(_MSC_VER)
__declspec(noreturn)
#else
_Noreturn
#endif
void vm_host_fail(const char *fmt, ...);

/* The source line of the host call running now, or 0 outside one. */
int vm_host_line(void);

/* "arquivo:linha:coluna: erro: mensagem". When the diagnostic names its
 * own file (projects), that name is used instead of filename. */
void vm_format_warning(const VmDiag *d, const char *filename, char *out, size_t size);
void vm_format_diag(const VmDiag *d, const char *filename, char *out, size_t size);

#endif
