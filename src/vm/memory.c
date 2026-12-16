#include "vm/memory.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

#define STACK_OBJECTS 1024
#define NO_OWNER (-1)

typedef struct {
    char name[VM_NAME_BYTES]; /* empty for heap blocks */
    int first;                /* cell */
    int cells;
    int bytes;                /* asked for; heap only */
    bool pointers;
    bool freed;
    int file, line;           /* declared or allocated */
    int free_line;
} Object;

/* One region: its cells, and the object that owns each. */
typedef struct {
    int32_t base;
    int size;
    int32_t *cell;
    bool *written;
    int16_t *owner;
    Object *objects;
    int object_count;
} Region;

static int32_t stack_cell[VM_STACK_SLOTS];
static bool stack_written[VM_STACK_SLOTS];
static int16_t stack_owner[VM_STACK_SLOTS];
static Object stack_objects[STACK_OBJECTS];
static int32_t heap_cell[VM_HEAP_CELLS];
static bool heap_written[VM_HEAP_CELLS];
static int16_t heap_owner[VM_HEAP_CELLS];
static Object heap_objects[VM_HEAP_BLOCKS];

static Region stack = {VM_STACK_BASE, VM_STACK_SLOTS, stack_cell, stack_written, stack_owner, stack_objects, 0};
static Region heap = {VM_HEAP_BASE, VM_HEAP_CELLS, heap_cell, heap_written, heap_owner, heap_objects, 0};

/* The calls on the stack: where each frame starts and what it owns. */
typedef struct {
    int first_cell;
    int first_object;
} Frame;

static Frame frames[VM_CALL_DEPTH];
static int depth;
static int stack_top;
static int heap_top;

/* What the memory view shows, in order of declaration. */
static int shown[STACK_OBJECTS];
static int shown_count;

static void region_reset(Region *r)
{
    memset(r->cell, 0, sizeof(int32_t) * (size_t)r->size);
    memset(r->written, 0, sizeof(bool) * (size_t)r->size);
    for (int i = 0; i < r->size; i++) {
        r->owner[i] = NO_OWNER;
    }
    r->object_count = 0;
}

void mem_reset(void)
{
    region_reset(&stack);
    region_reset(&heap);
    depth = 0;
    stack_top = 0;
    heap_top = 0;
    shown_count = 0;
}

static RATOS_NORETURN void fault(VmFault kind, const Node *at, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_src.phase = VM_ERR_MEMORY;
    vm_src.diag.fault = kind;
    vm_vfail_in(at->file, at->line, at->col, fmt, ap);
}

/* --- objects ------------------------------------------------------------------ */

static void claim(Region *r, int index, bool written)
{
    const Object *o = &r->objects[index];
    for (int i = o->first; i < o->first + o->cells; i++) {
        r->cell[i] = 0;
        r->written[i] = written;
        r->owner[i] = (int16_t)index;
    }
}

static int32_t address_of(const Region *r, int cell)
{
    return r->base + cell * 4;
}

/* An address taken apart. cell may be one past the object's last. */
typedef struct {
    Region *region;
    int cell;
    Object *object;
} Place;

static Region *region_of(int32_t addr)
{
    Region *both[] = {&stack, &heap};
    for (int i = 0; i < 2; i++) {
        Region *r = both[i];
        if (addr >= r->base && addr < r->base + r->size * 4) {
            return r;
        }
    }
    return NULL;
}

/* Finds what an address points to. Stops the program if it is nothing a
 * program may hold. */
static Place locate(int32_t addr, const Node *at)
{
    if (addr == 0) {
        fault(FAULT_NULL, at, "acesso pelo endereço NULL: este ponteiro não aponta para nada");
    }
    Place p = {region_of(addr), 0, NULL};
    if (p.region == NULL || addr % 4 != 0) {
        fault(FAULT_WILD, at, "o endereço 0x%X não é de nenhuma variável nem bloco", (unsigned)addr);
    }
    p.cell = (addr - p.region->base) / 4;
    if (p.region == &stack && p.cell >= stack_top) {
        fault(FAULT_DEAD_FRAME, at, "este ponteiro guarda o endereço de uma variável que morreu quando a função dela terminou");
    }
    int owner = p.region->owner[p.cell];
    if (owner == NO_OWNER && p.cell > 0) {
        owner = p.region->owner[p.cell - 1]; /* one past the end */
    }
    if (owner == NO_OWNER) {
        fault(FAULT_WILD, at, "o endereço 0x%X não é de nenhuma variável nem bloco", (unsigned)addr);
    }
    p.object = &p.region->objects[owner];
    return p;
}

