#ifndef RATOS_VM_MEMORY_H
#define RATOS_VM_MEMORY_H

#include "vm/program.h"

/* Internal to the RatVM: the memory of a running program. Stack and heap
 * are cells of 4 bytes with addresses. Each variable, array and block is
 * an object, with an empty cell after it, so an address always tells
 * which object it belongs to, or "one past the end" of which.
 *
 * Slots are cells of the running function's frame, already checked by
 * the parser. Addresses come from the program: every use is checked, and
 * a bad one stops the program at node at. */

void mem_reset(void);

/* --- stack --- */
bool mem_push_frame(int cells);   /* false: no room */
void mem_pop_frame(void);
int32_t mem_slot(int slot);
void mem_set_slot(int slot, int32_t value);
int32_t mem_slot_address(int slot);

/* Starts the life of a variable or array. written false: its cells have
 * no value yet, and reading one is an error. */
void mem_declare(const Node *decl, bool written);
void mem_declare_param(const Param *param, int slot, int32_t value);

/* Variables stop being shown when their block ends. */
int mem_scope_mark(void);
void mem_scope_end(int mark);

/* --- addresses --- */
int32_t mem_load(int32_t addr, const Node *at);
void mem_store(int32_t addr, int32_t value, const Node *at);
int32_t mem_offset(int32_t addr, int64_t elements, const Node *at);
int32_t mem_distance(int32_t a, int32_t b, const Node *at);

/* --- heap --- */
int32_t mem_alloc(int64_t bytes, bool zeroed, const Node *at); /* 0 when full */
void mem_free(int32_t addr, const Node *at);
int mem_leaks(VmDiag *first);     /* blocks never freed */

void mem_snapshot(VmSnapshot *snap);

#endif
