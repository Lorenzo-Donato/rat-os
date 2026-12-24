#include "vm/decl.h"

#include <stdio.h>
#include <string.h>

/* What is being declared: its shape, and its values so far. */
typedef struct {
    const char *name;
    VmType type;
    int length, row;
    bool sized;         /* its [] came inside, as in (*name[4])(int) */
    NodeList values;    /* S_INIT */
} Declared;

/* --- initializers ------------------------------------------------------------- */

static int new_init(Declared *d, VmType type, int offset, int line, int col)
{
    int n = node_new(S_INIT, line, col);
    vm_node(n)->type = type;
    vm_node(n)->value = offset;
    node_append(&d->values, n);
    return n;
}

static void init_value(Declared *d, VmType type, int offset, const char *what)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_expr();
    check_assignable(type, e, line, col, what);
    int n = new_init(d, type, offset, line, col);
    vm_node(n)->a = e;
    vm_node(n)->bytes = type_bytes(type);
}

/* "char s[8] = \"rato\"". Returns how many bytes it takes, with the \0. */
static int init_text(Declared *d, int offset, int length, const char *name)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    char text[256];
    int bytes = parse_text(text, sizeof text) + 1;
    if (length > 0 && bytes > length) {
        vm_fail_at(line, col, "'%s' tem %d byte(s), e este texto precisa de %d, com o \\0 do fim", name, length, bytes);
    }
    int n = new_init(d, T_CHAR_PTR, offset, line, col);
    memcpy(vm_node(n)->fmt, text, (size_t)bytes);
    vm_node(n)->bytes = bytes;
    return bytes;
}

static void init_struct(Declared *d, VmType type, int offset);

/* One element of an array, or one field. */
static void init_item(Declared *d, VmType type, int offset, const char *what)
{
    if (vm_is_struct(type) && tok_is("{")) {
        init_struct(d, type, offset);
    } else {
        init_value(d, type, offset, what);
    }
}

/* "{1, 2, 3}", or a list of rows. Returns how many elements came. */
static int init_array(Declared *d, VmType type, int length, int row, int offset, const char *name)
{
    if (row == 0 && (type == T_CHAR || type == T_UCHAR) && vm_tok.kind == TK_STR) {
        return init_text(d, offset, length, name);
    }
    int line = vm_tok.line;
    int col = vm_tok.col;
    int step = type_bytes(type) * (row > 0 ? row : 1);
    int count = 0;
    tok_expect("{");
    while (!tok_is("}")) {
        if (row > 0) {
            init_array(d, type, row, 0, offset + count * step, name);
        } else {
            init_item(d, type, offset + count * step, "o elemento do vetor");
        }
        count++;
        if (!tok_accept(",")) {
            break;
        }
    }
    tok_expect("}");
    if (length > 0 && count > length) {
        vm_fail_at(line, col, "'%s' tem %d elemento(s) e recebeu %d valores", name, length, count);
    }
    return count;
}

/* "{1, 2}" in the order of the fields, or "{.x = 1, .y = 2}". */
static void init_struct(Declared *d, VmType type, int offset)
{
    type_bytes(type); /* it has its fields */
    const VmStruct *s = &vm_prog.structs[type / 4 - BASE_STRUCT];
    int next = 0;
    tok_expect("{");
    while (!tok_is("}")) {
        if (s->is_union && next != 0) {
            vm_fail_at(vm_tok.line, vm_tok.col, "inicialize apenas um campo da union '%s'", s->name);
        }
        if (tok_accept(".")) {
            const VmField *f = vm_tok.kind == TK_IDENT ? type_field(type, vm_tok.text) : NULL;
            if (f == NULL) {
                vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não tem um campo '%s'", type_name(type), tok_desc());
            }
            next = (int)(f - s->fields);
            vm_next_token();
            tok_expect("=");
        }
        if (next == s->field_count) {
            vm_fail_at(vm_tok.line, vm_tok.col, "'%s' tem %d campo(s), e aqui há valores a mais", type_name(type), s->field_count);
        }
        const VmField *f = &s->fields[next++];
        if (f->flexible) {
            vm_fail_at(vm_tok.line, vm_tok.col, "'%s[]' não tem espaço aqui: peça struct e vetor juntos ao malloc", f->name);
        }
        if (f->length > 0) {
            init_array(d, f->type, f->length, f->row, offset + f->offset, f->name);
        } else {
            init_item(d, f->type, offset + f->offset, f->name);
        }
        if (!tok_accept(",")) {
            break;
        }
    }
    tok_expect("}");
}

/* After a name: "[4]", and the values of an array or a struct. Returns
 * true if there were any. */
