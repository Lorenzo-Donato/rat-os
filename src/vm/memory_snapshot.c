/* The memory of a program as the memory view shows it. */
#include <string.h>

#include "vm/memory.h"
#include "vm/memory_parts.h"

/* --- snapshot ----------------------------------------------------------------- */

static bool is_single(const Object *o)
{
    return !o->real && o->bytes == o->unit && !o->record;
}

static int32_t element(const Region *r, const Object *o, int i)
{
    int byte = i * o->unit;
    int32_t cell = r->cell[o->first + byte / 4];
    if (o->unit == 2) {
        uint16_t half = (uint16_t)((uint32_t)cell >> (8 * (byte % 4)));
        return o->unsigned_values ? (int)half : (int)(int16_t)half;
    }
    if (o->unit == 1) {
        const int8_t value = mem_byte_of(cell, byte % 4);
        return o->unsigned_values ? (int)(uint8_t)value : (int)value;
    }
    return cell;
}

static bool element_written(const Region *r, const Object *o, int i)
{
    int byte = i * o->unit;
    if (o->unit == 8) {
        int cell = o->first + byte / 4;
        return r->written[cell] == ALL_WRITTEN && r->written[cell + 1] == ALL_WRITTEN;
    }
    int needed = ((1 << o->unit) - 1) << (byte % 4);
    return (r->written[o->first + byte / 4] & needed) == needed;
}

/* The innermost single variables, for the one-line view. */
static void snapshot_values(VmSnapshot *snap)
{
    int skip = -VM_TRACE_VARS;
    for (int i = 0; i < mem_shown_count; i++) {
        skip += is_single(&mem_stack.objects[mem_shown[i]]);
    }
    for (int i = 0; i < mem_shown_count; i++) {
        const Object *o = &mem_stack.objects[mem_shown[i]];
        if (!is_single(o) || skip-- > 0) {
            continue;
        }
        vm_copy_name(snap->names[snap->var_count], o->name);
        snap->values[snap->var_count++] = element(&mem_stack, o, 0);
    }
}

static void snapshot_object(VmSnapshot *snap, const Region *r, const Object *o)
{
    if (snap->object_count == VM_TRACE_OBJECTS) {
        return;
    }
    VmObject *out = &snap->objects[snap->object_count++];
    memset(out, 0, sizeof *out);
    size_t len = strlen(o->name);
    memcpy(out->name, o->name, len < sizeof out->name ? len : sizeof out->name - 1);
    out->addr = mem_address_of(r, o->first);
    int count = o->bytes / o->unit;
    out->cells = (int16_t)count;
    out->unit = (uint8_t)o->unit;
    out->record = o->record;
    out->heap = r == &mem_heap;
    out->freed = o->freed;
    out->real = o->real;
    out->unsigned_values = o->unsigned_values;
    out->pointers = o->pointers;
    out->first = (int16_t)snap->cell_count;
    for (int i = 0; i < count && snap->cell_count < VM_TRACE_CELLS; i++) {
        if (o->real) {
            int cell = o->first + i * o->unit / 4;
            uint32_t high = o->unit == 8 ? (uint32_t)r->cell[cell + 1] : 0;
            snap->reals[snap->cell_count] = mem_unpack_real((uint32_t)r->cell[cell], high, o->unit);
        }
        snap->cells[snap->cell_count] = element(r, o, i);
        snap->written[snap->cell_count++] = element_written(r, o, i);
        out->shown++;
    }
}

void mem_snapshot(VmSnapshot *snap)
{
    snapshot_values(snap);
    snap->heap_bytes = mem_live_bytes;
    snap->heap_blocks = mem_live_blocks;
    /* newest first, leaving room to the heap and to the first globals */
    int heap_shown = mem_heap.object_count < VM_TRACE_OBJECTS / 3 ? mem_heap.object_count : VM_TRACE_OBJECTS / 3;
    int globals_shown = mem_globals.object_count < VM_TRACE_OBJECTS / 4 ? mem_globals.object_count : VM_TRACE_OBJECTS / 4;
    for (int i = 0; i < globals_shown; i++) {
        snapshot_object(snap, &mem_globals, &mem_globals.objects[i]);
    }
    int room = VM_TRACE_OBJECTS - heap_shown - globals_shown;
    int first = mem_shown_count > room ? mem_shown_count - room : 0;
    for (int i = first; i < mem_shown_count; i++) {
        snapshot_object(snap, &mem_stack, &mem_stack.objects[mem_shown[i]]);
    }
    for (int i = mem_heap.object_count - heap_shown; i < mem_heap.object_count; i++) {
        snapshot_object(snap, &mem_heap, &mem_heap.objects[i]);
    }
}
