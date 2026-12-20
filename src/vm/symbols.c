#include "vm/symbols.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

static bool visible[VM_MAX_FUNCS];
static int cur_func;
static VarEntry vars[VM_MAX_GLOBALS + VM_MAX_VARS]; /* the globals this file knows come first */
static int outer_count;
static int unit;
static int var_count;
static int scope_depth;
static int cell_count;

/* --- unit and function -------------------------------------------------------- */

void sym_unit_begin(int file)
{
    memset(visible, 0, sizeof visible);
    unit = file;
    cur_func = -1;
    outer_count = 0;
    var_count = 0;
    scope_depth = 0;
}

void sym_function_begin(int func)
{
    if (cur_func < 0) {
        outer_count = var_count;
    }
    cur_func = func;
    var_count = outer_count;
    scope_depth = 0;
    cell_count = 0;
}

void sym_function_end(void)
{
    var_count = outer_count;
    cur_func = -1;
    scope_depth = 0;
}

int sym_unit(void)
{
    return unit;
}

bool sym_outside(void)
{
    return cur_func < 0;
}

int sym_function(void)
{
    return cur_func;
}

int sym_function_cells(void)
{
    return cell_count;
}

void sym_set_visible(int func)
{
    visible[func] = true;
}

/* --- variables ---------------------------------------------------------------- */

void sym_scope_enter(void)
{
    scope_depth++;
}

void sym_scope_exit(void)
{
    while (var_count > outer_count && vars[var_count - 1].depth >= scope_depth) {
        var_count--;
        if (!vars[var_count].read) {
            parse_warn(vars[var_count].line, vars[var_count].col,
                        "'%s' foi declarada e nunca lida", vars[var_count].name);
        }
    }
    scope_depth--;
}

VarEntry *sym_var(const char *name)
{
    for (int i = var_count - 1; i >= 0; i--) {
        if (strcmp(vars[i].name, name) == 0) {
            return &vars[i];
        }
    }
    return NULL;
}

static VarEntry *add_name(const char *name, VmType type, int length, int row, int line, int col)
{
    const VarEntry *other = sym_var(name);
    if (other != NULL && other->depth == scope_depth) {
        vm_src.diag.related_line = other->line;
        vm_fail_at(line, col, "redeclaração de '%s' no mesmo escopo (primeira na linha %d)", name, other->line);
    }
    if (cur_func < 0 ? var_count == VM_MAX_GLOBALS : var_count - outer_count == VM_MAX_VARS) {
        vm_fail_at(line, col, "variáveis demais numa função (limite de %d)", VM_MAX_VARS);
    }
    VarEntry *v = &vars[var_count++];
    memset(v, 0, sizeof *v);
    vm_copy_name(v->name, name);
    v->type = type;
    v->length = length;
    v->row = row;
    v->depth = scope_depth;
    v->line = line;
    v->col = col;
    return v;
}

VarEntry *sym_declare(const char *name, VmType type, int length, int row, int line, int col)
{
    int bytes = type_bytes(type) * (length > 0 ? length : 1) * (row > 0 ? row : 1);
    /* one empty cell after each variable: "one past the end" of an array
     * is never the address of its neighbor */
    int cells = (bytes + 3) / 4 + 1;
    VarEntry *v = add_name(name, type, length, row, line, col);
    if (cell_count + cells > VM_FRAME_CELLS) {
        vm_fail_at(line, col, "as variáveis desta função não cabem na pilha (limite de %d bytes)", VM_FRAME_CELLS * 4);
    }
    v->slot = cell_count;
    cell_count += cells;
    return v;
}

/* Room for a value with no name, such as a record a call returns: the
 * caller's frame keeps it until the expression is done. */
