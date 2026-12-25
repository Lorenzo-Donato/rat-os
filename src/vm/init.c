#include "vm/init.h"

#include <string.h>

#include "vm/expr.h"

/* What the next values fill: a variable, or a part of one. */
typedef struct {
    const char *name;
    VmType type;        /* of one element */
    bool array;
    int length, row;    /* length 0: the values decide it; row 0: not a matrix */
} Shape;

/* The list being read. */
typedef struct {
    NodeList *out;
    int filled;         /* bytes from here on have no value yet */
    int pending;        /* an expression read before knowing which part it fills, or -1 */
    int line, col;      /* of it */
    bool comma;         /* already read the one after the last value */
} Inits;

static int init_braced(Inits *in, const Shape *s, int offset);
static void init_bare(Inits *in, const Shape *s, int offset);

/* --- shapes ------------------------------------------------------------------- */

static const VmStruct *record_of(const Shape *s)
{
    return &vm_prog.structs[s->type / 4 - BASE_STRUCT];
}

static bool is_union(const Shape *s)
{
    return !s->array && record_of(s)->is_union;
}

static bool has_parts(const Shape *s)
{
    return s->array || vm_is_struct(s->type);
}

static bool holds_text(const Shape *s)
{
    return s->array && s->row == 0 && (s->type == T_CHAR || s->type == T_UCHAR);
}

/* How many elements or fields it has; the most it could, if the values decide. */
static int part_count(const Shape *s)
{
    return !s->array ? record_of(s)->field_count : s->length > 0 ? s->length : VM_MAX_ARRAY;
}

/* Element or field i, and where it starts. */
static Shape part_of(const Shape *s, int i, int *offset)
{
    if (s->array) {
        *offset += i * type_bytes(s->type) * (s->row > 0 ? s->row : 1);
        return s->row > 0 ? (Shape){s->name, s->type, true, s->row, 0} : (Shape){"o elemento do vetor", s->type, false, 0, 0};
    }
    const VmField *f = &record_of(s)->fields[i];
    if (f->flexible) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s[]' não tem espaço aqui: peça struct e vetor juntos ao malloc", f->name);
    }
    *offset += f->offset;
    return (Shape){f->name, f->type, f->length > 0, f->length, f->row};
}

/* --- values ------------------------------------------------------------------- */

/* These bytes get a value now. What was given before to places inside them
 * no longer counts: in "{[0] = 1, [0] = 2}" only the last is even calculated. */
static void claim(Inits *in, int offset, int bytes)
{
    if (offset < in->filled) {
        const NodeList old = *in->out;
        *in->out = (NodeList){-1, -1};
        for (int i = old.first, next; i >= 0; i = next) {
            next = vm_node(i)->next;
            vm_node(i)->next = -1;
            if (vm_node(i)->value < offset || vm_node(i)->value + vm_node(i)->bytes > offset + bytes) {
                node_append(in->out, i);
            }
        }
    }
    in->filled = offset + bytes > in->filled ? offset + bytes : in->filled;
}

static int new_init(Inits *in, VmType type, int offset, int bytes, int line, int col)
{
    int n = node_new(S_INIT, line, col);
    vm_node(n)->type = type;
    vm_node(n)->value = offset;
    vm_node(n)->bytes = bytes;
    node_append(in->out, n);
    return n;
}

int init_expression(void)
{
    if (!tok_accept("{")) {
        return parse_expr();
    }
    const int e = parse_expr();
    tok_accept(",");
    tok_expect("}");
    return e;
}

/* Reads the next value, unless it was read already. */
static int read_value(Inits *in)
{
    if (in->pending < 0) {
        in->line = vm_tok.line;
        in->col = vm_tok.col;
        in->pending = init_expression();
    }
    return in->pending;
}

static void init_value(Inits *in, const Shape *s, int offset)
{
    const int e = read_value(in);
    const int bytes = type_bytes(s->type);
    check_assignable(s->type, e, in->line, in->col, s->name);
    claim(in, offset, bytes);
    const int n = new_init(in, s->type, offset, bytes, in->line, in->col);
    vm_node(n)->a = e;
    in->pending = -1;
}

/* "char s[8] = \"rato\"". Returns how many bytes it takes, with the \0. As
 * in C, the \0 alone may be left out for lack of room. */
static int init_text(Inits *in, const Shape *s, int offset)
{
    const int line = vm_tok.line;
    const int col = vm_tok.col;
    char text[256];
    int bytes = parse_text(text, sizeof text) + 1;
    if (s->length > 0 && bytes > s->length + 1) {
        vm_fail_at(line, col, "'%s' tem %d byte(s), e este texto precisa de %d, com o \\0 do fim", s->name, s->length, bytes);
    }
    if (bytes == s->length + 1 && s->length > 0) {
        if (memchr(text, 0, (size_t)s->length) == NULL) {
            parse_warn(line, col, "'%s' fica sem o \\0 do fim: guarda as letras, mas não serve de texto para %%s nem strlen", s->name);
        }
        bytes--;
    }
    claim(in, offset, s->length > 0 ? s->length : bytes);
    const int n = new_init(in, T_CHAR_PTR, offset, bytes, line, col);
    memcpy(vm_node(n)->fmt, text, (size_t)bytes);
    return bytes;
}

/* --- lists -------------------------------------------------------------------- */

static bool at_designator(void)
{
    return tok_is("[") || tok_is(".");
}

