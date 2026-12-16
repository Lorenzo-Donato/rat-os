#ifndef RATOS_VM_EXPR_H
#define RATOS_VM_EXPR_H

#include "vm/symbols.h"

/* Internal to the parser: expressions and their types. Every function
 * returns the index of a node. */

int parse_expr(void);
int parse_call(const char *name, int line, int col); /* at '(' */
int parse_place(void);     /* what can be assigned: *p, v[i]; an N_LOAD */
int parse_index(int base); /* zero or more [i] after base */

/* "= e", "+= e" or "++". Returns the value node and sets op, or -1 if
 * the current token assigns nothing. */
int parse_new_value(BinOp *op);
/* The place's type against the new value's. */
void check_new_value(VmType type, BinOp op, int value, int line, int col, const char *what);

bool at_type(void);        /* the current token starts a type */
VmType parse_type(void);   /* int, int *, int **, void, void * */
const char *type_name(VmType t);

/* Fails unless a value can be stored in a place of type want. what names
 * the place in the message. */
void check_assignable(VmType want, int value, int line, int col, const char *what);

#endif
