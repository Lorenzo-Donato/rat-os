#include "vm/types.h"

#include <stdio.h>
#include <string.h>

#include "vm/expr.h"

#define MAX_TYPEDEFS (VM_MAX_NAMES / 2 + 1) /* and size_t, which every file knows */

static struct {
    char name[VM_NAME_BYTES];
    VmType type;
} typedefs[MAX_TYPEDEFS];
static int typedef_count;

static struct {
    char name[VM_NAME_BYTES];
    int32_t value;
} constants[VM_MAX_NAMES];
static int constant_count;

static bool complete[VM_MAX_STRUCTS]; /* this file has seen its fields */

void types_unit_begin(void)
{
    vm_copy_name(typedefs[0].name, "size_t");
    typedefs[0].type = T_SIZE;
    typedef_count = 1;
    constant_count = 0;
    memset(complete, 0, sizeof complete);
}

static const VmStruct *struct_of(VmType t)
{
    return &vm_prog.structs[t / 4 - BASE_STRUCT];
}

/* --- names -------------------------------------------------------------------- */

/* "int (*)[2][3]" */
static void row_name(VmType t, char *out, size_t size)
{
    static const char *const stars[] = {"", " (*)", " (**)"};
    char lengths[48] = "";
    VmType element = t - t % 4;
    for (size_t used = 0; vm_is_row(element) && used < sizeof lengths; element = vm_row(element)->type) {
        used += (size_t)snprintf(lengths + used, sizeof lengths - used, "[%d]", vm_row(element)->length);
    }
    snprintf(out, size, "%s%s%s", type_name(element), stars[t % 4], lengths);
}

const char *type_name(VmType t)
{
    enum { NAMES = 32 }; /* one message may name two signatures, and each names every parameter */
    static char buffers[NAMES][96];
    static int turn;
    static const char *const stars[] = {"", " *", " **", " ***"};
    static const char *const basic[] = {"void", "int", "char", "unsigned int", "_Bool", "short", "unsigned short", "long", "unsigned long", "float", "double"};
    char whole[96];
    if (t / 4 >= BASE_ROW) {
        row_name(t, whole, sizeof whole);
        char *named = buffers[turn = (turn + 1) % NAMES];
        memcpy(named, whole, sizeof whole);
        return named;
    }
    if (t / 4 >= BASE_FUNC && t / 4 < BASE_UCHAR) {
        const FuncEntry *fn = vm_signature(t - t % 4);
        size_t used = (size_t)snprintf(whole, sizeof whole, "%s (*%s)(", type_name(fn->returns), stars[t % 4] + (t % 4 > 0));
        for (int i = 0; i < fn->param_count && used < sizeof whole; i++) {
            used += (size_t)snprintf(whole + used, sizeof whole - used, "%s%s", i > 0 ? ", " : "", type_name(fn->params[i].type));
        }
        if (used < sizeof whole) {
            snprintf(whole + used, sizeof whole - used, "%s", fn->variadic ? ", ...)" : fn->param_count == 0 ? "void)" : ")");
        }
        char *named = buffers[turn = (turn + 1) % NAMES];
        memcpy(named, whole, sizeof whole);
        return named;
    }
    char *out = buffers[turn = (turn + 1) % NAMES];
    int base = t / 4;
    if (base == BASE_UCHAR) {
        snprintf(out, sizeof buffers[0], "unsigned char%s", stars[t % 4]);
    } else if (base < BASE_STRUCT) {
        snprintf(out, sizeof buffers[0], "%s%s", basic[base], stars[t % 4]);
    } else {
        const char *name = struct_of(t)->name;
        snprintf(out, sizeof buffers[0], "%s%s%s", name[0] == '#' ? "" : struct_of(t)->is_union ? "union " : "struct ", name + (name[0] == '#'), stars[t % 4]);
    }
    return out;
}