/* "[2]" or ".x": which part comes now. */
static int parse_designator(const Shape *s)
{
    if (s->array) {
        tok_expect("[");
        const int line = vm_tok.line;
        const int col = vm_tok.col;
        const int32_t i = parse_constant();
        if (i < 0 || i >= part_count(s)) {
            vm_fail_at(line, col, "'%s' não tem a posição %d: aqui elas vão de 0 a %d", s->name, i, part_count(s) - 1);
        }
        tok_expect("]");
        return i;
    }
    tok_expect(".");
    const VmField *f = vm_tok.kind == TK_IDENT ? type_field(s->type, vm_tok.text) : NULL;
    if (f == NULL) {
        vm_fail_at(vm_tok.line, vm_tok.col, "'%s' não tem um campo '%s'", type_name(s->type), tok_desc());
    }
    vm_next_token();
    return (int)(f - record_of(s)->fields);
}

static void check_room(const Shape *s, int next)
{
    if (next < part_count(s)) {
        return;
    }
    vm_fail_at(vm_tok.line, vm_tok.col,
               !s->array    ? "'%s' tem %d campo(s), e aqui há valores a mais"
               : s->row > 0 ? "'%s' tem %d linha(s), e aqui há valores a mais"
                            : "'%s' tem %d elemento(s), e aqui há valores a mais",
               s->array ? s->name : type_name(s->type), part_count(s));
}

/* Is the next value a whole struct of this type, and not its first field? */
static bool at_record(Inits *in, const Shape *s)
{
    if (s->array || (in->pending < 0 && vm_tok.kind == TK_STR)) {
        return false;
    }
    return vm_node(read_value(in))->type == s->type;
}

/* One element or field, with braces of its own or without them. */
static void init_part(Inits *in, const Shape *s, int offset)
{
    if (!has_parts(s)) {
        init_value(in, s, offset);
    } else if (in->pending < 0 && holds_text(s) && vm_tok.kind == TK_STR) {
        init_text(in, s, offset);
    } else if (in->pending < 0 && tok_is("{")) {
        init_braced(in, s, offset);
    } else if (at_record(in, s)) {
        init_value(in, s, offset);
    } else {
        init_bare(in, s, offset);
    }
}

/* Goes past the ',' after a value. False at the end of the list. */
static bool more_values(Inits *in)
{
    in->comma = in->comma || tok_accept(",");
    return in->comma && !tok_is("}");
}

/* "{\"rato\"}" is the text alone. */
static int init_braced_text(Inits *in, const Shape *s, int offset)
{
    const int bytes = init_text(in, s, offset);
    tok_accept(",");
    tok_expect("}");
    return bytes;
}

static int whole_bytes(const Shape *s)
{
    return type_bytes(s->type) * (s->array ? s->length : 1) * (s->row > 0 ? s->row : 1);
}

/* The value of part next of s, or of the one a "[2] =" or ".x =" says.
 * Returns which part comes after it. */
static int init_next(Inits *in, const Shape *s, int next, int offset)
{
    const bool designated = at_designator();
    in->comma = false;
    if (designated) {
        next = parse_designator(s);
    }
    check_room(s, next);
    const Shape part = part_of(s, next, &offset);
    if (designated && at_designator()) { /* "[1].x = 3" */
        init_bare(in, &part, offset);
        return next + 1;
    }
    if (designated) {
        tok_expect("=");
    }
    init_part(in, &part, offset);
    return next + 1;
}

/* Values without braces of their own: takes only the ones that fit, and
 * leaves the rest, and any other designator, to the list around them. */
static void init_bare(Inits *in, const Shape *s, int offset)
{
    const int last = is_union(s) ? 0 : part_count(s);
    int next = 0;
    do {
        next = init_next(in, s, next, offset);
    } while (next < last && more_values(in) && !at_designator());
}

/* "{...}". Returns how many parts there are up to the last one with a value. */
static int init_braced(Inits *in, const Shape *s, int offset)
{
    int next = 0;
    int most = 0;
    type_bytes(s->type); /* a struct has its fields by now */
    tok_expect("{");
    if (holds_text(s) && vm_tok.kind == TK_STR) {
        return init_braced_text(in, s, offset);
    }
    claim(in, offset, whole_bytes(s));
    in->comma = true;
    while (more_values(in)) {
        if (is_union(s) && most > 0) {
            vm_fail_at(vm_tok.line, vm_tok.col, "inicialize apenas um campo da union '%s'", record_of(s)->name);
        }
        next = init_next(in, s, next, offset);
        most = next > most ? next : most;
    }
    tok_expect("}");
    in->comma = false;
    return most;
}

/* --- what a declaration asks for ------------------------------------------------ */

int init_array(NodeList *out, VmType type, int length, int row, const char *name)
{
    Inits in = {.out = out, .pending = -1};
    const Shape s = {name, type, true, length, row};
    return holds_text(&s) && vm_tok.kind == TK_STR ? init_text(&in, &s, 0) : init_braced(&in, &s, 0);
}

void init_record(NodeList *out, VmType type, const char *name)
{
    Inits in = {.out = out, .pending = -1};
    const Shape s = {name, type, false, 0, 0};
    if (tok_is("{")) {
        init_braced(&in, &s, 0);
    } else {
        init_value(&in, &s, 0);
    }
}

void init_single(NodeList *out, VmType type, const char *name)
{
    init_value(&(Inits){.out = out, .pending = -1}, &(Shape){name, type, false, 0, 0}, 0);
}
