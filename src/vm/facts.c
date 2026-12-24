#include "vm/vm.h"

#include <string.h>

#include "vm/program.h"

/* What a compiled program is made of, for missions that ask for a
 * technique and not for a spelling, and for feedback that recognizes
 * how the player actually solved the mission. */

static bool is_reading(const Node *n)
{
    return n->kind == N_VAR || n->kind == N_LOAD || n->kind == N_SET || n->kind == N_PUT;
}

/* True if the expression, or a part of it, reads a variable (iterative, bounded). */
static bool reads_variable(int root)
{
    if (root < 0 || root >= vm_prog.node_count) {
        return false;
    }
    static int stack[VM_MAX_NODES];
    static bool seen[VM_MAX_NODES];
    memset(seen, 0, sizeof seen);
    int sp = 0;
    stack[sp++] = root;
    seen[root] = true;
    while (sp > 0) {
        int id = stack[--sp];
        const Node *n = vm_node(id);
        if (is_reading(n)) {
            return true;
        }
        if (n->kind == N_CALL || n->kind == N_HOST || n->kind == N_LIB) {
            for (int arg = n->b; arg >= 0 && arg < vm_prog.node_count; arg = vm_node(arg)->next) {
                if (!seen[arg] && sp < VM_MAX_NODES) {
                    seen[arg] = true;
                    stack[sp++] = arg;
                }
            }
        } else {
            const int kids[3] = {n->a, n->b, n->c};
            for (int i = 0; i < 3; i++) {
                int k = kids[i];
                if (k >= 0 && k < vm_prog.node_count && !seen[k] && sp < VM_MAX_NODES) {
                    seen[k] = true;
                    stack[sp++] = k;
                }
            }
        }
    }
    return false;
}

/* True if a program without a system under it could not do this. */
static bool needs_system(NodeKind kind)
{
    return kind == S_PRINTF || kind == N_LIB || kind == N_HOST || kind == N_ALLOC || kind == N_FREE || kind == N_THREAD;
}

static uint32_t add_shape(uint32_t h, const Node *n)
{
    const int parts[] = {(int)n->kind, (int)n->type, (int)n->op, n->value, n->slot, n->cells, n->argc};
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        h = (h ^ (uint32_t)parts[i]) * 16777619u;
    }
    for (const char *p = n->fmt; *p != 0; p++) {
        h = (h ^ (unsigned char)*p) * 16777619u;
    }
    return h;
}

typedef struct {
    int node;
    int loop_depth;
} WalkItem;

typedef struct {
    WalkItem item[VM_MAX_NODES];
    bool seen[VM_MAX_NODES];
    int count;
} Walk;

/* Adds a list of statements or arguments, each node once. */
static void walk_push(Walk *w, int first, int loop_depth)
{
    for (int id = first; id >= 0 && id < vm_prog.node_count; id = vm_node(id)->next) {
        if (!w->seen[id] && w->count < VM_MAX_NODES) {
            w->seen[id] = true;
            w->item[w->count++] = (WalkItem){id, loop_depth};
        }
    }
}

static bool is_loop(NodeKind kind)
{
    return kind == S_FOR || kind == S_WHILE || kind == S_DO;
}

/* Walks a statement/expression tree iteratively (stack-safe on deep ASTs) to
 * record what the function calls and its nested loops. */
static void walk_ast(int root, bool calls[VM_MAX_FUNCS], bool *nested)
{
    static Walk w;
    memset(w.seen, 0, sizeof w.seen);
    w.count = 0;
    walk_push(&w, root, 0);
    while (w.count > 0) {
        const WalkItem cur = w.item[--w.count];
        const Node *n = vm_node(cur.node);
        const int depth = cur.loop_depth + is_loop(n->kind);
        *nested = *nested || (is_loop(n->kind) && depth > 1);
        if (n->kind == N_CALL && !n->indirect && n->value >= 0 && n->value < VM_MAX_FUNCS) {
            calls[n->value] = true;
        }
        walk_push(&w, n->a, depth);
        walk_push(&w, n->b, depth);
        walk_push(&w, n->c, depth);
        walk_push(&w, n->d, depth);
    }
}