static bool parse_shape(Declared *d, int line, int col)
{
    if (!tok_is("[") && !d->sized) {
        if (!vm_is_struct(d->type) || !tok_accept("=")) {
            return false;
        }
        init_item(d, d->type, 0, d->name);
        return true;
    }
    if (!d->sized) {
        parse_dimensions(&d->length, &d->row);
    }
    if (vm_is_struct(d->type) && vm_prog.structs[d->type / 4 - BASE_STRUCT].flexible) {
        vm_fail_at(line, col, "'%s' termina num vetor sem tamanho: não cabe em outra struct nem num vetor, só atrás de um ponteiro", type_name(d->type));
    }
    bool given = tok_accept("=");
    if (given) {
        int count = init_array(d, d->type, d->length, d->row, 0, d->name);
        d->length = d->length == 0 ? count : d->length;
    }
    if (d->length == 0) {
        vm_fail_at(line, col, "falta o tamanho de '%s': int %s[8]", d->name, d->name);
    }
    if (d->length * (d->row > 0 ? d->row : 1) > VM_MAX_ARRAY) {
        vm_fail_at(line, col, "um vetor da RatVM tem de 1 a %d elementos", VM_MAX_ARRAY);
    }
    return given;
}

static int bytes_of(const Declared *d)
{
    return type_bytes(d->type) * (d->length > 0 ? d->length : 1) * (d->row > 0 ? d->row : 1);
}

/* --- globals and static variables --------------------------------------------- */

static bool constant_node(int node)
{
    const Node *n = vm_node(node);
    switch (n->kind) {
    case N_NUM:
    case N_STATIC: return true;
    case N_NEG:
    case N_NOT:
    case N_CAST:
    case N_FIELD: return constant_node(n->a);
    case N_BIN:
    case N_OFFSET: return constant_node(n->a) && constant_node(n->b);
    default: return false;
    }
}

static void check_constants(const NodeList *values)
{
    for (int i = values->first; i >= 0; i = vm_node(i)->next) {
        if (vm_node(i)->a >= 0 && !constant_node(vm_node(i)->a)) {
            vm_fail_at(vm_node(i)->line, vm_node(i)->col, "uma variável global ou static começa com uma constante, não com uma conta feita durante a execução");
        }
    }
}

static int new_global(const Declared *d, int unit, int line, int col)
{
    int bytes = bytes_of(d);
    int cells = (bytes + 3) / 4 + 1;
    if (vm_prog.global_count == VM_MAX_GLOBALS || vm_prog.global_cells + cells > VM_GLOBAL_CELLS) {
        vm_fail_at(line, col, "as variáveis globais não cabem (limite de %d, com %d bytes ao todo)", VM_MAX_GLOBALS, VM_GLOBAL_CELLS * 4);
    }
    VmGlobal *g = &vm_prog.globals[vm_prog.global_count];
    memset(g, 0, sizeof *g);
    vm_copy_name(g->name, d->name);
    g->type = d->type;
    g->length = d->length;
    g->row = d->row;
    g->unit = unit;
    g->bytes = bytes;
    g->address = VM_GLOBAL_BASE + vm_prog.global_cells * 4;
    g->inits = -1;
    g->file = vm_tok.file;
    g->line = line;
    vm_prog.global_cells += cells;
    return vm_prog.global_count++;
}

