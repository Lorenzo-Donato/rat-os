/* The memory of a program: the calls and what they declare. */
#include <stdio.h>
#include <string.h>

#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/memory_parts.h"
#include "vm/threads.h"

static Frame mem_frames[VM_CALL_DEPTH];

/* --- stack -------------------------------------------------------------------- */

bool mem_push_frame(int cells)
{
    if (mem_depth == VM_CALL_DEPTH || mem_stack_top + cells > VM_STACK_SLOTS) {
        return false;
    }
    mem_frames[mem_depth++] = (Frame){mem_stack_top, mem_stack.object_count};
    for (int i = mem_stack_top; i < mem_stack_top + cells; i++) {
        mem_stack.cell[i] = 0;
        mem_stack.written[i] = ALL_WRITTEN;
        mem_stack.owner[i] = NO_OWNER;
    }
    mem_stack_top += cells;
    mem_stack.used = mem_stack_top > mem_stack.used ? mem_stack_top : mem_stack.used;
    return true;
}

void mem_pop_frame(void)
{
    const Frame *f = &mem_frames[--mem_depth];
    mem_stack_top = f->first_cell;
    mem_stack.object_count = f->first_object;
}

static int frame_cell(int slot)
{
    return mem_frames[mem_depth - 1].first_cell + slot;
}

/* A variable read or written by its name, which another thread may know by
 * its address. */
static void used(int cell, bool writes)
{
    const int owner = mem_stack.owner[cell];
    if (owner != NO_OWNER) {
        thr_use(AREA_STACK, cell * 4, 4, writes, mem_stack.objects[owner].name, vm_last_node);
    }
}

int32_t mem_slot(int slot)
{
    if (thr_watching) {
        used(frame_cell(slot), false);
    }
    return mem_stack.cell[frame_cell(slot)];
}

void mem_set_slot(int slot, int32_t value)
{
    if (thr_watching) {
        used(frame_cell(slot), true);
    }
    mem_stack.cell[frame_cell(slot)] = value;
}

int32_t mem_slot_address(int slot)
{
    return mem_address_of(&mem_stack, frame_cell(slot));
}

/* The object at a slot. A declaration inside a loop runs many times and
 * keeps the same object. */
static int slot_object(int cell)
{
    if (mem_stack.owner[cell] != NO_OWNER) {
        return mem_stack.owner[cell];
    }
    return mem_stack.object_count < STACK_OBJECTS ? mem_stack.object_count++ : STACK_OBJECTS - 1;
}

int mem_cells_for(int bytes)
{
    return (bytes + 3) / 4;
}

static void mem_describe(Object *o, const char *name, VmType type, int first, int bytes)
{
    memset(o, 0, sizeof *o);
    vm_copy_name(o->name, name);
    o->first = first;
    o->bytes = bytes;
    o->cells = mem_cells_for(bytes);
    o->unit = vm_scalar_bytes(type);
    o->type = type;
    o->real = vm_real(type);
    o->unsigned_values = vm_unsigned_rank(type) || type == T_USHORT || type == T_BOOL || type == T_UCHAR;
    o->pointers = vm_is_pointer(type) || vm_is_callback(type);
    o->record = vm_is_struct(type);
}

static void show(int index)
{
    if (mem_shown_count < STACK_OBJECTS) {
        mem_shown[mem_shown_count++] = index;
    }
}

/* Returns the object. */
static int declare(const char *name, VmType type, int slot, int bytes, bool written)
{
    int cell = frame_cell(slot);
    int index = slot_object(cell);
    mem_describe(&mem_stack.objects[index], name, type, cell, bytes);
    mem_claim(&mem_stack, index, written);
    show(index);
    return index;
}

void mem_declare(const Node *decl, bool written)
{
    int index = declare(decl->name, decl->type, decl->slot, decl->bytes, written);
    Object *o = &mem_stack.objects[index];
    o->decl = (int)(decl - vm_prog.nodes);
    o->length = decl->limit;
    o->row = decl->row;
}

void mem_declare_skipped(const Node *decl, bool fresh)
{
    int owner = mem_stack.owner[frame_cell(decl->slot)];
    if (fresh || owner == NO_OWNER) {
        mem_declare(decl, !decl->array); /* as "int x;" and "int v[4];" do */
    } else {
        show(owner);
    }
}

void mem_declare_record(const Param *param, int bytes)
{
    declare(param->name, param->type, param->slot, bytes, false);
}

/* The record a call returns, kept by the caller's frame as "f()". */
void mem_declare_temp(const char *from, VmType type, int slot, int bytes)
{
    char name[VM_NAME_BYTES];
    snprintf(name, sizeof name, "%.*s()", VM_NAME_BYTES - 3, from);
    declare(name, type, slot, bytes, false);
}

void mem_declare_param(const Param *param, int slot, int32_t value)
{
    declare(param->name, param->type, slot, vm_scalar_bytes(param->type), true);
    mem_set_slot(slot, value);
}

/* Both run before the program starts, in order. */
void mem_declare_global(const VmGlobal *g)
{
    int index = mem_globals.object_count++;
    mem_describe(&mem_globals.objects[index], g->name, g->type, (g->address - VM_GLOBAL_BASE) / 4, g->bytes);
    mem_globals.objects[index].length = g->length;
    mem_globals.objects[index].row = g->row;
    mem_claim(&mem_globals, index, true); /* C starts them at zero */
}

void mem_declare_text(const VmText *t, const char *text)
{
    int index = mem_texts.object_count++;
    int first = (t->address - VM_TEXT_BASE) / 4;
    mem_describe(&mem_texts.objects[index], "\"...\"", T_CHAR, first, t->bytes);
    mem_claim(&mem_texts, index, true);
    for (int i = 0; i < t->bytes; i++) {
        mem_set_byte(&mem_texts.cell[first + i / 4], i % 4, text[i]);
    }
}

int mem_scope_mark(void)
{
    return mem_shown_count;
}

void mem_scope_end(int mark)
{
    mem_shown_count = mark;
}

void mem_scope_rewind(int mark, int node)
{
    for (; mem_shown_count > mark; mem_shown_count--) {
        int decl = mem_stack.objects[mem_shown[mem_shown_count - 1]].decl;
        if (decl > 0 && decl < node) { /* 0: a value with no name */
            break;
        }
    }
}
