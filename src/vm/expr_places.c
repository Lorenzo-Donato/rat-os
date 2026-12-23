/* Names, texts and places in memory: v[i], s.x, *p, &a and sizeof. */
#include <stdio.h>
#include <string.h>

#include "vm/expr.h"
#include "vm/expr_parts.h"

/* Where a variable is. */
static int variable_address(const VarEntry *v, int line, int col)
{
    int n = new_typed(v->address != 0 ? N_STATIC : N_ADDR, pointer_to(v->type, line, col), line, col);
    vm_node(n)->slot = v->slot;
    vm_node(n)->value = v->address;
    if (v->address != 0 && !vm_prog.globals[v->global].used) {
        VmGlobal *g = &vm_prog.globals[v->global];
        g->used = true;
        g->use_file = vm_tok.file;
        g->use_line = line;
        g->use_col = col;
    }
    return n;
}

/* A variable as it stands. An array becomes the address of its first
 * element, as in C; only a plain one of the function has N_VAR. */
int variable_node(const VarEntry *v, int line, int col)
{
    if (v->length > 0) {
        int n = variable_address(v, line, col);
        vm_node(n)->row = v->row;
        vm_node(n)->whole = v->length * (v->row > 0 ? v->row : 1) * type_bytes(v->type);
        return n;
    }
    if (v->row > 0) { /* a parameter int m[][row] */
        int n = new_typed(N_VAR, v->type, line, col);
        vm_node(n)->slot = v->slot;
        vm_node(n)->row = v->row;
        return n;
    }
    if (v->address != 0 || vm_is_struct(v->type)) {
        return new_load(variable_address(v, line, col), line, col);
    }
    int n = new_typed(N_VAR, v->type, line, col);
    vm_node(n)->slot = v->slot;
    return n;
}

/* A variable in an expression. */
static int variable_value(VarEntry *v, int line, int col)
{
    if (tok_is("(")) {
        vm_fail_at(line, col, "'%s' é uma variável, não uma função", v->name);
    }
    bool target = tok_is("="); /* "x = 1" used as a value: x gets one, it is not read */
    if (!v->assigned && !target) {
        parse_warn(line, col, "'%s' pode não ter sido inicializada", v->name);
    }
    if (v->constant && assigns()) {
        vm_fail_at(line, col, "'%s' é const: só recebe valor na declaração", v->name);
    }
    v->assigned = true; /* warn once per variable */
    v->read = v->read || !target;
    return variable_node(v, line, col);
}

static int parse_name(void)
{
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    VarEntry *v = sym_var(name);
    if (v != NULL) {
        if (v->callback) {
            if (!tok_is("(")) vm_fail_at(line, col, "use o ponteiro para chamar a função");
            return parse_call(name, line, col);
        }
        return variable_value(v, line, col);
    }
    if (tok_is("(")) {
        return parse_call(name, line, col);
    }
    int32_t constant;
    if (type_constant(name, &constant)) {
        return new_number(constant, line, col);
    }
    int k = sym_host_const(name);
    if (k >= 0) {
        return new_number(vm_prog.host->consts[k].value, line, col);
    }
    if (strcmp(name, "NULL") == 0) {
        int n = new_number(0, line, col);
        vm_node(n)->type = T_VOID_PTR;
        return n;
    }
    vm_fail_at(line, col, "'%s' não foi declarado neste escopo (use: int %s = ...;)", name, name);
}

/* "(int *)" already opened. */
static int parse_cast(int line, int col)
{
    VmType want = parse_type();
    tok_expect(")");
    int e = parse_unary();
    need_value(e);
    VmType got = vm_node(e)->type;
    bool both_pointers = vm_is_pointer(want) && (vm_is_pointer(got) || is_null(e));
    bool both_numbers = vm_arithmetic(want) && (vm_arithmetic(got) || (want == T_BOOL && vm_is_pointer(got)));
    if (want == T_VOID || (want != got && !both_pointers && !both_numbers)) {
        vm_fail_at(line, col, "conversão de '%s' para '%s' não existe na RatVM", type_name(got), type_name(want));
    }
    int n = new_typed(N_CAST, want, line, col);
    vm_node(n)->a = e;
    return n;
}

