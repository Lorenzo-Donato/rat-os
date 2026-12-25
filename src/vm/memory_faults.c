/* The memory of a program: which variable, element or field a bad access
 * hit, written the way the program writes it: p.itens[2].peso. */
#include <stdio.h>
#include <string.h>

#include "vm/memory.h"
#include "vm/memory_parts.h"

/* What is looked for from the start of an object: the value at a byte or,
 * with limit, the array of so many elements that starts there. */
typedef struct {
    VmType type;
    int limit;
    bool rows;   /* the array is a matrix */
    bool exact;  /* type must match: members of a union share their bytes */
    char *out;   /* VM_PLACE_BYTES */
} Search;

static const VmStruct *record_of(VmType t)
{
    return &vm_prog.structs[t / 4 - BASE_STRUCT];
}

const char *mem_field_name(const Node *field)
{
    return record_of(field->record)->fields[field->field].name;
}

/* True if an outer struct has one of type inner at byte. */
static bool has_record(VmType outer, int byte, VmType inner)
{
    if (outer == inner && byte == 0) {
        return true;
    }
    const VmStruct *r = record_of(outer);
    for (int i = 0; i < r->field_count; i++) {
        const VmField *f = &r->fields[i];
        int size = vm_type_bytes(f->type);
        int bytes = size * (f->length > 0 ? f->length : 1) * (f->row > 0 ? f->row : 1);
        int at = byte - f->offset;
        if (vm_is_struct(f->type) && at >= 0 && at < bytes && has_record(f->type, at % size, inner)) {
            return true;
        }
    }
    return false;
}

/* A struct inside the one already known there says less than it. */
void mem_note_record(Object *block, VmType record, int byte)
{
    int inside = byte - block->type_byte;
    if (block->type != record && vm_is_struct(block->type) && inside >= 0 && has_record(block->type, inside, record)) {
        return;
    }
    block->type = record;
    block->type_byte = byte;
}

static void append(const Search *s, const char *text)
{
    size_t used = strlen(s->out);
    snprintf(s->out + used, VM_PLACE_BYTES - used, "%s", text);
}

static bool find(const Search *s, VmType type, int length, int row, int byte);

static bool find_field(const Search *s, VmType type, int byte)
{
    const VmStruct *r = record_of(type);
    size_t used = strlen(s->out);
    for (int i = 0; i < r->field_count; i++) {
        const VmField *f = &r->fields[i];
        int bytes = vm_type_bytes(f->type) * (f->length > 0 ? f->length : 1) * (f->row > 0 ? f->row : 1);
        if (byte < f->offset || byte >= f->offset + bytes) {
            continue;
        }
        append(s, ".");
        append(s, f->name);
        if (find(s, f->type, f->length, f->row, byte - f->offset)) {
            return true;
        }
        s->out[used] = 0;
    }
    return false; /* the empty bytes between two fields */
}

/* Goes from an object of this shape into the part of it at byte. */
static bool find(const Search *s, VmType type, int length, int row, int byte)
{
    if (length > 0) {
        if (byte == 0 && s->limit == length && s->rows == (row > 0) && s->type == type) {
            return true;
        }
        int step = vm_type_bytes(type) * (row > 0 ? row : 1);
        char index[16];
        snprintf(index, sizeof index, "[%d]", byte / step);
        append(s, index);
        return find(s, type, row, 0, byte % step);
    }
    if (vm_is_struct(type)) {
        return find_field(s, type, byte);
    }
    return s->limit == 0 && (!s->exact || s->type == type);
}

/* Writes the place in the diagnostic. False if it has no name. */
static bool name_place(const Object *o, int byte, VmType type, int limit, bool rows)
{
    char *out = vm_src.diag.place;
    for (int exact = 1; exact >= 0; exact--) {
        Search s = {type, limit, rows, exact != 0, out};
        out[0] = 0;
        if (o->name[0] != 0) {
            append(&s, o->name);
            if (find(&s, o->type, o->length, o->row, byte)) {
                return true;
            }
            continue;
        }
        /* a block is known by the last struct the program found in it */
        int inside = byte - o->type_byte;
        if (!vm_is_struct(o->type) || inside < 0 || inside >= vm_type_bytes(o->type)) {
            break;
        }
        int size = vm_type_bytes(o->type);
        bool several = !record_of(o->type)->flexible && o->bytes >= 2 * size && o->type_byte % size == 0;
        if (several) {
            snprintf(out, VM_PLACE_BYTES, "[%d]", o->type_byte / size);
        }
        if (find(&s, o->type, 0, 0, inside)) {
            if (!several) { /* ".x" of the only one is "->x" */
                memmove(out + 2, out + 1, VM_PLACE_BYTES - 2);
                memcpy(out, "->", 2);
                out[VM_PLACE_BYTES - 1] = 0;
            }
            return true;
        }
    }
    out[0] = 0;
    return false;
}

