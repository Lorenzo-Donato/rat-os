#ifndef RATOS_VM_EXPR_H
#define RATOS_VM_EXPR_H

#include "vm/symbols.h"

/* Internal to the parser: expressions and their types. Every function
 * returns the index of a node. */

int parse_expr(void);
int parse_call(const char *name, int line, int col); /* at '(' */
int parse_indirect_call(int target, int line, int col); /* at '(', after a pointer to a function */
void use_function(int f, int line, int col); /* it must be defined somewhere */
int parse_place(void);     /* what can be assigned: *p, v[i], s.x; an N_LOAD. Or an
                            * N_CALL, as (*op)(3), or an N_PUT, as (*p)++ */
int parse_index(int base); /* zero or more [i], .x, ->x and (...) after base */
int new_load(int address, int line, int col);
int variable_node(const VarEntry *v, int line, int col); /* read, or to be given a value */
int parse_text(char *out, size_t size);  /* quoted; returns its length */

/* The value of an expression made only of constants. */
bool parse_static_assert(void);
bool fold(int node, int32_t *value);
int32_t parse_constant(void);

/* "= e", "+= e" or "++". Returns the value node and sets op, or -1 if
 * the current token assigns nothing. */
int parse_new_value(BinOp *op);
/* The place's type against the new value's. */
void check_new_value(VmType type, BinOp op, int value, int line, int col, const char *what);

/* Fails unless a value can be stored in a place of type want. what names
 * the place in the message. */
void check_assignable(VmType want, int value, int line, int col, const char *what);

#endif