static int find_typedef(const char *name)
{
    for (int i = typedef_count - 1; i >= 0; i--) {
        if (strcmp(typedefs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

bool type_constant(const char *name, int32_t *value)
{
    for (int i = 0; i < constant_count; i++) {
        if (strcmp(constants[i].name, name) == 0) {
            *value = constants[i].value;
            return true;
        }
    }
    return false;
}

/* --- questions ---------------------------------------------------------------- */

bool at_type(void)
{
    static const char *const words[] = {"int", "void", "char", "_Bool", "struct", "union", "enum", "const", "signed", "unsigned", "short", "long", "float", "double"};
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (tok_word(words[i])) {
            return true;
        }
    }
    return vm_tok.kind == TK_IDENT && find_typedef(vm_tok.text) >= 0 && sym_var(vm_tok.text) == NULL;
}

int type_bytes(VmType t)
{
    if (t == T_VOID) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'void' não tem tamanho");
    }
    if (!vm_is_struct(t)) {
        return vm_type_bytes(t);
    }
    if (!complete[t / 4 - BASE_STRUCT]) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' ainda não tem campos neste arquivo: defina antes, ou inclua o cabeçalho", type_name(t));
    }
    return struct_of(t)->bytes;
}

int type_alignment(VmType t)
{
    type_bytes(t); /* reject void and incomplete records */
    if (vm_is_struct(t)) return struct_of(t)->alignment;
    return t == T_DOUBLE ? 4 : vm_scalar_bytes(t);
}

VmType pointer_to(VmType t, int line, int col)
{
    if (t % 4 >= VM_MAX_STARS) {
        vm_fail_at(line, col, "a RatVM conhece até '%s'", type_name(t));
    }
    return t + 1;
}

VmType row_of(VmType element, int length)
{
    type_bytes(element); /* not void, nor a struct with no fields yet */
    int i = 0;
    while (i < vm_prog.row_count && (vm_prog.rows[i].type != element || vm_prog.rows[i].length != length)) {
        i++;
    }
    if (i == VM_MAX_ROWS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "ponteiros para tipos de vetor demais (limite de %d)", VM_MAX_ROWS);
    }
    if (i == vm_prog.row_count) {
        vm_prog.rows[vm_prog.row_count++] = (VmRow){element, length};
    }
    return (BASE_ROW + i) * 4;
}

VmType pointer_to_first(VmType t, int row, int line, int col)
{
    return pointer_to(row > 0 ? row_of(t, row) : t, line, col);
}

const VmField *type_field(VmType t, const char *name)
{
    type_bytes(t);
    const VmStruct *s = struct_of(t);
    for (int i = 0; i < s->field_count; i++) {
        if (strcmp(s->fields[i].name, name) == 0) {
            return &s->fields[i];
        }
    }
    return NULL;
}

/* --- struct ------------------------------------------------------------------- */

static int find_struct(const char *name, bool is_union)
{
    for (int i = 0; i < vm_prog.struct_count; i++) {
        if (strcmp(vm_prog.structs[i].name, name) == 0) {
            if (vm_prog.structs[i].is_union != is_union) {
                vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não pode nomear uma struct e uma union", name);
            }
            return i;
        }
    }
    if (vm_prog.struct_count == VM_MAX_STRUCTS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "structs demais (limite de %d)", VM_MAX_STRUCTS);
    }
    VmStruct *s = &vm_prog.structs[vm_prog.struct_count];
    memset(s, 0, sizeof *s);
    s->is_union = is_union;
    vm_copy_name(s->name, name);
    complete[vm_prog.struct_count] = false;
    return vm_prog.struct_count++;
}

