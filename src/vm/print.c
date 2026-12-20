#include "vm/print.h"

#include <stdio.h>
#include <string.h>

#include "vm/expr.h"
#include "vm/lib.h"

static Node *at(int node)
{
    return &vm_prog.nodes[node];
}

/* Checks a printf argument against the letter of its specifier. */
static void check_printf_arg(char spec, int arg, int line, int col)
{
    VmType t = at(arg)->type;
    if (strchr("fFeEgG", spec) && !vm_real(t))
        vm_fail_at(line, col, "%%%c precisa de float ou double", spec);
    if (strchr("diuoxXc", spec) != NULL && !vm_is_number(t)) {
        if (spec == 'd') {
            vm_fail_at(line, col, "%%d mostra um int, e o argumento é '%s' (para um endereço, use %%p)", type_name(t));
        }
        vm_fail_at(line, col, "%%%c mostra um número, e o argumento é '%s'", spec, type_name(t));
    }
    if (spec == 's' && t != T_CHAR_PTR) {
        vm_fail_at(line, col, "%%s mostra um texto, e o argumento é '%s'", type_name(t));
    }
    if (spec == 'p' && !vm_is_pointer(t)) {
        vm_fail_at(line, col, "%%p mostra um endereço, e o argumento é '%s'", type_name(t));
    }
}

/* Collects the letters of a printf's specifiers, refusing unknown ones. */
static int read_format(const char *fmt, char *specs, int max, int line, int col)
{
    int count = 0;
    for (const char *p = fmt; *p != 0; p++) {
        if (*p != '%') {
            continue;
        }
        p++;
        if (*p == '%') {
            continue;
        }
        int length = lib_specifier(p);
        if (length == 0) {
            vm_fail_at(line, col, "especificador de formato não suportado: '%%%c' (a RatVM conhece %%d, %%i, %%u, %%o, %%c, %%s, %%x, %%X, %%p, %%f, %%e, %%g e %%%%)", *p ? *p : '?');
        }
        p += length - 1;
        if (count < max) {
            specs[count] = *p;
        }
        count++;
    }
    return count;
}

int parse_printf(void)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    vm_next_token();
    tok_expect("(");
    if (vm_tok.kind != TK_STR) {
        vm_fail_at(vm_tok.line, vm_tok.col, "printf espera um texto entre aspas como primeiro argumento");
    }
    int n = node_new(S_PRINTF, line, col);
    int text_line = vm_tok.line;
    int text_col = vm_tok.col;
    parse_text(at(n)->fmt, sizeof at(n)->fmt);
    char specs[128];
    int spec_count = read_format(at(n)->fmt, specs, (int)sizeof specs, text_line, text_col);
    NodeList args = {-1, -1};
    int argc = 0;
    while (tok_accept(",")) {
        int e = parse_expr();
        if (argc < spec_count) {
            check_printf_arg(specs[argc], e, line, col);
        }
        node_append(&args, e);
        argc++;
    }
    if (argc != spec_count) {
        vm_fail_at(line, col, "printf tem %d especificador(es) e %d argumento(s)", spec_count, argc);
    }
    at(n)->b = args.first;
    at(n)->argc = argc;
    tok_expect(")");
    tok_expect(";");
    return n;
}

/* A printf of one value with a fixed format: 'puts(s);', 'putchar(c);' */
static int print_one(const char *fmt, char spec)
{
    int line = vm_tok.line;
    int col = vm_tok.col;
    int n = node_new(S_PRINTF, line, col);
    vm_next_token();
    tok_expect("(");
    int e = parse_expr();
    check_printf_arg(spec, e, line, col);
    snprintf(at(n)->fmt, sizeof at(n)->fmt, "%s", fmt);
    at(n)->b = e;
    at(n)->argc = 1;
    tok_expect(")");
    tok_expect(";");
    return n;
}

int parse_puts(void)
{
    return print_one("%s\n", 's');
}

int parse_putchar(void)
{
    return print_one("%c", 'c');
}
