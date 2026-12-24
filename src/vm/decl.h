#ifndef RATOS_VM_DECL_H
#define RATOS_VM_DECL_H

#include "vm/expr.h"

/* Internal to the parser: declarations of variables. */

/* "int a = 1, *p = &a, v[3]", without its ';', inside a function. Also
 * "static", and a type alone. Returns a statement. */
int parse_decl(void);

/* One global, after its type and name, up to the ',' or ';'. */
typedef struct {
    bool is_static, is_extern, is_const;
} Storage;
void parse_global(VmType type, const char *name, Storage how, int line, int col);

/* "int (*op)(int) = dobro;", or an array of them, outside a function. At its '('. */
void parse_global_callback(VmType returns, Storage how);

void link_globals(void); /* every global used is defined somewhere */

#endif