static void add_field(VmStruct *s, VmType type)
{
    Callback call = {.sized = false};
    if (tok_accept("(")) {
        parse_callback(type, true, &call);
        type = call.type;
    } else if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome do campo antes de '%s'", tok_desc());
    }
    if (s->field_count == VM_MAX_FIELDS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "campos demais (limite de %d)", VM_MAX_FIELDS);
    }
    if (s->flexible) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s[]' não tem tamanho: só pode ser o último campo da struct", s->fields[s->field_count - 1].name);
    }
    const bool plain = call.name[0] == 0;
    const char *name = plain ? vm_tok.text : call.name;
    for (int i = 0; i < s->field_count; i++) {
        if (strcmp(s->fields[i].name, name) == 0) {
            vm_fail_at(vm_tok.line, vm_tok.col, "o campo '%s' aparece duas vezes", name);
        }
    }
    VmField *f = &s->fields[s->field_count++];
    vm_copy_name(f->name, name);
    f->type = type;
    if (plain) {
        vm_next_token();
    }
    int size = type_bytes(type);
    if (vm_is_struct(type) && struct_of(type)->flexible) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' termina num vetor sem tamanho: não cabe em outra struct nem num vetor, só atrás de um ponteiro", type_name(type));
    }
    if (tok_is(":")) {
        vm_fail_at(vm_tok.line, vm_tok.col, "campos de bits ('%s : 3') não existem na RatVM: use máscaras e deslocamentos num unsigned", f->name);
    }
    if (tok_is("[") || call.sized) {
        f->length = call.length;
        if (!call.sized) {
            parse_dimensions(&f->length, &f->row);
        }
        if (f->length == 0 && (s->is_union || s->field_count == 1 || f->row > 0)) {
            vm_fail_at(vm_tok.line, vm_tok.col, "falta o tamanho de '%s': int %s[8]", f->name, f->name);
        }
        f->flexible = s->flexible = f->length == 0;
    }
    int align = type_alignment(type);
    if (align > s->alignment) s->alignment = align;
    f->offset = s->is_union ? 0 : (s->bytes + align - 1) / align * align;
    int64_t end = f->flexible ? f->offset : f->offset + (int64_t)size * (f->length > 0 ? f->length : 1) * (f->row > 0 ? f->row : 1);
    if (end > INT32_MAX - 3) {
        vm_fail_at(vm_tok.line, vm_tok.col, "o campo '%s' excede o limite de tamanho da RatVM", f->name);
    }
    if (end > s->bytes) s->bytes = (int)end;
}

/* "{ int x; char name[8]; struct S *next; }" */
static void parse_fields(VmStruct *s)
{
    tok_expect("{");
    while (!tok_is("}")) {
        if (parse_static_assert()) continue;
        if (!at_type()) {
            vm_fail_at(vm_tok.line, vm_tok.col, "esperado o tipo de um campo antes de '%s'", tok_desc());
        }
        VmType base = parse_base();
        do {
            add_field(s, parse_stars(base));
        } while (tok_accept(","));
        tok_expect(";");
    }
    vm_next_token();
    if (s->field_count == 0) {
        vm_fail_at(vm_tok.line, vm_tok.col, "uma struct ou union precisa de pelo menos um campo");
    }
    s->bytes = (s->bytes + s->alignment - 1) / s->alignment * s->alignment;
}

static bool same_fields(const VmStruct *a, const VmStruct *b)
{
    bool same = a->field_count == b->field_count && a->bytes == b->bytes;
    for (int i = 0; same && i < a->field_count; i++) {
        const VmField *f = &a->fields[i];
        const VmField *g = &b->fields[i];
        same = strcmp(f->name, g->name) == 0 && f->type == g->type && f->length == g->length && f->row == g->row;
    }
    return same;
}

/* Other files that include the same header define the same struct. */
static void define_struct(int index, const VmStruct *fields, int line, int col)
{
    VmStruct *s = &vm_prog.structs[index];
    if (complete[index]) {
        vm_fail_at(line, col, "'%s' já foi definida na linha %d (falta um #ifndef ou #pragma once no cabeçalho?)",
                   s->name + (s->name[0] == '#'), s->line);
    }
    if (s->bytes > 0 && !same_fields(s, fields)) {
        vm_fail_at(line, col, "'%s' tem outros campos em %s:%d", s->name + (s->name[0] == '#'), vm_src.names[s->file], s->line);
    }
    memcpy(s->fields, fields->fields, sizeof s->fields);
    s->field_count = fields->field_count;
    s->alignment = fields->alignment;
    s->flexible = fields->flexible;
    s->bytes = fields->bytes;
    s->file = vm_tok.file;
    s->line = line;
    complete[index] = true;
}

static VmType parse_struct_inner(void);

