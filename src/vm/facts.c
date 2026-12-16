#include "vm/vm.h"

#include <string.h>

#include "vm/program.h"

/* What a compiled program is made of, for missions that ask for a
 * technique and not for a spelling. */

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
        out->loops += n->kind == S_FOR || n->kind == S_WHILE || n->kind == S_DO;
        out->branches += n->kind == S_IF || n->kind == S_SWITCH || n->kind == N_COND;
        out->allocations += n->kind == N_ALLOC;
        for (int arg = n->kind == S_PRINTF ? n->b : -1; arg >= 0; arg = at(arg)->next) {
            out->prints_variable = out->prints_variable || reads_variable(arg);
        }
    }
}
