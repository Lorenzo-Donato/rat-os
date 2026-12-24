#ifndef RATOS_VM_MEMORY_H
#define RATOS_VM_MEMORY_H

#include "vm/program.h"

/* Internal to the RatVM: the memory of a running program. Stack, globals,
 * heap and quoted texts are cells of 4 bytes, and every byte has its
 * address: an int takes a whole cell, a char one byte of it. Each variable, array and block is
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
/* A goto went past this declaration: the variable is there, with no value.
 * fresh: its block has just begun; otherwise it keeps what it had. */
void mem_declare_skipped(const Node *decl, bool fresh);
void mem_declare_record(const Param *param, int bytes);
void mem_declare_temp(const char *from, VmType type, int slot, int bytes);
void mem_declare_param(const Param *param, int slot, int32_t value);
void mem_declare_global(const VmGlobal *g);
void mem_declare_text(const VmText *t, const char *text);

/* Variables stop being shown when their block ends. */
int mem_scope_mark(void);
void mem_scope_end(int mark);
/* A goto went back to node: what is declared after it is not there yet. */
void mem_scope_rewind(int mark, int node);

/* --- addresses --- */
/* bytes is the size of what is read, written or stepped over. */
double mem_read_real(int32_t addr, VmType type, const Node *at);
void mem_write_real(int32_t addr, VmType type, double value, const Node *at);
int32_t mem_load(int32_t addr, int bytes, const Node *at);
void mem_store(int32_t addr, int32_t value, int bytes, const Node *at);
void mem_copy(int32_t to, int32_t from, int bytes, const Node *at);
int32_t mem_offset(int32_t addr, int64_t elements, int bytes, const Node *at);
int32_t mem_distance(int32_t a, int32_t b, int bytes, const Node *at);
/* The address of the field of an N_FIELD: the whole struct must be there. */
int32_t mem_field(int32_t addr, const Node *at);
/* An index into the array at addr, part of something larger; at: its N_OFFSET. */
void mem_check_index(int32_t addr, int64_t index, const Node *at);

/* --- heap --- */
int32_t mem_alloc(int64_t bytes, bool zeroed, const Node *at); /* 0 when full */
/* realloc: 0 when refused, and then the old block stays. moved: the bytes copied. */
int32_t mem_resize(int32_t addr, int64_t bytes, int *moved, const Node *at);
void mem_free(int32_t addr, const Node *at);
/* Cells of the host's for the program to work on: nobody has to free them. */
int32_t mem_lend(const int32_t *cells, int count);
void mem_take_back(int32_t *cells, int count);
int mem_heap_peak(void);
int mem_heap_requests(void);
int mem_leaks(VmDiag *first);     /* blocks never freed */

void mem_snapshot(VmSnapshot *snap);

#endif