int sym_reserve_bytes(int bytes, int line, int col)
{
    if (cur_func < 0) {
        vm_fail_at(line, col, "um valor sem nome só existe dentro de uma função");
    }
    const int cells = (bytes + 3) / 4 + 1; /* the empty cell after it, as the others have */
    if (cell_count + cells > VM_FRAME_CELLS) {
        vm_fail_at(line, col, "as variáveis desta função não cabem na pilha (limite de %d bytes)", VM_FRAME_CELLS * 4);
    }
    const int slot = cell_count;
    cell_count += cells;
    return slot;
}

VarEntry *sym_declare_static(int global, int line, int col)
{
    const VmGlobal *g = &vm_prog.globals[global];
    VarEntry *v = add_name(g->name, g->type, g->length, g->row, line, col);
    v->address = g->address;
    v->global = global;
    v->assigned = true; /* they start at zero */
    return v;
}

/* --- other names -------------------------------------------------------------- */

int sym_visible_func(const char *name)
{
    int f = vm_lookup_func(name, unit);
    return f >= 0 && visible[f] ? f : -1;
}

int sym_host_func(const char *name)
{
    if (vm_prog.host == NULL) {
        return -1;
    }
    for (int i = 0; i < vm_prog.host->func_count; i++) {
        if (strcmp(vm_prog.host->funcs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* True for a name of the host that a program may not use for its own. */
bool sym_host_owns(const char *name)
{
    int f = sym_host_func(name);
    return f >= 0 && (vm_prog.host->firm == 0 || f < vm_prog.host->firm);
}

int sym_host_const(const char *name)
{
    if (vm_prog.host == NULL) {
        return -1;
    }
    for (int i = 0; i < vm_prog.host->const_count; i++) {
        if (strcmp(vm_prog.host->consts[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* --- tokens ------------------------------------------------------------------- */

bool tok_is(const char *s)
{
    return vm_tok.kind == TK_PUNCT && strcmp(vm_tok.text, s) == 0;
}

bool tok_word(const char *s)
{
    return vm_tok.kind == TK_IDENT && strcmp(vm_tok.text, s) == 0;
}

const char *tok_desc(void)
{
    static char buf[48];
    switch (vm_tok.kind) {
    case TK_EOF:
        return vm_text("fim do arquivo");
    case TK_STR:
        return "string";
    default:
        snprintf(buf, sizeof buf, "%s", vm_tok.text);
        return buf;
    }
}

void tok_expect(const char *s)
{
    if (!tok_is(s)) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado '%s' antes de '%s'", s, tok_desc());
    }
    vm_next_token();
}

bool tok_accept(const char *punct)
{
    if (!tok_is(punct)) {
        return false;
    }
    vm_next_token();
    return true;
}

/* --- nodes and warnings ------------------------------------------------------- */

int node_new(NodeKind kind, int line, int col)
{
    if (vm_prog.node_count == VM_MAX_NODES) {
        vm_fail_at(line, col, "programa grande demais para a RatVM (limite de %d construções)", VM_MAX_NODES);
    }
    Node *n = &vm_prog.nodes[vm_prog.node_count];
    memset(n, 0, sizeof *n);
    n->kind = kind;
    n->file = vm_tok.file;
    n->line = line;
    n->col = col;
    n->a = n->b = n->c = n->d = -1;
    n->next = -1;
    n->result = -1;
    return vm_prog.node_count++;
}

void node_append(NodeList *list, int node)
{
    if (list->first < 0) {
        list->first = node;
    } else {
        vm_prog.nodes[list->last].next = node;
    }
    list->last = node;
}

void parse_warn(int line, int col, const char *fmt, ...)
{
    if (vm_prog.warning_count >= VM_MAX_WARNINGS) {
        return;
    }
    VmDiag *w = &vm_prog.warnings[vm_prog.warning_count++];
    snprintf(w->file, sizeof w->file, "%s", vm_src.names[vm_tok.file]);
    w->line = line;
    w->col = col;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(w->msg, sizeof w->msg, vm_text(fmt), ap);
    va_end(ap);
}
