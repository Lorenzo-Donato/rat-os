#include "vm/memory.h"

#include <string.h>

#include "vm/memory_parts.h"
#include "vm/threads.h"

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

Region mem_stack = {VM_STACK_BASE, VM_STACK_SLOTS, stack_cell, stack_written, stack_owner, stack_objects, 0, VM_STACK_SLOTS};
Region mem_heap = {VM_HEAP_BASE, VM_HEAP_CELLS, heap_cell, heap_written, heap_owner, heap_objects, 0, VM_HEAP_CELLS};
Region mem_globals = {VM_GLOBAL_BASE, VM_GLOBAL_CELLS, global_cell, global_written, global_owner, global_objects, 0, VM_GLOBAL_CELLS};
Region mem_texts = {VM_TEXT_BASE, VM_TEXT_CELLS, text_cell, text_written, text_owner, text_objects, 0, VM_TEXT_CELLS};

int mem_depth;
int mem_stack_top;
int mem_heap_top;
int mem_live_bytes, mem_peak_bytes;
int mem_live_blocks;
int mem_requests;

int mem_heap_peak(void)
{
    return mem_peak_bytes;
}

int mem_heap_requests(void)
{
    return mem_requests;
}

/* What the memory view shows, in order of declaration. */
int mem_shown[STACK_OBJECTS];
int mem_shown_count;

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
    region_reset(&mem_stack);
    region_reset(&mem_heap);
    region_reset(&mem_globals);
    region_reset(&mem_texts);
    mem_depth = 0;
    mem_stack_top = 0;
    mem_heap_top = 0;
    mem_live_bytes = mem_peak_bytes = 0;
    mem_live_blocks = mem_requests = 0;
    mem_shown_count = 0;
}

RATOS_NORETURN void mem_fault(VmFault kind, const Node *at, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vm_src.phase = VM_ERR_MEMORY;
    vm_src.diag.fault = kind;
    vm_vfail_in(at->file, at->line, at->col, fmt, ap);
}

/* --- objects ------------------------------------------------------------------ */

void mem_claim(Region *r, int index, bool written)
{
    const Object *o = &r->objects[index];
    if (thr_watching && r != &mem_texts) {
        thr_forget(r == &mem_stack ? AREA_STACK : r == &mem_heap ? AREA_HEAP : AREA_GLOBALS, o->first, o->cells);
    }
    for (int i = o->first; i < o->first + o->cells; i++) {
        r->cell[i] = 0;
        r->written[i] = written ? ALL_WRITTEN : 0;
        r->owner[i] = (int16_t)index;
    }
    r->used = o->first + o->cells > r->used ? o->first + o->cells : r->used;
}

int32_t mem_address_of(const Region *r, int cell)
{
    return r->base + cell * 4;
}

static Region *mem_region_of(int32_t addr)
{
    Region *const all[] = {&mem_stack, &mem_heap, &mem_globals, &mem_texts};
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
    mem_fault(FAULT_WILD, at, "o endereço 0x%X não é de nenhuma variável nem bloco", (unsigned)addr);
}

/* Finds what an address points to. Stops the program if it is nothing a
 * program may hold. */
Place mem_locate(int32_t addr, const Node *at)
{
    if (addr == 0) {
        mem_fault(FAULT_NULL, at, "acesso pelo endereço NULL: este ponteiro não aponta para nada");
    }
    Region *r = mem_region_of(addr);
    if (r == NULL) {
        no_owner(addr, at);
    }
    int cell = (addr - r->base) / 4;
    if (r == &mem_stack && cell >= mem_stack_top) {
        mem_fault(FAULT_DEAD_FRAME, at, "este ponteiro guarda o endereço de uma variável que morreu quando a função dela terminou");
    }
    int owner = r->owner[cell];
    if (owner == NO_OWNER && cell > 0) {
        owner = r->owner[cell - 1]; /* one past the end */
    }
    if (owner == NO_OWNER) {
        no_owner(addr, at);
    }
    Object *o = &r->objects[owner];
    return (Place){r, addr - mem_address_of(r, o->first), o};
}

