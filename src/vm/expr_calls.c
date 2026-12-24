/* Calls in an expression. */
#include <stdio.h>
#include <string.h>

#include "vm/decl.h"
#include "vm/expr.h"
#include "vm/expr_parts.h"
#include "vm/lexer_parts.h"
#include "vm/lib.h"
#include "vm/messages.h"
#include "vm/threads.h"

/* --- calls -------------------------------------------------------------------- */

static int parse_arguments(int call)
{
    NodeList args = {-1, -1};
    int argc = 0;
    tok_expect("(");
    if (!tok_is(")")) {
        do {
            const Node *site = vm_node(call);
            const FuncEntry *fn = site->kind == N_CALL ? &vm_prog.funcs[site->value] : NULL;
            const Param *p = fn && argc < fn->param_count ? &fn->params[argc] : NULL;
            int e = p && p->callback ? callback_target(p->callback - 1, vm_tok.line, vm_tok.col) : parse_expr();
            if (!p || !vm_is_struct(p->type)) need_value(e);
            node_append(&args, e);
            argc++;
        } while (tok_accept(","));
    }
    tok_expect(")");
    vm_node(call)->b = args.first;
    vm_node(call)->argc = argc;
    return argc;
}

static void check_argc(const char *name, int expected, int argc, int line, int col)
{
    if (argc != expected) {
        vm_fail_at(line, col, "'%s' espera %d argumento(s) e recebeu %d", name, expected, argc);
    }
}

static int parse_user_call(int f, int line, int col)
{
    FuncEntry *fn = &vm_prog.funcs[f];
    int n = new_typed(N_CALL, fn->returns, line, col);
    vm_node(n)->value = f;
    if (vm_is_struct(fn->returns)) { /* the caller keeps the record returned */
        vm_node(n)->result = sym_reserve_bytes(type_bytes(fn->returns), line, col);
    }
    check_argc(fn->name, fn->param_count, parse_arguments(n), line, col);
    int arg = vm_node(n)->b;
    for (int i = 0; i < fn->param_count; i++, arg = vm_node(arg)->next) {
        char what[VM_NAME_BYTES + 24];
        snprintf(what, sizeof what, vm_text("o parâmetro '%s'"), fn->params[i].name);
        if (fn->params[i].row > 0 && fn->params[i].row == vm_node(arg)->row && fn->params[i].type == vm_node(arg)->type) {
            continue; /* a matrix with the rows the function expects */
        }
        if (fn->params[i].row > 0) {
            vm_fail_at(vm_node(arg)->line, vm_node(arg)->col, "%s recebe uma matriz com linhas de %d elementos", what, fn->params[i].row);
        }
        check_assignable(fn->params[i].type, arg, vm_node(arg)->line, vm_node(arg)->col, what);
    }
    if (!fn->used) {
        fn->used = true;
        fn->use_file = vm_tok.file;
        fn->use_line = line;
        fn->use_col = col;
    }
    return n;
}

static int parse_host_call(int h, int line, int col)
{
    const VmHostFunc *fn = &vm_prog.host->funcs[h];
    int n = new_typed(N_HOST, fn->returns_void ? T_VOID : T_INT, line, col);
    vm_node(n)->value = h;
    check_argc(fn->name, fn->argc, parse_arguments(n), line, col);
    for (int arg = vm_node(n)->b; arg >= 0; arg = vm_node(arg)->next) {
        need_int(arg, vm_node(arg)->line, vm_node(arg)->col, fn->name);
    }
    return n;
}

/* malloc, calloc, realloc and free belong to the machine. Returns -1 for others. */
static int parse_heap_call(const char *name, int line, int col)
{
    bool calloc_call = strcmp(name, "calloc") == 0;
    bool realloc_call = strcmp(name, "realloc") == 0;
    bool free_call = strcmp(name, "free") == 0;
    if (!calloc_call && !realloc_call && !free_call && strcmp(name, "malloc") != 0) {
        return -1;
    }
    int n = new_typed(free_call ? N_FREE : N_ALLOC, free_call ? T_VOID : T_VOID_PTR, line, col);
    check_argc(name, calloc_call || realloc_call ? 2 : 1, parse_arguments(n), line, col);
    int first = vm_node(n)->b;
    int second = vm_node(first)->next;
    vm_node(n)->a = first;
    vm_node(n)->b = second;
    vm_node(n)->value = calloc_call ? ALLOC_ZEROED : realloc_call ? ALLOC_RESIZED : ALLOC_PLAIN;
    if (realloc_call) {
        check_assignable(T_VOID_PTR, first, line, col, "o primeiro argumento de realloc");
        need_int(second, line, col, name);
    } else if (free_call) {
        check_assignable(T_VOID_PTR, first, line, col, "o argumento de free");
    } else {
        need_int(first, line, col, name);
        if (second >= 0) {
            need_int(second, line, col, name);
        }
    }
    return n;
}

