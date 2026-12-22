#include "vm/memory.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

#define STACK_OBJECTS 1024
#define NO_OWNER (-1)

typedef struct {
    char name[VM_NAME_BYTES]; /* empty for heap blocks */
    int first;                /* cell */
    int cells;                /* that hold it */
    int bytes;                /* its size, as the program declared it */
    int unit;                 /* bytes of one element, as messages count them */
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

static int32_t stack_cell[VM_STACK_SLOTS];
static uint8_t stack_written[VM_STACK_SLOTS];
static int16_t stack_owner[VM_STACK_SLOTS];
static Object stack_objects[STACK_OBJECTS];
static int32_t heap_cell[VM_HEAP_CELLS];
static uint8_t heap_written[VM_HEAP_CELLS];
static int16_t heap_owner[VM_HEAP_CELLS];
static Object heap_objects[VM_HEAP_BLOCKS];
static int32_t global_cell[VM_GLOBAL_CELLS];
static uint8_t global_written[VM_GLOBAL_CELLS];
static int16_t global_owner[VM_GLOBAL_CELLS];
static Object global_objects[VM_MAX_GLOBALS];
static int32_t text_cell[VM_TEXT_CELLS];
static uint8_t text_written[VM_TEXT_CELLS];
static int16_t text_owner[VM_TEXT_CELLS];
static Object text_objects[VM_MAX_TEXTS];

static Region stack = {VM_STACK_BASE, VM_STACK_SLOTS, stack_cell, stack_written, stack_owner, stack_objects, 0, VM_STACK_SLOTS};
static Region heap = {VM_HEAP_BASE, VM_HEAP_CELLS, heap_cell, heap_written, heap_owner, heap_objects, 0, VM_HEAP_CELLS};
static Region globals = {VM_GLOBAL_BASE, VM_GLOBAL_CELLS, global_cell, global_written, global_owner, global_objects, 0, VM_GLOBAL_CELLS};
static Region texts = {VM_TEXT_BASE, VM_TEXT_CELLS, text_cell, text_written, text_owner, text_objects, 0, VM_TEXT_CELLS};

/* The calls on the stack: where each frame starts and what it owns. */
typedef struct {
    int first_cell;
    int first_object;
} Frame;

static Frame frames[VM_CALL_DEPTH];
static int depth;
static int stack_top;
static int heap_top;
static int live_bytes, peak_bytes;

int mem_heap_peak(void)
{
    return peak_bytes;
}

/* What the memory view shows, in order of declaration. */
static int shown[STACK_OBJECTS];
static int shown_count;

static void region_reset(Region *r)
{
    memset(r->cell, 0, sizeof(int32_t) * (size_t)r->used);
    memset(r->written, 0, (size_t)r->used);
    for (int i = 0; i < r->used; i++) {
        r->owner[i] = NO_OWNER;
    }
    r->object_count = 0;
    r->used = 0;
}

void mem_reset(void)
{
    region_reset(&stack);
    region_reset(&heap);
    region_reset(&globals);
    region_reset(&texts);
    depth = 0;
    stack_top = 0;
    heap_top = 0;
    live_bytes = peak_bytes = 0;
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
        r->written[i] = written ? ALL_WRITTEN : 0;
        r->owner[i] = (int16_t)index;
    }
    r->used = o->first + o->cells > r->used ? o->first + o->cells : r->used;
}

static int32_t address_of(const Region *r, int cell)
{
    return r->base + cell * 4;
}

/* An address taken apart. byte counts from the object's start, and may be
 * its size: one past the end. */
typedef struct {
    Region *region;
    int byte;
    Object *object;
} Place;

static Region *region_of(int32_t addr)
{
    Region *const all[] = {&stack, &heap, &globals, &texts};
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        Region *r = all[i];
        if (addr >= r->base && addr < r->base + r->size * 4) {
            return r;
        }
    }
    return NULL;
}

static RATOS_NORETURN void no_owner(int32_t addr, const Node *at)
{
    fault(FAULT_WILD, at, "o endereço 0x%X não é de nenhuma variável nem bloco", (unsigned)addr);
}

/* Finds what an address points to. Stops the program if it is nothing a
 * program may hold. */
