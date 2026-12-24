#include "vm/varargs.h"

#include <string.h>

#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/types.h"

enum { INDEX_BITS = 5, INDEX_MASK = (1 << INDEX_BITS) - 1 };
_Static_assert(VM_MAX_VARIADIC <= INDEX_MASK, "the index of an argument fits in a va_list");

/* One for each call on the stack; serial tells a call from an older one
 * that was at the same depth. */
static struct {
    VarArgs args;
    int32_t serial;
} packs[VM_CALL_DEPTH];
static int32_t last_serial;

int va_find(const char *name)
{
    static const char *const names[VA_COUNT] = {
        [VA_START] = "va_start", [VA_ARG] = "va_arg", [VA_END] = "va_end", [VA_COPY] = "va_copy"};
    for (int i = 0; i < VA_COUNT; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

VmType va_promoted(VmType t)
{
    return t == T_FLOAT ? T_DOUBLE : vm_promote(t);
}

void va_reset(void)
{
    for (int i = 0; i < VM_CALL_DEPTH; i++) {
        packs[i].serial = 0;
    }
    last_serial = 0;
}

void va_enter(int depth, const VarArgs *more)
{
    packs[depth].args = *more;
    packs[depth].serial = ++last_serial;
}

/* The call a va_list reads. Stops the program if there is none. */
static const VarArgs *pack_of(int32_t list, const Node *n)
{
    const int32_t serial = list >> INDEX_BITS;
    for (int i = vm_call_depth - 1; serial > 0 && i >= 0; i--) {
        if (vm_prog.funcs[vm_calls[i]].variadic && packs[i].serial == serial) {
            return &packs[i].args;
        }
    }
    vm_fail_node(n, "esta va_list não está aberta: chame va_start antes, e não use depois do va_end nem do return");
}

/* int and unsigned read each other, and void * reads any text or address. */
static bool may_read(VmType want, VmType got)
{
    return vm_signed(want) == vm_signed(got) ||
           (vm_is_pointer(want) && vm_is_pointer(got) && (want == T_VOID_PTR || got == T_VOID_PTR));
}

/* The argument va_arg asks for; the list moves on to the next. */
static int take(const Node *n, const VarArgs **from)
{
    const int32_t at = vm_eval(n->a);
    const int32_t list = mem_load(at, 4, n);
    const VarArgs *args = pack_of(list, n);
    const int i = list & INDEX_MASK;
    vm_tick(n);
    if (i >= args->count) {
        vm_fail_node(n, "va_arg pediu o argumento %d das reticências, e só vieram %d: em C isto lê lixo", i + 1, args->count);
    }
    if (!may_read(n->type, args->type[i])) {
        vm_fail_node(n, "va_arg pediu '%s', e o argumento %d das reticências é '%s': em C isto é indefinido", type_name(n->type), i + 1,
                     type_name(args->type[i]));
    }
    mem_store(at, list + 1, 4, n);
    *from = args;
    return i;
}

int32_t va_call(const Node *n)
{
    const VarArgs *args = NULL;
    if (n->value == VA_ARG) {
        const int i = take(n, &args);
        return args->whole[i];
    }
    const int32_t at = vm_eval(n->a);
    vm_tick(n);
    if (n->value == VA_START) {
        mem_store(at, packs[vm_call_depth - 1].serial << INDEX_BITS, 4, n);
    } else if (n->value == VA_COPY) {
        const int32_t list = mem_load(vm_eval(n->b), 4, n);
        pack_of(list, n);
        mem_store(at, list, 4, n);
    } else {
        pack_of(mem_load(at, 4, n), n);
        mem_store(at, 0, 4, n);
    }
    return 0;
}

double va_next_real(const Node *n)
{
    const VarArgs *args = NULL;
    const int i = take(n, &args);
    return args->real[i];
}