/* index and count in elements of bytes bytes, the way the access saw it. */
static RATOS_NORETURN void out_of_bounds(const Place *p, int64_t byte, int bytes, const Node *at)
{
    const Object *o = p->object;
    int count = o->bytes / bytes;
    int64_t index = byte < 0 ? (byte - bytes + 1) / bytes : byte / bytes;
    vm_src.diag.object_addr = mem_address_of(p->region, o->first);
    vm_src.diag.access_index = index;
    vm_src.diag.access_count = count;
    if (count == 0) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "o bloco da linha %d tem %d byte(s), menos que um int: faltou '* sizeof(int)' no malloc?",
              o->line, o->bytes);
    }
    if (o->name[0] == 0) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: o bloco da linha %d tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              o->line, count, count - 1, (long long)index);
    }
    mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
          o->name, count, count - 1, (long long)index);
}

static void check_alive(const Object *o, const Node *at)
{
    if (o->freed) {
        mem_fault(FAULT_FREED, at, "uso depois do free: o bloco da linha %d foi liberado na linha %d", o->line, o->free_line);
    }
}

/* A place where bytes bytes can be read or written. */
static Place access_at(int32_t addr, int bytes, const Node *at)
{
    Place p = mem_locate(addr, at);
    check_alive(p.object, at);
    if (p.byte + bytes > p.object->bytes) {
        out_of_bounds(&p, p.byte, bytes, at);
    }
    if (bytes == 2 && addr % 2 != 0) {
        mem_fault(FAULT_WILD, at, "o endereço 0x%X não serve para um short: não é múltiplo de 2", (unsigned)addr);
    }
    if (bytes >= 4 && addr % 4 != 0) {
        mem_fault(FAULT_WILD, at, "o endereço 0x%X não serve para um int: não é múltiplo de 4", (unsigned)addr);
    }
    if (p.region == &mem_heap && bytes == 4 && at && vm_unsigned_rank(at->type)) {
        p.object->unsigned_values = true;
    }
    if (p.region == &mem_heap && (bytes == 1 || bytes == 2)) {
        p.object->unsigned_values = at && at->type == T_USHORT;
        p.object->real = false;
        p.object->unit = bytes; /* malloc does not say what a block is for; its use does */
    }
    return p;
}

static RATOS_NORETURN void garbage(const Object *o, int byte, int bytes, const Node *at)
{
    if (o->record) {
        mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: este campo de '%s' ainda não recebeu nenhum valor", o->name);
    }
    if (o->name[0] != 0) {
        mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: '%s[%d]' ainda não recebeu nenhum valor", o->name, byte / bytes);
    }
    mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: o elemento %d do bloco da linha %d ainda não recebeu nenhum valor",
          byte / bytes, o->line);
}

int8_t mem_byte_of(int32_t cell, int byte)
{
    return (int8_t)(uint8_t)((uint32_t)cell >> (8 * byte));
}

void mem_set_byte(int32_t *cell, int byte, int32_t value)
{
    uint32_t mask = 0xFFu << (8 * byte);
    *cell = (int32_t)(((uint32_t)*cell & ~mask) | (((uint32_t)value & 0xFFu) << (8 * byte)));
}

/* Quoted texts never change: nobody races for them. */
static void used(const Place *p, int bytes, bool writes, const Node *at)
{
    if (thr_watching && p->region != &mem_texts) {
        const ThreadArea area = p->region == &mem_stack ? AREA_STACK : p->region == &mem_heap ? AREA_HEAP : AREA_GLOBALS;
        thr_use(area, p->object->first * 4 + p->byte, bytes, writes, p->object->name, at);
    }
}

int32_t mem_load(int32_t addr, int bytes, const Node *at)
{
    Place p = access_at(addr, bytes, at);
    int cell = p.object->first + p.byte / 4;
    int byte = p.byte % 4;
    int needed = ((1 << bytes) - 1) << byte;
    if ((p.region->written[cell] & needed) != needed) {
        vm_src.diag.object_addr = mem_address_of(p.region, p.object->first);
        vm_src.diag.access_index = p.byte / bytes;
        vm_src.diag.access_count = p.object->bytes / bytes;
        garbage(p.object, p.byte, bytes, at);
    }
    used(&p, bytes, false, at);
    if (bytes == 2) return (uint16_t)((uint32_t)p.region->cell[cell] >> (8 * byte));
    return bytes == 1 ? mem_byte_of(p.region->cell[cell], byte) : p.region->cell[cell];
}