static Place locate(int32_t addr, const Node *at)
{
    if (addr == 0) {
        fault(FAULT_NULL, at, "acesso pelo endereço NULL: este ponteiro não aponta para nada");
    }
    Region *r = region_of(addr);
    if (r == NULL) {
        no_owner(addr, at);
    }
    int cell = (addr - r->base) / 4;
    if (r == &stack && cell >= stack_top) {
        fault(FAULT_DEAD_FRAME, at, "este ponteiro guarda o endereço de uma variável que morreu quando a função dela terminou");
    }
    int owner = r->owner[cell];
    if (owner == NO_OWNER && cell > 0) {
        owner = r->owner[cell - 1]; /* one past the end */
    }
    if (owner == NO_OWNER) {
        no_owner(addr, at);
    }
    Object *o = &r->objects[owner];
    return (Place){r, addr - address_of(r, o->first), o};
}

/* index and count in elements of bytes bytes, the way the access saw it. */
static RATOS_NORETURN void out_of_bounds(const Place *p, int64_t byte, int bytes, const Node *at)
{
    const Object *o = p->object;
    int count = o->bytes / bytes;
    int64_t index = byte < 0 ? (byte - bytes + 1) / bytes : byte / bytes;
    vm_src.diag.object_addr = address_of(p->region, o->first);
    vm_src.diag.access_index = index;
    vm_src.diag.access_count = count;
    if (count == 0) {
        fault(FAULT_OUT_OF_BOUNDS, at, "o bloco da linha %d tem %d byte(s), menos que um int: faltou '* sizeof(int)' no malloc?",
              o->line, o->bytes);
    }
    if (o->name[0] == 0) {
        fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: o bloco da linha %d tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              o->line, count, count - 1, (long long)index);
    }
    fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
          o->name, count, count - 1, (long long)index);
}

static void check_alive(const Object *o, const Node *at)
{
    if (o->freed) {
        fault(FAULT_FREED, at, "uso depois do free: o bloco da linha %d foi liberado na linha %d", o->line, o->free_line);
    }
}

/* A place where bytes bytes can be read or written. */
static Place access_at(int32_t addr, int bytes, const Node *at)
{
    Place p = locate(addr, at);
    check_alive(p.object, at);
    if (p.byte + bytes > p.object->bytes) {
        out_of_bounds(&p, p.byte, bytes, at);
    }
    if (bytes == 2 && addr % 2 != 0) {
        fault(FAULT_WILD, at, "o endereço 0x%X não serve para um short: não é múltiplo de 2", (unsigned)addr);
    }
    if (bytes >= 4 && addr % 4 != 0) {
        fault(FAULT_WILD, at, "o endereço 0x%X não serve para um int: não é múltiplo de 4", (unsigned)addr);
    }
    if (p.region == &heap && bytes == 4 && at && vm_unsigned_rank(at->type)) {
        p.object->unsigned_values = true;
    }
    if (p.region == &heap && (bytes == 1 || bytes == 2)) {
        p.object->unsigned_values = at && at->type == T_USHORT;
        p.object->real = false;
        p.object->unit = bytes; /* malloc does not say what a block is for; its use does */
    }
    return p;
}

static RATOS_NORETURN void garbage(const Object *o, int byte, int bytes, const Node *at)
{
    if (o->record) {
        fault(FAULT_UNWRITTEN, at, "leitura de lixo: este campo de '%s' ainda não recebeu nenhum valor", o->name);
    }
    if (o->name[0] != 0) {
        fault(FAULT_UNWRITTEN, at, "leitura de lixo: '%s[%d]' ainda não recebeu nenhum valor", o->name, byte / bytes);
    }
    fault(FAULT_UNWRITTEN, at, "leitura de lixo: o elemento %d do bloco da linha %d ainda não recebeu nenhum valor",
          byte / bytes, o->line);
}

static int8_t byte_of(int32_t cell, int byte)
{
    return (int8_t)(uint8_t)((uint32_t)cell >> (8 * byte));
}

static void set_byte(int32_t *cell, int byte, int32_t value)
{
    uint32_t mask = 0xFFu << (8 * byte);
    *cell = (int32_t)(((uint32_t)*cell & ~mask) | (((uint32_t)value & 0xFFu) << (8 * byte)));
}

int32_t mem_load(int32_t addr, int bytes, const Node *at)
{
    Place p = access_at(addr, bytes, at);
    int cell = p.object->first + p.byte / 4;
    int byte = p.byte % 4;
    int needed = ((1 << bytes) - 1) << byte;
    if ((p.region->written[cell] & needed) != needed) {
        vm_src.diag.object_addr = address_of(p.region, p.object->first);
        vm_src.diag.access_index = p.byte / bytes;
        vm_src.diag.access_count = p.object->bytes / bytes;
        garbage(p.object, p.byte, bytes, at);
    }
    if (bytes == 2) return (uint16_t)((uint32_t)p.region->cell[cell] >> (8 * byte));
    return bytes == 1 ? byte_of(p.region->cell[cell], byte) : p.region->cell[cell];
}

