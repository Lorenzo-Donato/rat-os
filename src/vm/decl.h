#ifndef RATOS_VM_DECL_H
#define RATOS_VM_DECL_H

#include "vm/expr.h"

/* Internal to the parser: declarations of variables. */

/* "int a = 1, *p = &a, v[3]", without its ';', inside a function. Also
 * "static", and a type alone. Returns a statement. */
int callback_decl(VmType returns, char *name, bool *fixed);
int callback_target(int signature, int line, int col);
int parse_decl(void);

/* One global, after its type and name, up to the ',' or ';'. */
typedef struct {
    bool is_static, is_extern, is_const;
} Storage;
void parse_global(VmType type, const char *name, Storage how, int line, int col);

/* "int (*op)(int) = dobro;", outside a function: a global keeping a
 * function index, called through the checked indirect call. At its '('. */
void parse_global_callback(VmType returns, Storage how);

void link_globals(void); /* every global used is defined somewhere */

#endif
