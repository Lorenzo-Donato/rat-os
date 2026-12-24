/* The parser: goto and the labels it jumps to. */
#include <string.h>

#include "vm/decl.h"
#include "vm/parser_parts.h"

static int body_at; /* where the nodes of the function being parsed begin */

void begin_jumps(void)
{
    body_at = vm_prog.node_count;
}

/* The label of this function with that name, or -1. */
static int find_label(const char *name)
{
    for (int i = body_at; i < vm_prog.node_count; i++) {
        if (vm_node(i)->kind == S_LABEL && strcmp(vm_node(i)->name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* "goto fim;". The label may come later: link_jumps finds it. */
int parse_goto(void)
{
    int n = node_new(S_GOTO, vm_tok.line, vm_tok.col);
    vm_next_token();
    if (vm_tok.kind != TK_IDENT) {
        vm_fail_at(vm_tok.line, vm_tok.col, "esperado o nome de um rótulo antes de '%s'", tok_desc());
    }
    vm_copy_name(vm_node(n)->name, vm_tok.text);
    vm_next_token();
    tok_expect(";");
    return n;
}

/* "fim: free(p);" */
int parse_label(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int other = find_label(vm_tok.text);
    if (other >= 0) {
        vm_fail_at(line, col, "o rótulo '%s' já existe na linha %d", vm_tok.text, vm_node(other)->line);
    }
    int n = node_new(S_LABEL, line, col);
    vm_copy_name(vm_node(n)->name, vm_tok.text);
    vm_next_token();
    tok_expect(":");
    /* C17 takes neither a declaration nor the end of the block here */
    if (tok_is("}") || at_type() || tok_word("static") || tok_word("typedef")) {
        vm_fail_at(line, col, "o rótulo '%s' precisa de uma instrução depois dele: use '%s: ;'", vm_node(n)->name, vm_node(n)->name);
    }
    int marked = parse_statement();
    vm_node(n)->a = marked;
    return n;
}

static bool inside(int node, int statement)
{
    return statement <= node && node <= vm_node(statement)->last;
}

/* A warning about a node, which may be in another file than the token. */
static void warn_node(const Node *n, const char *fmt, const char *name)
{
    int file = vm_tok.file;
    vm_tok.file = n->file;
    parse_warn(n->line, n->col, fmt, name);
    vm_tok.file = file;
}

/* The declarations of one list that are in scope at the label and were
 * not at the goto: their first values never get stored. */
static void warn_skipped(int jump, int around, int first)
{
    int label = vm_node(jump)->value;
    for (int s = first; s >= 0 && s < label; s = vm_node(s)->next) {
        bool known = inside(jump, around) && s < jump;
        for (int d = s; !known && d >= 0 && vm_node(d)->kind == S_DECL; d = vm_node(d)->d) {
            if (vm_node(d)->a >= 0 || vm_node(d)->listed) {
                warn_node(vm_node(jump), "este goto pula a declaração de '%s', que chega ao rótulo sem o valor inicial", vm_node(d)->name);
            }
        }
    }
}

static void link_jump(int jump)
{
    Node *n = vm_node(jump);
    n->value = find_label(n->name);
    if (n->value < 0) {
        vm_fail_in(n->file, n->line, n->col, "goto para '%s', e nenhum rótulo desta função tem esse nome (escreva '%s:' antes de uma instrução)",
                   n->name, n->name);
    }
    vm_node(n->value)->listed = true;
    for (int i = body_at; i < n->value; i++) {
        NodeKind kind = vm_node(i)->kind;
        if ((kind == S_BLOCK || kind == S_SWITCH || kind == S_FOR) && inside(n->value, i)) {
            warn_skipped(jump, i, kind == S_FOR ? vm_node(i)->a : vm_node(i)->b);
        }
    }
}

void link_jumps(int body)
{
    vm_node(body)->last = vm_prog.node_count - 1;
    for (int i = body_at; i < vm_prog.node_count; i++) {
        if (vm_node(i)->kind == S_GOTO) {
            link_jump(i);
        }
    }
    for (int i = body_at; i < vm_prog.node_count; i++) {
        if (vm_node(i)->kind == S_LABEL && !vm_node(i)->listed) {
            warn_node(vm_node(i), "o rótulo '%s' não é usado por nenhum goto", vm_node(i)->name);
        }
    }
}
