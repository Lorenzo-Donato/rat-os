#ifndef RATOS_VM_LIB_H
#define RATOS_VM_LIB_H

#include "vm/program.h"

/* Internal to the RatVM: the small part of <string.h> and <stdlib.h> it
 * knows, over the program's own memory, and what printf writes. A bad
 * address or a text without its end stops the program at the call. */

typedef struct {
    const char *name;
    VmType returns;
    int argc;
    VmType params[3];
} LibFunc;

int lib_find(const char *name);          /* index or -1 */
const LibFunc *lib_at(int i);

/* Runs it. work gets how many bytes it went through. */
int32_t lib_call(int i, const int32_t *args, const Node *at, int *work);

/* One "%-5d" of a printf: spec is the text after the '%', up to and with
 * its letter. Returns what it writes, until the next call. */
const char *lib_format(const char *spec, int length, int32_t value, const Node *at);

/* Reads a specifier: how long it is, with its letter, or 0 if the RatVM
 * does not know it. */
int lib_specifier(const char *s);

#endif