/* One or more "texts" side by side, joined. Returns their length. */
int parse_text(char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    while (vm_tok.kind == TK_STR) {
        size_t n = strlen(vm_tok.str);
        if (used + n >= size) {
            vm_fail_at(vm_tok.line, vm_tok.col, "string longa demais (limite de %d bytes)", (int)size - 1);
        }
        memcpy(out + used, vm_tok.str, n + 1);
        used += n;
        vm_next_token();
    }
    return (int)used;
}

/* The same text written twice is kept once. */
static int keep_text(const char *text, int bytes, int line, int col)
{
    for (int i = 0; i < vm_prog.text_count; i++) {
        const VmText *t = &vm_prog.text_at[i];
        if (t->bytes == bytes && memcmp(vm_prog.texts + t->first, text, (size_t)bytes) == 0) {
            return i;
        }
    }
    int cells = (bytes + 3) / 4 + 1;
    if (vm_prog.text_count == VM_MAX_TEXTS || vm_prog.text_bytes + bytes > VM_TEXT_BYTES ||
        vm_prog.text_cells + cells > VM_TEXT_CELLS) {
        vm_fail_at(line, col, "textos demais no programa");
    }
    VmText *t = &vm_prog.text_at[vm_prog.text_count];
    t->address = VM_TEXT_BASE + vm_prog.text_cells * 4;
    t->first = vm_prog.text_bytes;
    t->bytes = bytes;
    memcpy(vm_prog.texts + t->first, text, (size_t)bytes);
    vm_prog.text_bytes += bytes;
    vm_prog.text_cells += cells;
    return vm_prog.text_count++;
}

static int parse_quoted(int line, int col)
{
    char text[256];
    int bytes = parse_text(text, sizeof text) + 1;
    int n = new_typed(N_STATIC, T_CHAR_PTR, line, col);
    memcpy(vm_node(n)->fmt, text, (size_t)bytes);
    vm_node(n)->value = vm_prog.text_at[keep_text(text, bytes, line, col)].address;
    vm_node(n)->whole = bytes;
    return n;
}

int parse_primary(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    if (vm_tok.kind == TK_NUM) {
        int n = new_number(vm_tok.num, line, col);
        if (vm_tok.decimal) {
            vm_node(n)->type = vm_tok.single ? T_FLOAT : T_DOUBLE;
            vm_node(n)->real = vm_tok.real;
        } else if (vm_tok.long_num) vm_node(n)->type = vm_tok.unsigned_num ? T_ULONG : T_LONG;
        else if (vm_tok.unsigned_num) vm_node(n)->type = T_UINT;
        vm_next_token();
        return n;
    }
    if (vm_tok.kind == TK_STR) {
        return parse_quoted(line, col);
    }
    if (vm_tok.kind == TK_IDENT) {
        return parse_name();
    }
    if (tok_accept("(")) {
        if (at_type()) {
            return parse_cast(line, col);
        }
        int e = parse_expr();
        tok_expect(")");
        vm_node(e)->listed = true;
        return e;
    }
    vm_fail_at(line, col, "esperava uma expressão antes de '%s'", tok_desc());
}

static int parse_element(int base, int line, int col)
{
    vm_next_token();
    int index = parse_expr();
    need_int(index, line, col, "[]");
    tok_expect("]");
    if (!vm_is_pointer(vm_node(base)->type)) {
        vm_fail_at(line, col, "só um vetor ou um ponteiro aceita '[]', e isto é '%s'", type_name(vm_node(base)->type));
    }
    int element = new_offset(OP_ADD, base, index, line, col);
    vm_node(element)->strict = true;
    return new_load(element, line, col);
}