static VmType parse_struct(void)
{
    if (++vm_src.depth.record > 16)
        vm_fail_at(vm_tok.line, vm_tok.col, "aninhamento excessivo (limite de %d níveis)", 16);
    VmType result = parse_struct_inner();
    --vm_src.depth.record;
    return result;
}

static VmType parse_struct_inner(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int index = -1;
    bool is_union = tok_word("union");
    vm_next_token();
    if (vm_tok.kind == TK_IDENT) {
        index = find_struct(vm_tok.text, is_union);
        vm_next_token();
    }
    if (tok_is("{")) {
        VmStruct fields; /* fields may already point to the struct itself */
        memset(&fields, 0, sizeof fields);
        fields.is_union = is_union;
        parse_fields(&fields);
        if (index < 0) { /* "typedef struct {...} Name;" */
            char name[VM_NAME_BYTES + 12];
            snprintf(name, sizeof name, "#%.*s", VM_NAME_BYTES - 2, vm_tok.kind == TK_IDENT ? vm_tok.text : "struct");
            index = find_struct(name, is_union);
        }
        define_struct(index, &fields, line, col);
    } else if (index < 0) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome da struct ou union antes de '%s'", tok_desc());
    }
    return (BASE_STRUCT + index) * 4;
}

/* --- enum and typedef --------------------------------------------------------- */

static void add_constant(int32_t value, const char *name, int line, int col)
{
    int32_t other;
    if (type_constant(name, &other)) {
        vm_fail_at(line, col, "redeclaração de '%s' no mesmo escopo", name);
    }
    if (constant_count == VM_MAX_NAMES) {
        vm_fail_at(line, col, "nomes demais neste arquivo (limite de %d)", VM_MAX_NAMES);
    }
    vm_copy_name(constants[constant_count].name, name);
    constants[constant_count++].value = value;
}

static VmType parse_enum(void)
{
    vm_next_token();
    if (vm_tok.kind == TK_IDENT) {
        vm_next_token(); /* the tag names no more than int */
    }
    if (!tok_accept("{")) {
        return T_INT;
    }
    int32_t value = 0;
    while (!tok_is("}")) {
        char name[VM_NAME_BYTES];
        int line = vm_tok.line;
        int col = vm_tok.col;
        if (vm_tok.kind != TK_IDENT) {
            vm_fail_at(line, col, "esperado um nome antes de '%s'", tok_desc());
        }
        vm_copy_name(name, vm_tok.text);
        vm_next_token();
        if (tok_accept("=")) {
            value = parse_constant();
        }
        add_constant(value, name, line, col);
        value = (int32_t)((uint32_t)value + 1u);
        if (!tok_accept(",")) {
            break;
        }
    }
    tok_expect("}");
    return T_INT;
}

bool parse_ellipsis(void)
{
    if (!tok_accept(".")) {
        return false;
    }
    tok_expect(".");
    tok_expect(".");
    return true;
}

VmType callback_type(const FuncEntry *fn)
{
    int i = 0;
    while (i < vm_prog.signature_count && !same_callback(fn, &vm_prog.funcs[VM_MAX_FUNCS + i])) {
        i++;
    }
    if (i == VM_MAX_FUNCS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "funções demais (limite de %d)", VM_MAX_FUNCS);
    }
    if (i == vm_prog.signature_count) {
        FuncEntry *entry = &vm_prog.funcs[VM_MAX_FUNCS + vm_prog.signature_count++];
        *entry = *fn;
        entry->body = -1;
        entry->used = false;
    }
    return (BASE_FUNC + i) * 4;
}

