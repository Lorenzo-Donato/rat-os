#ifndef RATOS_MEMORY_PARTS_H
#define RATOS_MEMORY_PARTS_H

#include <stdbool.h>
#include <stdint.h>

#include "vm/program.h"
#include "vm/vm.h"

/* What the files of the memory share: the regions, their cells and objects. */

#define STACK_OBJECTS 1024
#define NO_OWNER (-1)

typedef struct {
    char name[VM_NAME_BYTES]; /* empty for heap blocks */
    int decl;                 /* its S_DECL, or 0 */
    int first;                /* cell */
    int cells;                /* that hold it */
    int bytes;                /* its size, as the program declared it */
    int unit;                 /* bytes of one element, as the memory view counts them */
    VmType type;              /* of one element; of a block, the last struct used in it */
    int length, row;          /* 0 when it is not an array, or not a matrix */
    int type_byte;            /* of a block: where that struct was */
    bool real;
    bool unsigned_values;     /* display integer elements without a sign */
    bool pointers;
    bool record;              /* a struct, or several */
    bool freed;
    bool lent;          /* by the host: see mem_lend */
    int file, line;           /* declared or allocated */
    int free_line;
} Object;

/* One region: its cells, and the object that owns each. */
typedef struct {
    int32_t base;
    int size;
    int32_t *cell;
    uint8_t *written;         /* a bit for each byte */
    int16_t *owner;
    Object *objects;
    int object_count;
    int used;                 /* cells that need cleaning */
} Region;

enum { ALL_WRITTEN = 0xF };

/* The calls on the stack: where each frame starts and what it owns. */
typedef struct {
    int first_cell;
    int first_object;
} Frame;

/* An address taken apart. byte counts from the object's start, and may be
 * its size: one past the end. */
typedef struct {
    Region *region;
    int byte;
    Object *object;
} Place;

extern Region mem_stack;
extern Region mem_heap;
extern Region mem_globals;
extern Region mem_texts;
extern int mem_depth;
extern int mem_stack_top;
extern int mem_heap_top;
extern int mem_live_bytes, mem_peak_bytes;
extern int mem_live_blocks; /* not counting what the host lent */
extern int mem_requests;    /* malloc, calloc and realloc calls, refused ones too */
extern int mem_shown[STACK_OBJECTS];
extern int mem_shown_count;
RATOS_NORETURN void mem_fault(VmFault kind, const Node *at, const char *fmt, ...);
void mem_claim(Region *r, int index, bool written);
int32_t mem_address_of(const Region *r, int cell);
Place mem_locate(int32_t addr, const Node *at);
int8_t mem_byte_of(int32_t cell, int byte);
void mem_set_byte(int32_t *cell, int byte, int32_t value);
double mem_unpack_real(uint32_t low, uint32_t high, int bytes);
int mem_cells_for(int bytes);

/* What went wrong at a place. byte and bytes as the access saw them. */
RATOS_NORETURN void mem_out_of_bounds(const Place *p, int64_t byte, int bytes, const Node *at);
RATOS_NORETURN void mem_garbage(const Place *p, int bytes, const Node *at);
void mem_note_record(Object *block, VmType record, int byte); /* the program found this struct there */
const char *mem_field_name(const Node *field); /* of an N_FIELD */

#endif
