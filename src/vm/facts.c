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

/* Walks a statement/expression tree iteratively (stack-safe on deep ASTs) to
 * record call edges and nested loops. */
static void walk_ast(int root, int cur_func,
                     bool edges[VM_MAX_FUNCS][VM_MAX_FUNCS], bool *nested)
{
    if (root < 0 || root >= vm_prog.node_count) {
        return;
    }
    static WalkItem stack[VM_MAX_NODES];
    static bool seen[VM_MAX_NODES];
    memset(seen, 0, sizeof seen);
    int sp = 0;
    for (int id = root; id >= 0 && id < vm_prog.node_count; id = vm_node(id)->next) {
        if (!seen[id] && sp < VM_MAX_NODES) {
            seen[id] = true;
            stack[sp++] = (WalkItem){id, 0};
        }
    }
    while (sp > 0) {
        WalkItem cur = stack[--sp];
        const Node *n = vm_node(cur.node);
        bool is_loop = (n->kind == S_FOR || n->kind == S_WHILE || n->kind == S_DO);
        if (is_loop && cur.loop_depth > 0) {
            *nested = true;
        }
        if (n->kind == N_CALL && !n->indirect && cur_func >= 0 && cur_func < VM_MAX_FUNCS &&
            n->value >= 0 && n->value < VM_MAX_FUNCS) {
            edges[cur_func][n->value] = true;
        }
        int next_depth = cur.loop_depth + (is_loop ? 1 : 0);
        const int kids[4] = {n->a, n->b, n->c, n->d};
        for (int i = 0; i < 4; i++) {
            for (int ch = kids[i]; ch >= 0 && ch < vm_prog.node_count; ch = vm_node(ch)->next) {
                if (!seen[ch] && sp < VM_MAX_NODES) {
                    seen[ch] = true;
                    stack[sp++] = (WalkItem){ch, next_depth};
                }
            }
        }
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
        out->variables += n->kind == S_DECL;
        out->arrays += (n->kind == S_DECL && n->array);
        out->whiles += n->kind == S_WHILE;
        out->fors += n->kind == S_FOR;
        out->loops += n->kind == S_FOR || n->kind == S_WHILE || n->kind == S_DO;
        out->branches += n->kind == S_IF || n->kind == S_SWITCH || n->kind == N_COND;
        out->ternaries += n->kind == N_COND;
        out->modulos += (n->kind == N_BIN && n->op == OP_MOD);
        out->pointer_ops += (n->kind == N_LOAD || n->kind == N_OFFSET || n->kind == N_PUT || n->kind == S_STORE);
        out->allocations += n->kind == N_ALLOC;
        out->bit_ops += n->op >= OP_BAND && n->op <= OP_SHR;
        out->indirect_calls += n->kind == N_CALL && n->indirect;
        out->hosted_uses += needs_system(n->kind);
        out->type_puns += n->kind == N_CAST && n->value != 0;
        if (n->kind == N_ALLOC && n->value == ALLOC_ZEROED) {
            out->uses_calloc = true;
        }
        if (n->kind == N_HOST && vm_prog.host != NULL && n->value >= 0 && n->value < vm_prog.host->func_count &&
            strcmp(vm_prog.host->funcs[n->value].name, "ler") == 0) {
            out->ler_calls++;
        }
        for (int arg = n->kind == S_PRINTF ? n->b : -1; arg >= 0; arg = vm_node(arg)->next) {
            out->prints_variable = out->prints_variable || reads_variable(arg);
        }
    }

    /* Function call graph for direct/mutual recursion and nested loop detection. */
    bool edges[VM_MAX_FUNCS][VM_MAX_FUNCS];
    memset(edges, 0, sizeof edges);
    int fc = vm_prog.func_count < VM_MAX_FUNCS ? vm_prog.func_count : VM_MAX_FUNCS;
    for (int f = 0; f < fc; f++) {
        if (vm_prog.funcs[f].file == file && vm_prog.funcs[f].body >= 0) {
            out->functions++;
            walk_ast(vm_prog.funcs[f].body, f, edges, &out->nested_loops);
        }
    }
    /* Transitive closure for mutual recursion */
    for (int k = 0; k < fc; k++) {
        for (int i = 0; i < fc; i++) {
            if (!edges[i][k]) continue;
            for (int j = 0; j < fc; j++) {
                if (edges[k][j]) edges[i][j] = true;
            }
        }
    }
    for (int f = 0; f < fc; f++) {
        if (vm_prog.funcs[f].file == file && edges[f][f]) {
            out->recursive = true;
            break;
        }
    }
}