static RATOS_NORETURN void out_of_bounds(const Object *o, int64_t index, const Node *at)
{
    if (o->cells == 0) {
        fault(FAULT_OUT_OF_BOUNDS, at, "o bloco da linha %d tem %d byte(s), menos que um int: faltou '* sizeof(int)' no malloc?",
              o->line, o->bytes);
    }
    if (o->name[0] == 0) {
        fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: o bloco da linha %d tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              o->line, o->cells, o->cells - 1, (long long)index);
    }
    fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
          o->name, o->cells, o->cells - 1, (long long)index);
}

static void check_alive(const Object *o, const Node *at)
{
    if (o->freed) {
        fault(FAULT_FREED, at, "uso depois do free: o bloco da linha %d foi liberado na linha %d", o->line, o->free_line);
    }
}

/* A place that can be read or written. */
static Place access_at(int32_t addr, const Node *at)
{
    Place p = locate(addr, at);
    check_alive(p.object, at);
    if (p.cell >= p.object->first + p.object->cells) {
        out_of_bounds(p.object, p.cell - p.object->first, at);
    }
    return p;
}

int32_t mem_load(int32_t addr, const Node *at)
{
    Place p = access_at(addr, at);
    if (!p.region->written[p.cell]) {
        int index = p.cell - p.object->first;
        if (p.object->name[0] != 0) {
            fault(FAULT_UNWRITTEN, at, "leitura de lixo: '%s[%d]' ainda não recebeu nenhum valor", p.object->name, index);
        }
        fault(FAULT_UNWRITTEN, at, "leitura de lixo: o elemento %d do bloco da linha %d ainda não recebeu nenhum valor",
              index, p.object->line);
    }
    return p.region->cell[p.cell];
}

void mem_store(int32_t addr, int32_t value, const Node *at)
{
    Place p = access_at(addr, at);
    p.region->cell[p.cell] = value;
    p.region->written[p.cell] = true;
}

int32_t mem_offset(int32_t addr, int64_t elements, const Node *at)
{
    Place p = locate(addr, at);
    check_alive(p.object, at);
    int64_t index = (int64_t)p.cell - p.object->first + elements;
    if (index < 0 || index > p.object->cells) {
        out_of_bounds(p.object, index, at);
    }
    return address_of(p.region, p.object->first + (int)index);
}

int32_t mem_distance(int32_t a, int32_t b, const Node *at)
{
    Place pa = locate(a, at);
    Place pb = locate(b, at);
    if (pa.object != pb.object) {
        fault(FAULT_WILD, at, "a distância entre ponteiros só existe dentro do mesmo vetor ou bloco");
    }
    return pa.cell - pb.cell;
}

/* --- stack -------------------------------------------------------------------- */

bool mem_push_frame(int cells)
{
    if (depth == VM_CALL_DEPTH || stack_top + cells > VM_STACK_SLOTS) {
        return false;
    }
    frames[depth++] = (Frame){stack_top, stack.object_count};
    for (int i = stack_top; i < stack_top + cells; i++) {
        stack.cell[i] = 0;
        stack.written[i] = true;
        stack.owner[i] = NO_OWNER;
    }
    stack_top += cells;
    return true;
}

void mem_pop_frame(void)
{
    const Frame *f = &frames[--depth];
    stack_top = f->first_cell;
    stack.object_count = f->first_object;
}

static int frame_cell(int slot)
{
    return frames[depth - 1].first_cell + slot;
}

int32_t mem_slot(int slot)
{
    return stack.cell[frame_cell(slot)];
}

void mem_set_slot(int slot, int32_t value)
{
    stack.cell[frame_cell(slot)] = value;
}

int32_t mem_slot_address(int slot)
{
    return address_of(&stack, frame_cell(slot));
}

/* The object at a slot. A declaration inside a loop runs many times and
 * keeps the same object. */
static int slot_object(int cell)
{
    if (stack.owner[cell] != NO_OWNER) {
        return stack.owner[cell];
    }
    return stack.object_count < STACK_OBJECTS ? stack.object_count++ : STACK_OBJECTS - 1;
}

static void declare(const char *name, int slot, int cells, bool pointers, bool written)
{
    int cell = frame_cell(slot);
    int index = slot_object(cell);
    Object *o = &stack.objects[index];
    memset(o, 0, sizeof *o);
    vm_copy_name(o->name, name);
    o->first = cell;
    o->cells = cells;
    o->pointers = pointers;
    claim(&stack, index, written);
    if (shown_count < STACK_OBJECTS) {
        shown[shown_count++] = index;
    }
}

void mem_declare(const Node *decl, bool written)
{
    declare(decl->name, decl->slot, decl->cells, vm_is_pointer(decl->type), written);
}

void mem_declare_param(const Param *param, int slot, int32_t value)
{
    declare(param->name, slot, 1, vm_is_pointer(param->type), true);
    mem_set_slot(slot, value);
}