static void check_writable(const Place *p, const Node *at)
{
    if (p->region == &mem_texts) {
        mem_fault(FAULT_READ_ONLY, at, "um texto entre aspas não pode ser mudado: copie para um vetor, como em char s[] = \"...\"");
    }
}

void mem_store(int32_t addr, int32_t value, int bytes, const Node *at)
{
    Place p = access_at(addr, bytes, at);
    check_writable(&p, at);
    used(&p, bytes, true, at);
    int cell = p.object->first + p.byte / 4;
    if (bytes < 4) {
        for (int i = 0; i < bytes; i++) {
            int byte = p.byte % 4 + i;
            mem_set_byte(&p.region->cell[cell], byte, (int32_t)((uint32_t)value >> (8 * i)));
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

double mem_unpack_real(uint32_t low, uint32_t high, int bytes)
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
    if (p.region == &mem_heap) {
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
    return mem_unpack_real(low, high, bytes);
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
    Place d = mem_locate(to, at);
    Place s = mem_locate(from, at);
    check_alive(d.object, at);
    check_alive(s.object, at);
    check_writable(&d, at);
    if (bytes < 0 || (int64_t)d.byte + bytes > d.object->bytes || (int64_t)s.byte + bytes > s.object->bytes) {
        const Place *p = bytes < 0 || (int64_t)d.byte + bytes > d.object->bytes ? &d : &s;
        out_of_bounds(p, bytes < 0 ? (int64_t)(uint32_t)bytes : p->object->bytes, p->object->unit, at);
    }
    used(&s, bytes, false, at);
    used(&d, bytes, true, at);
    for (int i = 0; i < bytes; i++) {
        int a = d.object->first * 4 + d.byte + i;
        int b = s.object->first * 4 + s.byte + i;
        mem_set_byte(&d.region->cell[a / 4], a % 4, mem_byte_of(s.region->cell[b / 4], b % 4));
        int known = s.region->written[b / 4] >> (b % 4) & 1;
        d.region->written[a / 4] = (uint8_t)((d.region->written[a / 4] & ~(1 << a % 4)) | known << a % 4);
    }
}

int32_t mem_offset(int32_t addr, int64_t elements, int bytes, const Node *at)
{
    Place p = mem_locate(addr, at);
    check_alive(p.object, at);
    int64_t limit = (INT64_MAX - p.object->bytes) / (bytes > 0 ? bytes : 1);
    if (elements < -limit || elements > limit) {
        out_of_bounds(&p, elements < 0 ? -((int64_t)p.object->bytes + bytes) : (int64_t)p.object->bytes + bytes, bytes, at);
    }
    int64_t byte = p.byte + elements * bytes;
    if (byte < 0 || byte > p.object->bytes) {
        out_of_bounds(&p, byte, bytes, at);
    }
    return mem_address_of(p.region, p.object->first) + (int32_t)byte;
}

int32_t mem_distance(int32_t a, int32_t b, int bytes, const Node *at)
{
    Place pa = mem_locate(a, at);
    Place pb = mem_locate(b, at);
    if (pa.object != pb.object) {
        mem_fault(FAULT_WILD, at, "a distância entre ponteiros só existe dentro do mesmo vetor ou bloco");
    }
    return (pa.byte - pb.byte) / bytes;
}

int32_t mem_field(int32_t addr, int offset, int bytes, const Node *at)
{
    Place p = mem_locate(addr, at);
    check_alive(p.object, at);
    if (p.object->bytes < bytes) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "o bloco da linha %d tem %d byte(s), e esta struct ocupa %d: use malloc(sizeof(...))",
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
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: são %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              limit, limit - 1, (long long)index);
    }
}
