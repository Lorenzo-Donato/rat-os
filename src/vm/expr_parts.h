#ifndef RATOS_EXPR_PARTS_H
#define RATOS_EXPR_PARTS_H

#include <stdbool.h>
#include <stdint.h>

#include "vm/program.h"

/* What the files of the expressions share. */

void need_value(int node);
void need_int(int node, int line, int col, const char *op);
int new_typed(NodeKind kind, VmType type, int line, int col);
int new_number(int32_t value, int line, int col);
int new_size(int32_t bytes, int line, int col); /* a size_t */
int parse_postfix(int e, int line, int col);   /* [i], .x, ->x, (...), ++ and -- after e */
int new_offset(BinOp op, int pointer, int count, int line, int col);
int new_field(int struct_address, VmType record, const char *name, int line, int col);
int parse_primary(void);
int parse_sizeof(int line, int col);
int parse_address_of(int line, int col);
bool assigns(void);
int parse_unary(void);
int parse_binary_level(int level);

static inline bool is_null(int node)
{
    return vm_node(node)->kind == N_NUM && !vm_real(vm_node(node)->type) && vm_node(node)->value == 0;
}

#endif
