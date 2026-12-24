/* The machine: calls of functions, of the host and of the heap. */
#include "vm/lib.h"
#include "vm/machine_parts.h"
#include "vm/memory.h"
#include "vm/types.h"

int32_t vm_call_function(int f, const int32_t *args, const double *reals, int argc, int result_slot, const Node *from)
{
    const FuncEntry *fn = &vm_prog.funcs[f];
    if (vm_call_depth >= VM_CALL_DEPTH) {
        vm_fail_node(from, "a pilha de chamadas estourou: mais de %d chamadas aninhadas (recursão sem fim?)", VM_CALL_DEPTH);
    }
    /* A record returned is copied into the caller's frame: find its place
     * while that frame is still the current one. */
    const bool record = vm_is_struct(fn->returns);
    const int record_bytes = record ? type_bytes(fn->returns) : 0;
    int32_t result_at = 0;
    if (record) {
        if (result_slot < 0) {
            vm_fail_node(from, "'%s' devolve struct ou union, e não há lugar para guardar o retorno", fn->name);
        }
        result_at = mem_slot_address(result_slot);
        mem_declare_temp(fn->name, fn->returns, result_slot, record_bytes);
    }
    if (!mem_push_frame(fn->cells)) {
        vm_fail_node(from, "a pilha de chamadas estourou: sem espaço para as variáveis de '%s'", fn->name);
    }
    int mark = mem_scope_mark();
    vm_calls[vm_call_depth++] = f;
    if (vm_coverage != NULL && f >= 0 && f < VM_MAX_FUNCS && vm_coverage->calls[f] < UINT16_MAX) {
        vm_coverage->calls[f]++;
    }
    for (int i = 0; i < argc; i++) {
        const Param *p = &fn->params[i];
        if (vm_real(p->type)) {
            mem_declare_record(p, vm_scalar_bytes(p->type));
            mem_write_real(mem_slot_address(p->slot), p->type, reals[i], from);
        } else if (vm_is_struct(p->type)) {
            int bytes = vm_prog.structs[p->type / 4 - BASE_STRUCT].bytes;
            mem_declare_record(p, bytes);
            mem_copy(mem_slot_address(p->slot), args[i], bytes, from);
        } else {
            mem_declare_param(p, p->slot, vm_fit(p->type, args[i]));
        }
    }
    vm_exec(fn->body);
    if (vm_flow != FLOW_RETURN) vm_real_return = 0;
    int32_t result = 0;
    if (vm_flow == FLOW_RETURN && record) {
        mem_copy(result_at, vm_return_value, record_bytes, from); /* before the frame goes */
        result = result_at;
    } else if (vm_flow == FLOW_RETURN && !vm_real(fn->returns)) {
        result = vm_fit(fn->returns, vm_return_value);
    } else if (record) {
        vm_fail_node(from, "'%s' devolve struct ou union e terminou sem return", fn->name);
    }
    vm_flow = FLOW_NEXT;
    vm_call_depth--;
    mem_scope_end(mark);
    mem_pop_frame();
    return result;
}

/* Going through many bytes at once is not free: a step for every four. */
static void spend_bytes(int bytes, const Node *n)
{
    vm_steps += bytes / 4;
    if (bytes > 0 && vm_steps > vm_step_limit) {
        vm_src.phase = VM_ERR_STEPS;
        vm_fail_node(n, "o programa passou de %d passos sem terminar (laço sem fim, ou a mesma conta refeita muitas vezes?)", vm_step_limit);
    }
}

int32_t vm_eval_call(const Node *n)
{
    int32_t args[VM_MAX_PARAMS];
    double reals[VM_MAX_PARAMS];
    int argc = 0;
    for (int a = n->b; a >= 0 && argc < VM_MAX_PARAMS; a = vm_node(a)->next) {
        VmType type = n->kind == N_CALL ? vm_prog.funcs[n->value].params[argc].type : T_INT;
        if (vm_real(type)) reals[argc] = vm_rounded(vm_eval_real(a), type, n);
        else args[argc] = vm_converted(a, type);
        argc++;
    }
    vm_tick(n);
    if (n->kind == N_CALL) {
        int f = n->indirect ? vm_eval(n->a) : n->value;
        if (n->indirect && (f < 0 || f >= vm_prog.func_count || vm_prog.funcs[f].body < 0 ||
                            !same_callback(&vm_prog.funcs[f], &vm_prog.funcs[n->value]))) {
            vm_fail_in(n->file, n->line, n->col, "assinatura de função incompatível");
        }
        return vm_call_function(f, args, reals, argc, n->result, n);
    }
    if (n->kind == N_LIB) {
        int work = 0;
        int32_t value = lib_call(n->value, args, n, &work);
        spend_bytes(work, n);
        return value;
    }
    const Node *saved = vm_host_call;
    vm_host_call = n;
    if (vm_host_called != NULL) {
        vm_host_called[n->value] = 1;
    }
    int32_t r = vm_prog.host->funcs[n->value].fn(vm_prog.host->ctx, args, argc);
    vm_host_call = saved;
    return r;
}

static int32_t resize(const Node *n)
{
    int32_t addr = vm_eval(n->a);
    int64_t bytes = (uint32_t)vm_eval(n->b);
    int moved = 0;
    vm_tick(n);
    int32_t got = mem_resize(addr, bytes, &moved, n);
    spend_bytes(moved, n);
    return got;
}

static int32_t allocate(const Node *n)
{
    uint64_t a = (uint32_t)vm_eval(n->a);
    uint64_t b = n->b >= 0 ? (uint32_t)vm_eval(n->b) : 1;
    int64_t bytes = a > VM_HEAP_CELLS * 4 || b > VM_HEAP_CELLS * 4 ? -1 : (int64_t)(a * b);
    vm_tick(n);
    return mem_alloc(bytes, n->value == ALLOC_ZEROED, n);
}

int32_t vm_eval_alloc(const Node *n)
{
    int32_t got = n->value == ALLOC_RESIZED ? resize(n) : allocate(n);
    if (vm_coverage != NULL && vm_call_depth > 0) {
        const int f = vm_calls[vm_call_depth - 1];
        if (f >= 0 && f < VM_MAX_FUNCS && vm_coverage->allocs[f] < UINT16_MAX) {
            vm_coverage->allocs[f]++;
        }
    }
    return got;
}

int32_t vm_eval_free(const Node *n)
{
    int32_t addr = vm_eval(n->a);
    vm_tick(n);
    mem_free(addr, n);
    return 0;
}