static void point_at(const Place *p, int64_t index, int count)
{
    vm_src.diag.object_addr = mem_address_of(p->region, p->object->first);
    vm_src.diag.access_index = index;
    vm_src.diag.access_count = count;
}

static void append_index(int64_t index)
{
    char *out = vm_src.diag.place;
    size_t used = strlen(out);
    snprintf(out + used, VM_PLACE_BYTES - used, "[%lld]", (long long)index);
}

/* True for m[i][j]: the element is there to be reached through its row. */
static bool through_row(const Node *at)
{
    const Node *element = at->kind != N_OFFSET && at->a >= 0 ? vm_node(at->a) : at;
    return element->kind == N_OFFSET && element->cells > 0 && vm_node(element->a)->kind == N_OFFSET && vm_node(element->a)->limit > 0;
}

/* index and count in elements of bytes bytes, the way the access saw it. */
RATOS_NORETURN void mem_out_of_bounds(const Place *p, int64_t byte, int bytes, const Node *at)
{
    const Object *o = p->object;
    if (o->row > 0 && bytes == vm_type_bytes(o->type) && through_row(at)) {
        bytes *= o->row; /* the column was checked: it is the row that does not exist */
    }
    int count = o->bytes / bytes;
    int64_t index = byte < 0 ? (byte - bytes + 1) / bytes : byte / bytes;
    point_at(p, index, count);
    if (count == 0) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "o bloco da linha %d tem %d byte(s), menos que um int: faltou '* sizeof(int)' no malloc?",
              o->line, o->bytes);
    }
    if (o->name[0] == 0) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: o bloco da linha %d tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              o->line, count, count - 1, (long long)index);
    }
    if (o->record && bytes % vm_type_bytes(o->type) != 0) { /* bytes of a struct are not its elements */
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' ocupa %d byte(s), e o acesso chegou ao byte %lld",
              o->name, o->bytes, (long long)byte);
    }
    snprintf(vm_src.diag.place, VM_PLACE_BYTES, "%s", o->name);
    append_index(index);
    mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
          o->name, count, count - 1, (long long)index);
}

RATOS_NORETURN void mem_garbage(const Place *p, int bytes, const Node *at)
{
    const Object *o = p->object;
    bool as_written = vm_scalar_bytes(at->type) == bytes || at->type == T_DOUBLE; /* a double is read in halves */
    VmType type = as_written ? at->type : bytes == 1 ? T_CHAR : T_INT;
    point_at(p, p->byte / o->unit, o->bytes / o->unit);
    if (name_place(o, p->byte, type, 0, false)) {
        if (o->name[0] != 0) {
            mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: '%s' ainda não recebeu nenhum valor", vm_src.diag.place);
        }
        mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: '%s' do bloco da linha %d ainda não recebeu nenhum valor", vm_src.diag.place, o->line);
    }
    if (o->name[0] != 0) {
        mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: o byte %d de '%s' ainda não recebeu nenhum valor", p->byte, o->name);
    }
    mem_fault(FAULT_UNWRITTEN, at, "leitura de lixo: o elemento %d do bloco da linha %d ainda não recebeu nenhum valor",
          p->byte / vm_scalar_bytes(type), o->line);
}

void mem_check_index(int32_t addr, int64_t index, const Node *at)
{
    int limit = at->cells;
    if (index >= 0 && (index < limit || (index == limit && !at->strict))) {
        return;
    }
    Place p = mem_locate(addr, at);
    point_at(&p, index, limit);
    VmType element = at->type - 1;
    const bool rows = vm_is_row(element);
    while (vm_is_row(element)) {
        element = vm_row(element)->type;
    }
    if (!name_place(p.object, p.byte, element, limit, rows || at->limit > 0)) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: são %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              limit, limit - 1, (long long)index);
    }
    char array[VM_PLACE_BYTES];
    memcpy(array, vm_src.diag.place, sizeof array);
    append_index(index);
    if (p.object->name[0] == 0) {
        mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' do bloco da linha %d tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
              array, p.object->line, limit, limit - 1, (long long)index);
    }
    mem_fault(FAULT_OUT_OF_BOUNDS, at, "acesso fora do limite: '%s' tem %d elemento(s), índices 0 a %d, e o índice usado foi %lld",
          array, limit, limit - 1, (long long)index);
}