/* ".x" of a struct, "->x" of a pointer to one. */
static int parse_member(int base, int line, int col)
{
    bool arrow = tok_is("->");
    VmType t = vm_node(base)->type;
    vm_next_token();
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome do campo antes de '%s'", tok_desc());
    }
    bool pointer = vm_is_pointer(t) && vm_is_struct(t - 1);
    if (arrow ? vm_is_struct(t) : pointer) {
        vm_fail_at(line, col, arrow ? "isto é um valor de struct ou union: use '.' em vez de '->'"
                                    : "isto é um ponteiro para struct ou union: use '->' em vez de '.'");
    }
    if (arrow ? !pointer : !vm_is_struct(t)) {
        vm_fail_at(line, col, "'%s' não tem campos: use uma struct ou union", type_name(t));
    }
    char name[32];
    snprintf(name, sizeof name, "%s", vm_tok.text);
    vm_next_token();
    /* A call or a choice that returns a record is already its address;
     * anything else keeps the record in the place its value came from. */
    const int address = arrow || vm_node(base)->kind == N_CALL || vm_node(base)->kind == N_COND ? base : vm_node(base)->a;
    return new_field(address, arrow ? t - 1 : t, name, line, col);
}

int parse_index(int base)
{
    for (;;) {
        int line = vm_tok.line;
        int col = vm_tok.col;
        if (tok_is("[")) {
            base = parse_element(base, line, col);
        } else if (tok_is(".") || tok_is("->")) {
            base = parse_member(base, line, col);
        } else {
            return base;
        }
    }
}

/* The size in bytes of an expression. An array counts whole; a parameter
 * written as int v[] is a pointer, so it counts 4. */
static int32_t sizeof_operand(void)
{
    VarEntry *v = vm_tok.kind == TK_IDENT ? sym_var(vm_tok.text) : NULL;
    if (v != NULL) {
        v->assigned = true; /* only its type matters */
    }
    int e = parse_unary();
    if (vm_node(e)->whole > 0) {
        return vm_node(e)->whole;
    }
    return type_bytes(vm_node(e)->type);
}

int parse_sizeof(int line, int col)
{
    int32_t size;
    bool opened = tok_accept("(");
    if (opened && at_type()) {
        VmType t = parse_type();
        if (t == T_VOID) {
            vm_fail_at(line, col, "'void' não tem tamanho");
        }
        size = type_bytes(t);
    } else {
        size = sizeof_operand();
    }
    if (opened) {
        tok_expect(")");
    }
    return new_number(size, line, col);
}

/* "&x", "&v[i]", "&p->x". */
int parse_address_of(int line, int col)
{
    VarEntry *v = vm_tok.kind == TK_IDENT ? sym_var(vm_tok.text) : NULL;
    if (vm_tok.kind == TK_IDENT && v == NULL) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não foi declarado neste escopo", vm_tok.text);
    }
    if (v == NULL && !tok_is("(") && !tok_is("*")) {
        vm_fail_at(line, col, "'&' pega o endereço de uma variável: &nome");
    }
    if (v != NULL) {
        v->read = true;
        v->assigned = true; /* it may receive a value through the address */
    }
    int e = parse_unary();
    if (vm_node(e)->whole > 0) {
        vm_fail_at(line, col, "'%s' é um vetor e já vale o endereço do primeiro elemento: tire o '&'", v != NULL ? v->name : "isto");
    }
    if (vm_node(e)->kind == N_LOAD) {
        int address = vm_node(e)->a;
        vm_node(address)->strict = false; /* &v[n], one past the end, may be held */
        return address;
    }
    if (vm_node(e)->kind != N_VAR || vm_node(e)->row > 0) {
        vm_fail_at(line, col, "'&' pega o endereço de uma variável: &nome");
    }
    int n = new_typed(N_ADDR, pointer_to(vm_node(e)->type, line, col), line, col);
    vm_node(n)->slot = vm_node(e)->slot;
    return n;
}

int parse_place(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int e = parse_unary();
    if (vm_node(e)->kind != N_LOAD) {
        vm_fail_at(line, col, "expressão sem efeito: só '*p', 'v[i]' ou uma variável recebem valor");
    }
    return e;
}
