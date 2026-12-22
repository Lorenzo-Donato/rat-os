#include "vm/vm.h"

#include <string.h>

#include "vm/program.h"

/* What a compiled program is made of, for missions that ask for a
 * technique and not for a spelling, and for feedback that recognizes
 * how the player actually solved the mission. */

static const Node *at(int node)
{
    return &vm_prog.nodes[node];
}

static bool is_reading(const Node *n)
{
    return n->kind == N_VAR || n->kind == N_LOAD || n->kind == N_SET || n->kind == N_PUT;
}

/* True if the expression, or a part of it, reads a variable. */
static bool reads_variable(int e)
{
    if (e < 0) {
        return false;
    }
    const Node *n = at(e);
    if (is_reading(n)) {
        return true;
    }
    if (n->kind == N_CALL || n->kind == N_HOST || n->kind == N_LIB) {
        for (int arg = n->b; arg >= 0; arg = at(arg)->next) {
            if (reads_variable(arg)) {
                return true;
            }
        }
        return false;
    }
    return reads_variable(n->a) || reads_variable(n->b) || reads_variable(n->c);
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

/* Walks a statement/expression tree to record call edges and nested loops. */
static void walk_ast(int node, int cur_func, int loop_depth,
                     bool edges[VM_MAX_FUNCS][VM_MAX_FUNCS], bool *nested)
{
    for (int id = node; id >= 0; id = at(id)->next) {
        const Node *n = at(id);
        bool is_loop = (n->kind == S_FOR || n->kind == S_WHILE || n->kind == S_DO);
        if (is_loop && loop_depth > 0) {
            *nested = true;
        }
        if (n->kind == N_CALL && !n->indirect && cur_func >= 0 && cur_func < VM_MAX_FUNCS &&
            n->value >= 0 && n->value < VM_MAX_FUNCS) {
            edges[cur_func][n->value] = true;
        }
        int next_depth = loop_depth + (is_loop ? 1 : 0);
        if (n->a >= 0) walk_ast(n->a, cur_func, next_depth, edges, nested);
        if (n->b >= 0) walk_ast(n->b, cur_func, next_depth, edges, nested);
        if (n->c >= 0) walk_ast(n->c, cur_func, next_depth, edges, nested);
        if (n->d >= 0) walk_ast(n->d, cur_func, next_depth, edges, nested);
    }
}

void vm_facts(int file, VmFacts *out)
{
    memset(out, 0, sizeof *out);
    if (file < 0 || file >= vm_src.count) {
        return;
    }
    out->includes = vm_src.included[file];
    out->shape = 2166136261u;
    for (int i = 0; i < vm_prog.node_count; i++) {
        const Node *n = at(i);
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
        if (n->kind == N_ALLOC && n->op == 1) {
            out->uses_calloc = true;
        }
        if (n->kind == N_HOST && vm_prog.host != NULL && n->value >= 0 && n->value < vm_prog.host->func_count &&
            strcmp(vm_prog.host->funcs[n->value].name, "ler") == 0) {
            out->ler_calls++;
        }
        for (int arg = n->kind == S_PRINTF ? n->b : -1; arg >= 0; arg = at(arg)->next) {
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
            walk_ast(vm_prog.funcs[f].body, f, 0, edges, &out->nested_loops);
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