/* strlen, strcmp... A program may define its own instead. */
static int parse_lib_call(int which, int line, int col)
{
    const LibFunc *fn = lib_at(which);
    int n = new_typed(N_LIB, fn->returns, line, col);
    vm_node(n)->value = which;
    check_argc(fn->name, fn->argc, parse_arguments(n), line, col);
    int arg = vm_node(n)->b;
    for (int i = 0; i < fn->argc; i++, arg = vm_node(arg)->next) {
        char what[VM_NAME_BYTES + 24];
        snprintf(what, sizeof what, vm_text("o argumento %d de %s"), i + 1, fn->name);
        check_assignable(fn->params[i], arg, vm_node(arg)->line, vm_node(arg)->col, what);
    }
    return n;
}

/* The second argument of thrd_create: "int name(void *)". */
static int parse_thread_function(void)
{
    const int line = vm_tok.line;
    const int col = vm_tok.col;
    const int target = callback_target(-1, line, col);
    const FuncEntry *fn = vm_node(target)->kind == N_NUM ? &vm_prog.funcs[vm_node(target)->value] : NULL;
    if (fn == NULL || fn->returns != T_INT || fn->param_count != 1 || fn->params[0].type != T_VOID_PTR) {
        vm_fail_at(line, col, "uma thread começa numa função 'int nome(void *arg)'");
    }
    return target;
}

/* thrd_create, thrd_join and the mutexes, for who includes <threads.h>. */
static int parse_thread_call(int call, int line, int col)
{
    const char *name = thr_name(call);
    if (lex_find_macro("thrd_success", strlen("thrd_success")) < 0) {
        vm_fail_at(line, col, "'%s' vem de um cabeçalho: falta #include <threads.h>", name);
    }
    const int n = new_typed(N_THREAD, T_INT, line, col);
    NodeList args = {-1, -1};
    int argc = 0;
    vm_node(n)->value = call;
    tok_expect("(");
    while (!tok_is(")")) {
        const int at_line = vm_tok.line;
        const int at_col = vm_tok.col;
        const int e = call == THR_CREATE && argc == 1 ? parse_thread_function() : parse_expr();
        const VmType want = (call == THR_JOIN && argc == 0) || (call == THR_MTX_INIT && argc == 1) ? T_INT
                            : call == THR_CREATE && argc == 2                                    ? T_VOID_PTR
                                                                                                 : T_INT_PTR;
        if (argc < thr_argc(call) && !(call == THR_CREATE && argc == 1)) {
            char what[VM_NAME_BYTES + 24];
            need_value(e);
            snprintf(what, sizeof what, vm_text("o argumento %d de %s"), argc + 1, name);
            check_assignable(want, e, at_line, at_col, what);
        }
        node_append(&args, e);
        argc++;
        if (!tok_accept(",")) {
            break;
        }
    }
    tok_expect(")");
    vm_node(n)->b = args.first;
    vm_node(n)->argc = argc;
    check_argc(name, thr_argc(call), argc, line, col);
    return n;
}

int parse_call(const char *name, int line, int col)
{
    VarEntry *v = sym_var(name);
    if (v && v->callback) {
        v->read = true;
        int n = parse_user_call(v->callback - 1, line, col);
        vm_node(n)->indirect = true;
        vm_node(n)->a = variable_node(v, line, col); /* reads a local slot or a global */
        return n;
    }
    if (v != NULL) {
        vm_fail_at(line, col, "'%s' é uma variável, não uma função", name);
    }
    int f = sym_visible_func(name);
    if (f >= 0) {
        return parse_user_call(f, line, col);
    }
    int h = sym_host_func(name);
    if (h >= 0) {
        return parse_host_call(h, line, col);
    }
    int lib = lib_find(name);
    if (lib >= 0) {
        return parse_lib_call(lib, line, col);
    }
    int thread = thr_find(name);
    if (thread >= 0) {
        return parse_thread_call(thread, line, col);
    }
    int n = parse_heap_call(name, line, col);
    if (n < 0) {
        vm_fail_at(line, col, "a função '%s' não foi declarada (falta um protótipo ou um #include?)", name);
    }
    return n;
}