static int find_global(const char *name, int unit)
{
    for (int i = 0; i < vm_prog.global_count; i++) {
        if (vm_prog.globals[i].unit == unit && strcmp(vm_prog.globals[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* The values of a static or global variable, plain ones included. */
static void static_values(Declared *d, int line, int col)
{
    if (!parse_shape(d, line, col) && d->length == 0 && tok_accept("=")) {
        init_value(d, d->type, 0, d->name);
    }
    check_constants(&d->values);
}

static void declare_global(const Declared *shape, Storage how, int line, int col)
{
    Declared d = *shape;
    const VmType type = d.type;
    const char *name = d.name;
    if (type == T_VOID) {
        vm_fail_at(line, col, "uma variável é 'int', 'int *' ou 'int **', não '%s'", type_name(type));
    }
    if (sym_host_owns(name) || vm_lookup_func(name, sym_unit()) >= 0) {
        vm_fail_at(line, col, "'%s' já é o nome de uma função", name);
    }
    static_values(&d, line, col);
    bool defines = !how.is_extern || d.values.first >= 0;
    int g = find_global(name, how.is_static ? sym_unit() : -1);
    if (g < 0) {
        g = new_global(&d, how.is_static ? sym_unit() : -1, line, col);
    } else {
        const VmGlobal *old = &vm_prog.globals[g];
        if (old->type != d.type || old->length != d.length || old->row != d.row) {
            vm_fail_at(line, col, "tipos conflitantes para '%s' (declarada antes em %s:%d)", name, vm_src.names[old->file], old->line);
        }
        if (old->defined && defines) {
            vm_fail_at(line, col, "múltipla definição de '%s'; a primeira está em %s:%d (num cabeçalho, use extern)", name,
                       vm_src.names[old->file], old->line);
        }
    }
    VmGlobal *entry = &vm_prog.globals[g];
    if (defines) {
        entry->defined = true;
        entry->inits = d.values.first;
        entry->file = vm_tok.file;
        entry->line = line;
    }
    if (sym_var(name) == NULL) {
        VarEntry *v = sym_declare_static(g, line, col);
        v->constant = how.is_const && !vm_is_pointer(type);
    }
}

void parse_global(VmType type, const char *name, Storage how, int line, int col)
{
    declare_global(&(Declared){.name = name, .type = type, .values = {-1, -1}}, how, line, col);
}

void parse_global_callback(VmType returns, Storage how)
{
    Callback c;
    tok_expect("(");
    parse_callback(returns, true, &c);
    declare_global(&(Declared){.name = c.name, .type = c.type, .length = c.length, .sized = c.sized, .values = {-1, -1}}, how, c.line, c.col);
    VarEntry *v = sym_var(c.name);
    if (v != NULL && c.fixed) {
        v->constant = true;
    }
}

void link_globals(void)
{
    for (int i = 0; i < vm_prog.global_count; i++) {
        const VmGlobal *g = &vm_prog.globals[i];
        if (g->used && !g->defined) {
            vm_fail_in(g->use_file, g->use_line, g->use_col,
                       "referência indefinida para '%s' (declarada, mas nenhum arquivo a define)", g->name);
        }
    }
}

/* "static int n = 0;" inside a function: a global only it can name. */
static int parse_static_local(Declared d, int line, int col)
{
    static_values(&d, line, col);
    int g = new_global(&d, sym_unit(), line, col);
    vm_prog.globals[g].unit = -2 - g; /* not to be found by others */
    vm_prog.globals[g].defined = true;
    vm_prog.globals[g].inits = d.values.first;
    sym_declare_static(g, line, col);
    return node_new(S_BLOCK, line, col);
}

/* --- inside functions ---------------------------------------------------------- */

/* As in C, a plain variable is already visible in its initializer, for
 * "int *p = malloc(sizeof *p)"; reading its value there is a mistake. */
static int parse_local(Declared d, bool constant, int line, int col)
{
    const VmType type = d.type;
    const char *name = d.name;
    bool listed = parse_shape(&d, line, col);
    int init = -1;
    VarEntry *v = NULL;
    if (!listed && d.length == 0 && tok_accept("=")) {
        v = sym_declare(name, type, 0, 0, line, col);
        init = parse_expr();
        char what[VM_NAME_BYTES + 4];
        snprintf(what, sizeof what, "'%s'", name);
        check_assignable(type, init, line, col, what);
    }
    if (v == NULL) {
        v = sym_declare(name, type, d.length, d.row, line, col);
    }
    bool plain = d.length == 0 && !vm_is_struct(type);
    v->assigned = !plain || init >= 0; /* each element or field is checked while running */
    v->constant = constant && !vm_is_pointer(type);
    int n = node_new(S_DECL, line, col);
    vm_node(n)->slot = v->slot;
    vm_node(n)->cells = d.length > 0 ? d.length * (d.row > 0 ? d.row : 1) : 1;
    vm_node(n)->bytes = bytes_of(&d);
    vm_node(n)->limit = d.length;
    vm_node(n)->row = d.row;
    vm_node(n)->array = !plain;
    vm_node(n)->listed = listed;
    vm_node(n)->a = init;
    vm_node(n)->b = d.values.first;
    vm_node(n)->type = type;
    vm_copy_name(vm_node(n)->name, name);
    return n;
}

static int parse_declarator(VmType base, bool is_static, bool constant)
{
    VmType type = parse_stars(base);
    if (tok_accept("(")) {
        Callback c;
        parse_callback(type, true, &c);
        Declared d = {.name = c.name, .type = c.type, .length = c.length, .sized = c.sized, .values = {-1, -1}};
        return is_static ? parse_static_local(d, c.line, c.col) : parse_local(d, constant || c.fixed, c.line, c.col);
    }
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado um nome de variável antes de '%s'", tok_desc());
    }
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    if (tok_is("(")) {
        vm_fail_at(line, col, "'%s' dentro de outra função. Confira a chave } anterior e defina cada função fora das outras.", name);
    }
    if (type == T_VOID) {
        vm_fail_at(line, col, "uma variável é 'int', 'int *' ou 'int **', não '%s'", type_name(type));
    }
    Declared d = {.name = name, .type = type, .values = {-1, -1}};
    return is_static ? parse_static_local(d, line, col) : parse_local(d, constant, line, col);
}

int parse_decl(void)
{
    bool is_static = tok_word("static");
    if (is_static) {
        vm_next_token();
    }
    bool constant = tok_word("const");
    VmType base = parse_base();
    if (tok_is(";")) { /* "struct P { ... };" or "enum { ... };" */
        return node_new(S_BLOCK, vm_tok.line, vm_tok.col);
    }
    int first = parse_declarator(base, is_static, constant);
    for (int last = first; tok_accept(",");) {
        int n = parse_declarator(base, is_static, constant);
        vm_node(last)->d = n;
        last = n;
    }
    return first;
}