/* One parameter of a signature; its name says nothing here. */
static void parse_signature_param(FuncEntry *fn)
{
    int line = vm_tok.line, col = vm_tok.col;
    if (fn->param_count == VM_MAX_PARAMS) {
        vm_fail_at(line, col, "parâmetros demais (limite de %d)", VM_MAX_PARAMS);
    }
    if (!at_type()) {
        vm_fail_at(line, col, "parâmetros são 'int nome' (encontrei '%s')", tok_desc());
    }
    VmType type = parse_type();
    if (type == T_VOID && fn->param_count == 0 && tok_is(")")) {
        return; /* (void) */
    }
    if (type == T_VOID && !tok_is("(")) {
        vm_fail_at(line, col, "esperado o nome do parâmetro antes de '%s'", tok_desc());
    }
    Param *p = &fn->params[fn->param_count++];
    if (tok_accept("(")) {
        Callback inner;
        parse_callback(type, false, &inner);
        type = inner.type;
    } else if (vm_tok.kind == TK_IDENT) {
        vm_copy_name(p->name, vm_tok.text);
        vm_next_token();
    }
    if (tok_is("[")) {
        int length;
        int row;
        parse_dimensions(&length, &row);
        type = pointer_to_first(type, row, line, col);
    }
    p->type = type;
}

/* "[3]" after "int (*name)". */
static VmType parse_row_pointer(VmType element, int line, int col)
{
    int length;
    int row;
    parse_dimensions(&length, &row);
    if (length == 0) {
        vm_fail_at(line, col, "um ponteiro para vetor precisa do tamanho dele: int (*p)[8]");
    }
    return pointer_to(row_of(row > 0 ? row_of(element, row) : element, length), line, col);
}

void parse_callback(VmType returns, bool named, Callback *out)
{
    memset(out, 0, sizeof *out);
    out->line = vm_tok.line;
    out->col = vm_tok.col;
    tok_expect("*");
    out->fixed = tok_word("const");
    if (out->fixed) {
        vm_next_token();
    }
    if (vm_tok.kind == TK_IDENT) {
        vm_copy_name(out->name, vm_tok.text);
        vm_next_token();
    } else if (named) {
        vm_fail_at(out->line, out->col, "um ponteiro de função se escreve int (*nome)(int)");
    }
    if (tok_is("[")) {
        int row;
        parse_dimensions(&out->length, &row);
        if (row > 0) {
            vm_fail_at(out->line, out->col, "uma tabela de funções tem uma dimensão só");
        }
        out->sized = true;
    }
    tok_expect(")");
    if (tok_is("[")) {
        out->type = parse_row_pointer(returns, out->line, out->col);
        return;
    }
    tok_expect("(");
    if (++vm_src.depth.record > 16) {
        vm_fail_at(out->line, out->col, "aninhamento excessivo (limite de %d níveis)", 16);
    }
    FuncEntry signature = {.returns = returns};
    vm_copy_name(signature.name, out->name);
    if (!tok_is(")")) {
        do {
            if (signature.param_count > 0 && parse_ellipsis()) {
                signature.variadic = true;
                break;
            }
            parse_signature_param(&signature);
        } while (tok_accept(","));
    }
    tok_expect(")");
    --vm_src.depth.record;
    out->type = callback_type(&signature);
}

void parse_typedef(void)
{
    if (!at_type()) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado um tipo antes de '%s'", tok_desc());
    }
    VmType type = parse_type();
    Callback call = {.sized = false};
    if (tok_accept("(")) {
        parse_callback(type, true, &call);
        if (call.sized) {
            vm_fail_at(call.line, call.col, "um typedef dá nome a um ponteiro de função, não a uma tabela deles");
        }
        type = call.type;
    } else if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado um nome antes de '%s'", tok_desc());
    }
    const bool plain = call.name[0] == 0;
    const char *name = plain ? vm_tok.text : call.name;
    int known = find_typedef(name);
    if (known > 0 && typedefs[known].type != type) {
        vm_fail_at(vm_tok.line, vm_tok.col, "redeclaração de '%s' no mesmo escopo", name);
    }
    if (typedef_count == MAX_TYPEDEFS) {
        vm_fail_at(vm_tok.line, vm_tok.col, "nomes demais neste arquivo (limite de %d)", MAX_TYPEDEFS - 1);
    }
    vm_copy_name(typedefs[typedef_count].name, name);
    typedefs[typedef_count++].type = type;
    if (plain) {
        vm_next_token();
    }
    tok_expect(";");
}

/* --- reading a type ------------------------------------------------------------ */

static void skip_const(void)
{
    while (tok_word("const")) {
        vm_next_token();
    }
}