static void check_writable(const Place *p, const Node *at)
{
    if (p->region == &texts) {
        fault(FAULT_READ_ONLY, at, "um texto entre aspas não pode ser mudado: copie para um vetor, como em char s[] = \"...\"");
    }
}

void mem_store(int32_t addr, int32_t value, int bytes, const Node *at)
{
    Place p = access_at(addr, bytes, at);
    check_writable(&p, at);
    int cell = p.object->first + p.byte / 4;
    if (bytes < 4) {
        for (int i = 0; i < bytes; i++) {
            int byte = p.byte % 4 + i;
            set_byte(&p.region->cell[cell], byte, (int32_t)((uint32_t)value >> (8 * i)));
            p.region->written[cell] = (uint8_t)(p.region->written[cell] | 1 << byte);
        }
    } else {
        p.region->cell[cell] = value;
        p.region->written[cell] = ALL_WRITTEN;
    }
}

/* Floating-point objects use the same byte ownership and initialization
 * checks as integers. Double is two words, low word first, aligned to 4. */
_Static_assert(sizeof(float) == 4 && sizeof(double) == 8, "RatVM requires 32/64-bit floating point");

static double unpack_real(uint32_t low, uint32_t high, int bytes)
{
    if (bytes == 4) {
        float x;
        memcpy(&x, &low, sizeof x);
        return x;
    }
    uint64_t bits = ((uint64_t)high << 32) | low;
    double x;
    memcpy(&x, &bits, sizeof x);
    return x;
}

static void check_real(int32_t addr, int bytes, const Node *at)
{
    Place p = access_at(addr, bytes, at);
    if (p.region == &heap) {
        p.object->unit = bytes;
        p.object->real = true;
    }
}

double mem_read_real(int32_t addr, VmType type, const Node *at)
{
    int bytes = vm_scalar_bytes(type);
    check_real(addr, bytes, at);
    uint32_t low = (uint32_t)mem_load(addr, 4, at);
    uint32_t high = bytes == 8 ? (uint32_t)mem_load(addr + 4, 4, at) : 0;
    return unpack_real(low, high, bytes);
}

void mem_write_real(int32_t addr, VmType type, double value, const Node *at)
{
    int bytes = vm_scalar_bytes(type);
    check_real(addr, bytes, at);
    if (bytes == 4) {
        float x = (float)value;
        int32_t bits;
        memcpy(&bits, &x, sizeof x);
        mem_store(addr, bits, 4, at);
    } else {
        uint64_t bits;
        memcpy(&bits, &value, sizeof bits);
        mem_store(addr, (int32_t)(uint32_t)bits, 4, at);
        mem_store(addr + 4, (int32_t)(bits >> 32), 4, at);
    }
}

/* Bytes never written stay so in the copy, as C allows. */
void mem_copy(int32_t to, int32_t from, int bytes, const Node *at)
{
    if (bytes == 0) {
        return;
    }
    Place d = locate(to, at);
    Place s = locate(from, at);
    check_alive(d.object, at);
    check_alive(s.object, at);
    check_writable(&d, at);
    if (bytes < 0 || (int64_t)d.byte + bytes > d.object->bytes || (int64_t)s.byte + bytes > s.object->bytes) {
        const Place *p = bytes < 0 || (int64_t)d.byte + bytes > d.object->bytes ? &d : &s;
        out_of_bounds(p, bytes < 0 ? (int64_t)(uint32_t)bytes : p->object->bytes, p->object->unit, at);
    }
    for (int i = 0; i < bytes; i++) {
        int a = d.object->first * 4 + d.byte + i;
        int b = s.object->first * 4 + s.byte + i;
        set_byte(&d.region->cell[a / 4], a % 4, byte_of(s.region->cell[b / 4], b % 4));
        int known = s.region->written[b / 4] >> (b % 4) & 1;
        d.region->written[a / 4] = (uint8_t)((d.region->written[a / 4] & ~(1 << a % 4)) | known << a % 4);
    }
}

