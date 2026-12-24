#ifndef RATOS_VM_VARARGS_H
#define RATOS_VM_VARARGS_H

#include "vm/program.h"

/* <stdarg.h>: the arguments that took the place of a function's "...".
 *
 * In C nothing tells the function how many came, nor of which types: asking
 * for one too many, or for the wrong type, is undefined. Here each argument
 * remembers its type, and both mistakes stop the program.
 *
 * A va_list is a number: which call it reads, and how far it has gone. It
 * dies with that call. */

typedef struct VarArgs {
    int count;
    VmType type[VM_MAX_VARIADIC];
    int32_t whole[VM_MAX_VARIADIC];
    double real[VM_MAX_VARIADIC];
} VarArgs;

typedef enum { VA_START, VA_ARG, VA_END, VA_COPY, VA_COUNT } VarCall;

int va_find(const char *name);        /* VarCall, or -1 */
VmType va_promoted(VmType t);         /* char arrives as int, and float as double */

void va_reset(void);
void va_enter(int depth, const VarArgs *more); /* a call begins at this depth */
int32_t va_call(const Node *n);       /* N_VARARG */
double va_next_real(const Node *n);   /* one that is worth a float or a double */

#endif
