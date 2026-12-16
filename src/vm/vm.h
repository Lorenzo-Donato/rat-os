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
 * Subset (v0): int main(void) { ... } with int variables and the
 * operators + - * / % == != < > <= >= && || ! unary -, if/else, while,
 * for, return, and printf with %d and %%. Lines starting with '#' are
 * skipped, so #include <stdio.h> is accepted. */

#define VM_MAX_VARS 64
#define VM_MAX_NODES 1024
#define VM_OUTPUT_BYTES 4096
#define VM_STEP_LIMIT 100000
#define VM_MSG_BYTES 192

typedef struct {
    int line;
    int col;
    char msg[VM_MSG_BYTES];
} VmDiag;

typedef struct {
    bool ok;            /* compiled and reached the end of main */
    VmDiag diag;        /* the first error, when !ok */
    char output[VM_OUTPUT_BYTES];
    int exit_code;      /* value returned by main */
    int steps;          /* statements and loop turns executed */
} VmResult;

void vm_run(const char *source, VmResult *out);

/* "arquivo:linha:coluna: erro: mensagem" */
void vm_format_diag(const VmDiag *d, const char *filename, char *out, size_t size);

#endif