int32_t mem_offset(int32_t addr, int64_t elements, int bytes, const Node *at)
{
    Place p = locate(addr, at);
    check_alive(p.object, at);
    int64_t limit = (INT64_MAX - p.object->bytes) / (bytes > 0 ? bytes : 1);
    if (elements < -limit || elements > limit) {
        out_of_bounds(&p, elements < 0 ? -((int64_t)p.object->bytes + bytes) : (int64_t)p.object->bytes + bytes, bytes, at);
    }
    int64_t byte = p.byte + elements * bytes;
    if (byte < 0 || byte > p.object->bytes) {
        out_of_bounds(&p, byte, bytes, at);
    }
    return address_of(p.region, p.object->first) + (int32_t)byte;
}

int32_t mem_distance(int32_t a, int32_t b, int bytes, const Node *at)
{
    Place pa = locate(a, at);
    Place pb = locate(b, at);
    if (pa.object != pb.object) {
        fault(FAULT_WILD, at, "a distância entre ponteiros só existe dentro do mesmo vetor ou bloco");
    }
    return (pa.byte - pb.byte) / bytes;
}

int32_t mem_field(int32_t addr, int offset, int bytes, const Node *at)
{
    Place p = locate(addr, at);
    check_alive(p.object, at);
    if (p.object->bytes < bytes) {
        fault(FAULT_OUT_OF_BOUNDS, at, "o bloco da linha %d tem %d byte(s), e esta struct ocupa %d: use malloc(sizeof(...))",
              p.object->line, p.object->bytes, bytes);
    }
    if (p.byte + bytes > p.object->bytes) {
        out_of_bounds(&p, p.byte, bytes, at);
    }
    return addr + offset;
}

void mem_check_index(int64_t index, int limit, bool strict, const Node *at)
{
    if (index < 0 || index > limit || (strict && index == limit)) {
        fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: são %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              limit, limit - 1, (long long)index);
    }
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
        stack.written[i] = ALL_WRITTEN;
        stack.owner[i] = NO_OWNER;
    }
    stack_top += cells;
    stack.used = stack_top > stack.used ? stack_top : stack.used;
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

static int cells_for(int bytes)
{
    return (bytes + 3) / 4;
}

static void describe(Object *o, const char *name, VmType type, int first, int bytes)
{
    memset(o, 0, sizeof *o);
    vm_copy_name(o->name, name);
    o->first = first;
    o->bytes = bytes;
    o->cells = cells_for(bytes);
    o->unit = vm_scalar_bytes(type);
    o->real = vm_real(type);
    o->unsigned_values = vm_unsigned_rank(type) || type == T_USHORT || type == T_BOOL;
    o->pointers = vm_is_pointer(type);
    o->record = vm_is_struct(type);
}

static void declare(const char *name, VmType type, int slot, int bytes, bool written)
{
    int cell = frame_cell(slot);
    int index = slot_object(cell);
    describe(&stack.objects[index], name, type, cell, bytes);
    claim(&stack, index, written);
    if (shown_count < STACK_OBJECTS) {
        shown[shown_count++] = index;
    }
}

void mem_declare(const Node *decl, bool written)
{
    declare(decl->name, decl->type, decl->slot, decl->bytes, written);
}

void mem_declare_record(const Param *param, int bytes)
{
    declare(param->name, param->type, param->slot, bytes, false);
}

/* An unnamed value the frame keeps, such as a record a call returns. */
void mem_declare_temp(VmType type, int slot, int bytes)
{
    declare("", type, slot, bytes, false);
}

void mem_declare_param(const Param *param, int slot, int32_t value)
{
    declare(param->name, param->type, slot, vm_scalar_bytes(param->type), true);
    mem_set_slot(slot, value);
}

/* Both run before the program starts, in order. */
void mem_declare_global(const VmGlobal *g)
{
    int index = globals.object_count++;
    describe(&globals.objects[index], g->name, g->type, (g->address - VM_GLOBAL_BASE) / 4, g->bytes);
    claim(&globals, index, true); /* C starts them at zero */
}

void mem_declare_text(const VmText *t, const char *text)
{
    int index = texts.object_count++;
    int first = (t->address - VM_TEXT_BASE) / 4;
    describe(&texts.objects[index], "\"...\"", T_CHAR, first, t->bytes);
    claim(&texts, index, true);
    for (int i = 0; i < t->bytes; i++) {
        set_byte(&texts.cell[first + i / 4], i % 4, text[i]);
    }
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
    int cells = cells_for((int)bytes);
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
    o->unit = 4;
    o->file = at->file;
    o->line = at->line;
    claim(&heap, index, zeroed);
    if (cells == 0) {
        heap.owner[first] = (int16_t)index; /* no cells, but free still finds it */
        heap.used = first + 1 > heap.used ? first + 1 : heap.used;
    }
    live_bytes += o->bytes;
    if (live_bytes > peak_bytes) peak_bytes = live_bytes;
    return address_of(&heap, first);
}

