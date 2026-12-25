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
#include "vm/varargs.h"

/* --- calls -------------------------------------------------------------------- */

static int parse_arguments(int call)
{
    NodeList args = {-1, -1};
    int argc = 0;
    tok_expect("(");
    if (!tok_is(")")) {
        do {
            int e = parse_expr();
            const Node *site = vm_node(call);
            const FuncEntry *fn = site->kind == N_CALL ? &vm_prog.funcs[site->value] : NULL;
            const Param *p = fn && argc < fn->param_count ? &fn->params[argc] : NULL;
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

void use_function(int f, int line, int col)
{
    FuncEntry *fn = &vm_prog.funcs[f];
    if (!fn->used && vm_src.depth.unrun == 0) { /* sizeof(f()) calls nothing */
        fn->used = true;
        fn->use_file = vm_tok.file;
        fn->use_line = line;
        fn->use_col = col;
    }
}

/* The arguments that go in the place of the "...". */
static void check_variadic(const FuncEntry *fn, const char *name, int argc, int arg, int line, int col)
{
    if (argc < fn->param_count) {
        vm_fail_at(line, col, "'%s' espera pelo menos %d argumento(s) e recebeu %d", name, fn->param_count, argc);
    }
    if (argc - fn->param_count > VM_MAX_VARIADIC) {
        vm_fail_at(line, col, "argumentos demais nas reticências (limite de %d)", VM_MAX_VARIADIC);
    }
    for (; arg >= 0; arg = vm_node(arg)->next) {
        need_value(arg);
        if (vm_node(arg)->row > 0) {
            vm_fail_at(vm_node(arg)->line, vm_node(arg)->col, "uma matriz não passa pelas reticências: passe o endereço de um elemento");
        }
    }
}

/* fn is a function, or the signature of a pointer to one. */
static int parse_typed_call(const FuncEntry *fn, const char *name, int line, int col)
{
    int n = new_typed(N_CALL, fn->returns, line, col);
    vm_node(n)->value = (int32_t)(fn - vm_prog.funcs);
    if (vm_is_struct(fn->returns)) { /* the caller keeps the record returned */
        vm_node(n)->result = sym_reserve_bytes(type_bytes(fn->returns), line, col);
    }
    const int argc = parse_arguments(n);
    if (!fn->variadic) {
        check_argc(name, fn->param_count, argc, line, col);
    }
    int arg = vm_node(n)->b;
    for (int i = 0; i < fn->param_count && arg >= 0; i++, arg = vm_node(arg)->next) {
        char what[VM_NAME_BYTES * 2 + 24];
        if (fn->params[i].name[0] != 0) {
            snprintf(what, sizeof what, vm_text("o parâmetro '%s'"), fn->params[i].name);
        } else {
            snprintf(what, sizeof what, vm_text("o argumento %d de %s"), i + 1, name);
        }
        if (fn->params[i].row > 0 && fn->params[i].row == vm_node(arg)->row && fn->params[i].type == vm_node(arg)->type) {
            continue; /* a matrix with the rows the function expects */
        }
        if (fn->params[i].row > 0) {
            vm_fail_at(vm_node(arg)->line, vm_node(arg)->col, "%s recebe uma matriz com linhas de %d elementos", what, fn->params[i].row);
        }
        check_assignable(fn->params[i].type, arg, vm_node(arg)->line, vm_node(arg)->col, what);
    }
    if (fn->variadic) {
        check_variadic(fn, name, argc, arg, line, col);
    }
    return n;
}

static int parse_user_call(int f, int line, int col)
{
    const int n = parse_typed_call(&vm_prog.funcs[f], vm_prog.funcs[f].name, line, col);
    use_function(f, line, col);
    return n;
}

int parse_indirect_call(int target, int line, int col)
{
    const FuncEntry *fn = vm_signature(vm_node(target)->type);
    const int n = parse_typed_call(fn, fn->name[0] != 0 ? fn->name : "(*f)", line, col);
    vm_node(n)->indirect = true;
    vm_node(n)->a = target;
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
    const int target = parse_expr();
    const FuncEntry start = {.returns = T_INT, .param_count = 1, .params = {{.type = T_VOID_PTR}}};
    if (!vm_is_callback(vm_node(target)->type) || !same_callback(vm_signature(vm_node(target)->type), &start)) {
        vm_fail_at(line, col, "uma thread começa numa função 'int nome(void *arg)'");
    }
    return target;
}

/* The address of the va_list a va_ function works on. */
static int parse_va_list(const char *name)
{
    const int line = vm_tok.line;
    const int col = vm_tok.col;
    const int list = parse_address_of(line, col);
    if (vm_node(list)->type != T_INT_PTR) {
        vm_fail_at(line, col, "o primeiro argumento de %s é uma va_list", name);
    }
    return list;
}

/* va_start, va_arg, va_end and va_copy, for who includes <stdarg.h>. */
static int parse_va_call(int call, const char *name, int line, int col)
{
    const FuncEntry *fn = &vm_prog.funcs[sym_function()];
    if (lex_find_macro("va_list", strlen("va_list")) < 0) {
        vm_fail_at(line, col, "'%s' vem de um cabeçalho: falta #include <stdarg.h>", name);
    }
    const int n = new_typed(N_VARARG, T_VOID, line, col);
    vm_node(n)->value = call;
    tok_expect("(");
    const int list = parse_va_list(name);
    vm_node(n)->a = list;
    if (call == VA_START) {
        const char *last = fn->variadic ? fn->params[fn->param_count - 1].name : NULL;
        if (last == NULL) {
            vm_fail_at(line, col, "va_start só existe numa função que termina em '...'");
        }
        tok_expect(",");
        if (!tok_word(last)) {
            vm_fail_at(vm_tok.line, vm_tok.col, "va_start recebe o último parâmetro antes das reticências, que aqui é '%s'", last);
        }
        vm_next_token();
    } else if (call == VA_ARG) {
        tok_expect(",");
        if (!at_type()) {
            vm_fail_at(vm_tok.line, vm_tok.col, "esperado um tipo antes de '%s'", tok_desc());
        }
        const VmType type = parse_type();
        if (type == T_VOID || vm_is_struct(type)) {
            vm_fail_at(line, col, "va_arg não lê um '%s' na RatVM: passe o endereço dele", type_name(type));
        }
        if (va_promoted(type) != type) {
            vm_fail_at(line, col, "um '%s' chega às reticências como '%s': peça este a va_arg", type_name(type), type_name(va_promoted(type)));
        }
        vm_node(n)->type = type;
    } else if (call == VA_COPY) {
        tok_expect(",");
        const int from = parse_va_list(name);
        vm_node(n)->b = from;
    }
    tok_expect(")");
    return n;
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
    int va = va_find(name);
    if (va >= 0) {
        return parse_va_call(va, name, line, col);
    }
    int n = parse_heap_call(name, line, col);
    if (n < 0) {
        vm_fail_at(line, col, "a função '%s' não foi declarada (falta um protótipo ou um #include?)", name);
    }
    return n;
}
