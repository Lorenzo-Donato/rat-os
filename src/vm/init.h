#ifndef RATOS_VM_INIT_H
#define RATOS_VM_INIT_H

#include "vm/symbols.h"
#include "vm/types.h"

/* Internal to the parser: the values a declaration gives after its '='.
 * Each one becomes an S_INIT at its byte of what is being declared; what
 * gets none starts at zero. name is for the messages. */

/* "{...}" or, for characters, a text. Length 0 lets the values decide it.
 * Returns how many elements came. */
int init_array(NodeList *out, VmType type, int length, int row, const char *name);
/* "{...}" or a whole struct or union. */
void init_record(NodeList *out, VmType type, const char *name);
/* One number or address. */
void init_single(NodeList *out, VmType type, const char *name);
/* The same, read only: the expression, which may be in braces. */
int init_expression(void);

#endif