/* Always the first thing on the heap: see vm_call_with_array. */
int32_t mem_lend(const int32_t *cells, int count)
{
    static const Node nowhere = {0};
    int32_t addr = mem_alloc((int64_t)count * 4, true, &nowhere);
    if (addr != 0) {
        heap.objects[0].lent = true;
        memcpy(heap.cell, cells, sizeof cells[0] * (size_t)count);
    }
    return addr;
}

void mem_take_back(int32_t *cells, int count)
{
    memcpy(cells, heap.cell, sizeof cells[0] * (size_t)count);
}

void mem_free(int32_t addr, const Node *at)
{
    if (addr == 0) {
        return; /* free(NULL) does nothing, as in C */
    }
    Place p = locate(addr, at);
    if (p.region != &heap) {
        fault(FAULT_BAD_FREE, at, p.region == &stack ? "free de '%s', que é da pilha: só se libera o que veio do malloc"
                                                     : "free de %s, que não veio do malloc", p.object->name);
    }
    if (p.object->freed) {
        fault(FAULT_DOUBLE_FREE, at, "free duas vezes: o bloco da linha %d já foi liberado na linha %d",
              p.object->line, p.object->free_line);
    }
    if (p.byte != 0) {
        fault(FAULT_BAD_FREE, at, "free no meio do bloco da linha %d: passe o endereço que o malloc devolveu", p.object->line);
    }
    live_bytes -= p.object->bytes;
    p.object->freed = true;
    p.object->free_line = at->line;
}

int mem_leaks(VmDiag *first)
{
    int count = 0;
    for (int i = 0; i < heap.object_count; i++) {
        const Object *o = &heap.objects[i];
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
    return o->unit == 1 ? byte_of(cell, byte % 4) : cell;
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
    for (int i = 0; i < shown_count; i++) {
        skip += is_single(&stack.objects[shown[i]]);
    }
    for (int i = 0; i < shown_count; i++) {
        const Object *o = &stack.objects[shown[i]];
        if (!is_single(o) || skip-- > 0) {
            continue;
        }
        vm_copy_name(snap->names[snap->var_count], o->name);
        snap->values[snap->var_count++] = element(&stack, o, 0);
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
    int count = o->bytes / o->unit;
    out->cells = (int16_t)count;
    out->unit = (uint8_t)o->unit;
    out->record = o->record;
    out->heap = r == &heap;
    out->freed = o->freed;
    out->real = o->real;
    out->unsigned_values = o->unsigned_values;
    out->pointers = o->pointers;
    out->first = (int16_t)snap->cell_count;
    for (int i = 0; i < count && snap->cell_count < VM_TRACE_CELLS; i++) {
        if (o->real) {
            int cell = o->first + i * o->unit / 4;
            uint32_t high = o->unit == 8 ? (uint32_t)r->cell[cell + 1] : 0;
            snap->reals[snap->cell_count] = unpack_real((uint32_t)r->cell[cell], high, o->unit);
        }
        snap->cells[snap->cell_count] = element(r, o, i);
        snap->written[snap->cell_count++] = element_written(r, o, i);
        out->shown++;
    }
}

void mem_snapshot(VmSnapshot *snap)
{
    snapshot_values(snap);
    /* newest first, leaving room to the heap and to the first globals */
    int heap_shown = heap.object_count < VM_TRACE_OBJECTS / 3 ? heap.object_count : VM_TRACE_OBJECTS / 3;
    int globals_shown = globals.object_count < VM_TRACE_OBJECTS / 4 ? globals.object_count : VM_TRACE_OBJECTS / 4;
    for (int i = 0; i < globals_shown; i++) {
        snapshot_object(snap, &globals, &globals.objects[i]);
    }
    int room = VM_TRACE_OBJECTS - heap_shown - globals_shown;
    int first = shown_count > room ? shown_count - room : 0;
    for (int i = first; i < shown_count; i++) {
        snapshot_object(snap, &stack, &stack.objects[shown[i]]);
    }
    for (int i = heap.object_count - heap_shown; i < heap.object_count; i++) {
        snapshot_object(snap, &heap, &heap.objects[i]);
    }
}