int mem_scope_mark(void)
{
    return shown_count;
}

void mem_scope_end(int mark)
{
    shown_count = mark;
}

/* --- heap --------------------------------------------------------------------- */

/* A freed block that fits, when the heap has no fresh room left. Until
 * then freed blocks rest, so a late use is caught. */
static int recycle(int cells)
{
    for (int i = 0; i < heap.object_count; i++) {
        if (heap.objects[i].freed && heap.objects[i].cells >= cells) {
            return i;
        }
    }
    return -1;
}

int32_t mem_alloc(int64_t bytes, bool zeroed, const Node *at)
{
    if (bytes < 0 || bytes > VM_HEAP_CELLS * 4) {
        return 0;
    }
    int cells = (int)(bytes / 4);
    int index;
    int first;
    if (heap.object_count < VM_HEAP_BLOCKS && heap_top + cells + 2 <= VM_HEAP_CELLS) {
        index = heap.object_count++;
        first = heap_top + (cells == 0 ? 1 : 0);
        heap_top += cells + (cells == 0 ? 2 : 1);
    } else {
        index = recycle(cells);
        if (index < 0) {
            return 0;
        }
        first = heap.objects[index].first;
        for (int i = first; i < first + heap.objects[index].cells; i++) {
            heap.owner[i] = NO_OWNER;
        }
    }
    Object *o = &heap.objects[index];
    memset(o, 0, sizeof *o);
    o->first = first;
    o->cells = cells;
    o->bytes = (int)bytes;
    o->file = at->file;
    o->line = at->line;
    claim(&heap, index, zeroed);
    if (cells == 0) {
        heap.owner[first] = (int16_t)index; /* no cells, but free still finds it */
    }
    return address_of(&heap, first);
}

void mem_free(int32_t addr, const Node *at)
{
    if (addr == 0) {
        return; /* free(NULL) does nothing, as in C */
    }
    Place p = locate(addr, at);
    if (p.region != &heap) {
        fault(FAULT_BAD_FREE, at, "free de '%s', que é da pilha: só se libera o que veio do malloc", p.object->name);
    }
    if (p.object->freed) {
        fault(FAULT_DOUBLE_FREE, at, "free duas vezes: o bloco da linha %d já foi liberado na linha %d",
              p.object->line, p.object->free_line);
    }
    if (p.cell != p.object->first) {
        fault(FAULT_BAD_FREE, at, "free no meio do bloco da linha %d: passe o endereço que o malloc devolveu", p.object->line);
    }
    p.object->freed = true;
    p.object->free_line = at->line;
}

int mem_leaks(VmDiag *first)
{
    int count = 0;
    for (int i = 0; i < heap.object_count; i++) {
        const Object *o = &heap.objects[i];
        if (o->freed) {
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

/* --- snapshot ----------------------------------------------------------------- */

/* The innermost single variables, for the one-line view. */
static void snapshot_values(VmSnapshot *snap)
{
    int skip = -VM_TRACE_VARS;
    for (int i = 0; i < shown_count; i++) {
        skip += stack.objects[shown[i]].cells == 1;
    }
    for (int i = 0; i < shown_count; i++) {
        const Object *o = &stack.objects[shown[i]];
        if (o->cells != 1 || skip-- > 0) {
            continue;
        }
        vm_copy_name(snap->names[snap->var_count], o->name);
        snap->values[snap->var_count++] = stack.cell[o->first];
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
    out->addr = address_of(r, o->first);
    out->cells = (int16_t)o->cells;
    out->heap = r == &heap;
    out->freed = o->freed;
    out->pointers = o->pointers;
    out->first = (int16_t)snap->cell_count;
    for (int i = 0; i < o->cells && snap->cell_count < VM_TRACE_CELLS; i++) {
        snap->cells[snap->cell_count] = r->cell[o->first + i];
        snap->written[snap->cell_count++] = r->written[o->first + i];
        out->shown++;
    }
}

void mem_snapshot(VmSnapshot *snap)
{
    snapshot_values(snap);
    /* newest first, leaving a third of the room to the heap */
    int heap_shown = heap.object_count < VM_TRACE_OBJECTS / 3 ? heap.object_count : VM_TRACE_OBJECTS / 3;
    int room = VM_TRACE_OBJECTS - heap_shown;
    int first = shown_count > room ? shown_count - room : 0;
    for (int i = first; i < shown_count; i++) {
        snapshot_object(snap, &stack, &stack.objects[shown[i]]);
    }
    for (int i = heap.object_count - heap_shown; i < heap.object_count; i++) {
        snapshot_object(snap, &heap, &heap.objects[i]);
    }
}