/* The words of an integer type, which come in any order. */
typedef struct {
    bool sign, uns, integer, letter;
    VmType size;    /* T_SHORT or T_LONG when one was said, else T_INT */
} IntegerWords;

/* False, reading nothing, if this word is not part of the type. */
static bool read_integer_word(IntegerWords *w)
{
    if (!w->sign && (tok_word("signed") || tok_word("unsigned"))) {
        w->sign = true;
        w->uns = tok_word("unsigned");
    } else if (w->letter) {
        return false;
    } else if (w->sign && !w->integer && w->size == T_INT && tok_word("char")) {
        w->letter = true;
    } else if (!w->integer && tok_word("int")) {
        w->integer = true;
    } else if (w->size == T_INT && (tok_word("long") || tok_word("short"))) {
        w->size = tok_word("long") ? T_LONG : T_SHORT;
    } else {
        return false;
    }
    vm_next_token();
    skip_const();
    return true;
}

static VmType parse_integer(void)
{
    IntegerWords w = {.size = T_INT};
    while (read_integer_word(&w)) {
    }
    if (w.letter) return w.uns ? T_UCHAR : T_CHAR;
    if (w.size == T_SHORT) return w.uns ? T_USHORT : T_SHORT;
    if (w.size == T_LONG) return w.uns ? T_ULONG : T_LONG;
    return w.uns ? T_UINT : T_INT;
}

/* A type of one word: of the language, or named by a typedef. */
static VmType parse_named_type(void)
{
    static const struct {
        const char *word;
        VmType type;
    } words[] = {{"float", T_FLOAT}, {"double", T_DOUBLE}, {"_Bool", T_BOOL}, {"char", T_CHAR}, {"void", T_VOID}};
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (tok_word(words[i].word)) {
            vm_next_token();
            return words[i].type;
        }
    }
    const int known = vm_tok.kind == TK_IDENT ? find_typedef(vm_tok.text) : -1;
    if (known < 0) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado um tipo antes de '%s'", tok_desc());
    }
    const VmType type = typedefs[known].type;
    vm_next_token();
    return type;
}

static bool at_integer_type(void)
{
    return tok_word("signed") || tok_word("unsigned") || tok_word("int") || tok_word("short") || tok_word("long");
}

VmType parse_base(void)
{
    skip_const();
    const VmType type = at_integer_type()                              ? parse_integer()
                        : tok_word("struct") || tok_word("union")      ? parse_struct()
                        : tok_word("enum")                             ? parse_enum()
                                                                       : parse_named_type();
    skip_const();
    return type;
}

VmType parse_stars(VmType base)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    while (tok_accept("*")) {
        base = pointer_to(base, line, col);
        skip_const();
    }
    return base;
}

VmType parse_type(void)
{
    return parse_stars(parse_base());
}

static int parse_length(void)
{
    tok_expect("[");
    if (tok_accept("]")) {
        return 0;
    }
    int line = vm_tok.line;
    int col = vm_tok.col;
    int32_t length;
    if (!fold(parse_expr(), &length)) {
        vm_fail_at(line, col, "o tamanho do vetor precisa ser um número, como em int v[8]");
    }
    if (length < 1 || length > VM_MAX_ARRAY) {
        vm_fail_at(line, col, "um vetor da RatVM tem de 1 a %d elementos", VM_MAX_ARRAY);
    }
    tok_expect("]");
    return length;
}

void parse_dimensions(int *length, int *row)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    *length = parse_length();
    *row = tok_is("[") ? parse_length() : 0;
    if (tok_is("[")) {
        vm_fail_at(vm_tok.line, vm_tok.col, "a RatVM conhece até duas dimensões");
    }
    if (*length * *row > VM_MAX_ARRAY) {
        vm_fail_at(line, col, "um vetor da RatVM tem de 1 a %d elementos", VM_MAX_ARRAY);
    }
}

VmType parse_type_name(int *length)
{
    const VmType t = parse_type();
    *length = 1;
    if (!tok_accept("(")) {
        return t;
    }
    Callback call;
    parse_callback(t, false, &call);
    *length = call.sized ? call.length : 1;
    return call.type;
}