/* Is it a call to the host's function of this name? */
static bool calls_host(const Node *n, const char *name)
{
    return n->kind == N_HOST && vm_prog.host != NULL && n->value >= 0 && n->value < vm_prog.host->func_count &&
           strcmp(vm_prog.host->funcs[n->value].name, name) == 0;
}

static bool prints_variable(const Node *n)
{
    for (int arg = n->kind == S_PRINTF ? n->b : -1; arg >= 0; arg = vm_node(arg)->next) {
        if (reads_variable(arg)) {
            return true;
        }
    }
    return false;
}

static void count_flow(const Node *n, VmFacts *out)
{
    out->whiles += n->kind == S_WHILE;
    out->fors += n->kind == S_FOR;
    out->loops += is_loop(n->kind);
    out->branches += n->kind == S_IF || n->kind == S_SWITCH || n->kind == N_COND;
    out->ternaries += n->kind == N_COND;
    out->indirect_calls += n->kind == N_CALL && n->indirect;
}

static void count_data(const Node *n, VmFacts *out)
{
    out->variables += n->kind == S_DECL;
    out->arrays += n->kind == S_DECL && n->array;
    out->modulos += n->kind == N_BIN && n->op == OP_MOD;
    out->bit_ops += n->op >= OP_BAND && n->op <= OP_SHR;
    out->type_puns += n->kind == N_CAST && n->value != 0;
    out->pointer_ops += n->kind == N_LOAD || n->kind == N_OFFSET || n->kind == N_PUT || n->kind == S_STORE;
    out->allocations += n->kind == N_ALLOC;
    out->uses_calloc = out->uses_calloc || (n->kind == N_ALLOC && n->value == ALLOC_ZEROED);
}

typedef bool Calls[VM_MAX_FUNCS][VM_MAX_FUNCS];

/* From "a calls b" to "a reaches b", whatever comes between. */
static void close_calls(Calls calls, int count)
{
    for (int k = 0; k < count; k++) {
        for (int i = 0; i < count; i++) {
            for (int j = 0; calls[i][k] && j < count; j++) {
                calls[i][j] = calls[i][j] || calls[k][j];
            }
        }
    }
}

/* The functions of the file: loops inside loops, and direct or mutual recursion. */
static void look_at_functions(int file, VmFacts *out)
{
    Calls calls;
    const int count = vm_prog.func_count < VM_MAX_FUNCS ? vm_prog.func_count : VM_MAX_FUNCS;
    memset(calls, 0, sizeof calls);
    for (int f = 0; f < count; f++) {
        if (vm_prog.funcs[f].file == file && vm_prog.funcs[f].body >= 0) {
            out->functions++;
            walk_ast(vm_prog.funcs[f].body, calls[f], &out->nested_loops);
        }
    }
    close_calls(calls, count);
    for (int f = 0; f < count; f++) {
        out->recursive = out->recursive || (vm_prog.funcs[f].file == file && calls[f][f]);
    }
}

void vm_facts(int file, VmFacts *out)
{
    memset(out, 0, sizeof *out);
    if (file < 0 || file >= vm_src.count) {
        return;
    }
    out->includes = vm_src.included[file];
    out->hosted_uses = vm_src.hosted[file];
    out->shape = 2166136261u;
    for (int i = 0; i < vm_prog.node_count; i++) {
        const Node *n = vm_node(i);
        if (n->file != file) {
            continue;
        }
        out->shape = add_shape(out->shape, n);
        count_flow(n, out);
        count_data(n, out);
        out->hosted_uses += needs_system(n->kind);
        out->ler_calls += calls_host(n, "ler");
        out->prints_variable = out->prints_variable || prints_variable(n);
    }
    look_at_functions(file, out);
}
