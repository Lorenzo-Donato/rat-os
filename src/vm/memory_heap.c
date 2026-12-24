/* The memory of a program: malloc, realloc, free and what the host lends. */
#include <stdio.h>
#include <string.h>

#include "vm/memory.h"
#include "vm/memory_parts.h"
#include "vm/messages.h"
#include "vm/threads.h"

/* --- heap --------------------------------------------------------------------- */

/* A freed block that fits, when the heap has no fresh room left. Until
 * then freed blocks rest, so a late use is caught. */
static int recycle(int cells)
{
    for (int i = 0; i < mem_heap.object_count; i++) {
        if (mem_heap.objects[i].freed && mem_heap.objects[i].cells >= cells) {
            return i;
        }
    }
    return -1;
}

int32_t mem_alloc(int64_t bytes, bool zeroed, const Node *at)
{
    mem_requests++;
    if (bytes < 0 || bytes > VM_HEAP_CELLS * 4) {
        return 0;
    }
    int cells = mem_cells_for((int)bytes);
    int index;
    int first;
    if (mem_heap.object_count < VM_HEAP_BLOCKS && mem_heap_top + cells + 2 <= VM_HEAP_CELLS) {
        index = mem_heap.object_count++;
        first = mem_heap_top + (cells == 0 ? 1 : 0);
        mem_heap_top += cells + (cells == 0 ? 2 : 1);
    } else {
        index = recycle(cells);
        if (index < 0) {
            return 0;
        }
        first = mem_heap.objects[index].first;
        for (int i = first; i < first + mem_heap.objects[index].cells; i++) {
            mem_heap.owner[i] = NO_OWNER;
        }
    }
    Object *o = &mem_heap.objects[index];
    memset(o, 0, sizeof *o);
    o->first = first;
    o->cells = cells;
    o->bytes = (int)bytes;
    o->unit = 4;
    o->file = at->file;
    o->line = at->line;
    mem_claim(&mem_heap, index, zeroed);
    if (cells == 0) {
        mem_heap.owner[first] = (int16_t)index; /* no cells, but free still finds it */
        mem_heap.used = first + 1 > mem_heap.used ? first + 1 : mem_heap.used;
    }
    mem_live_blocks++;
    mem_live_bytes += o->bytes;
    if (mem_live_bytes > mem_peak_bytes) mem_peak_bytes = mem_live_bytes;
    return mem_address_of(&mem_heap, first);
}

/* Always the first thing on the heap: see vm_call_with_array. */
int32_t mem_lend(const int32_t *cells, int count)
{
    static const Node nowhere = {0};
    int32_t addr = mem_alloc((int64_t)count * 4, true, &nowhere);
    if (addr != 0) {
        mem_heap.objects[0].lent = true;
        mem_live_blocks = mem_requests = 0; /* the program asked for nothing yet */
        memcpy(mem_heap.cell, cells, sizeof cells[0] * (size_t)count);
    }
    return addr;
}

void mem_take_back(int32_t *cells, int count)
{
    memcpy(cells, mem_heap.cell, sizeof cells[0] * (size_t)count);
}

static void release(Object *o, const Node *at)
{
    mem_live_blocks--;
    mem_live_bytes -= o->bytes;
    o->freed = true;
    o->free_line = at->line;
}

void mem_free(int32_t addr, const Node *at)
{
    if (addr == 0) {
        return; /* free(NULL) does nothing, as in C */
    }
    Place p = mem_locate(addr, at);
    if (p.region != &mem_heap) {
        mem_fault(FAULT_BAD_FREE, at, p.region == &mem_stack ? "free de '%s', que é da pilha: só se libera o que veio do malloc"
                                                     : "free de %s, que não veio do malloc", p.object->name);
    }
    if (p.object->freed) {
        mem_fault(FAULT_DOUBLE_FREE, at, "free duas vezes: o bloco da linha %d já foi liberado na linha %d",
              p.object->line, p.object->free_line);
    }
    if (p.byte != 0) {
        mem_fault(FAULT_BAD_FREE, at, "free no meio do bloco da linha %d: passe o endereço que o malloc devolveu", p.object->line);
    }
    if (thr_watching) { /* nobody else may still be using it */
        thr_use(AREA_HEAP, p.object->first * 4, p.object->bytes, true, "", at);
    }
    release(p.object, at);
}

/* Always moves the block, as the standard allows: a program that keeps
 * using the old address works by luck elsewhere and is told so here. */
int32_t mem_resize(int32_t addr, int64_t bytes, int *moved, const Node *at)
{
    *moved = 0;
    if (addr == 0) {
        return mem_alloc(bytes, false, at); /* realloc(NULL, n) is malloc(n) */
    }
    Place p = mem_locate(addr, at);
    if (p.region != &mem_heap || p.byte != 0) {
        mem_fault(FAULT_BAD_FREE, at, "realloc só aceita NULL ou o endereço que malloc, calloc ou realloc devolveu");
    }
    Object *old = p.object;
    if (old->freed) {
        mem_fault(FAULT_FREED, at, "realloc de um bloco morto: o da linha %d foi liberado na linha %d", old->line, old->free_line);
    }
    if (bytes == 0) {
        mem_fault(FAULT_BAD_FREE, at, "realloc com tamanho 0 muda de um sistema para outro: para devolver o bloco, use free");
    }
    int32_t to = mem_alloc(bytes, false, at);
    if (to == 0) {
        return 0; /* refused: the old block is still the program's */
    }
    Object *fresh = mem_locate(to, at).object;
    *moved = old->bytes < fresh->bytes ? old->bytes : fresh->bytes;
    mem_copy(to, addr, *moved, at);
    fresh->unit = old->unit;
    fresh->real = old->real;
    fresh->unsigned_values = old->unsigned_values;
    release(old, at);
    return to;
}

int mem_leaks(VmDiag *first)
{
    int count = 0;
    for (int i = 0; i < mem_heap.object_count; i++) {
        const Object *o = &mem_heap.objects[i];
        if (o->freed || o->lent) {
            continue;
        }
        if (count++ == 0) {
            memset(first, 0, sizeof *first);
            snprintf(first->file, sizeof first->file, "%s", vm_src.names[o->file]);
            first->line = o->line;
            first->col = 1;
            first->kind = VM_ERR_MEMORY;
            first->fault = FAULT_LEAK;
            snprintf(first->msg, sizeof first->msg, vm_text("vazamento: o bloco de %d bytes alocado aqui nunca foi liberado"), o->bytes);
        }
    }
    return count;
}
