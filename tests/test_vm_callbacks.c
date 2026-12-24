/* Functions as values, variadic functions, flexible arrays, bytes and
 * strict aliasing: what runs, and what each mistake says. What runs is
 * also compared with GCC, in tests/c. */
#include "test.h"

#include <stdio.h>
#include <string.h>

#include "vm/vm.h"

static VmResult r;

static bool prints(const char *source, const char *output)
{
    vm_run(source, &r);
    if (!r.ok || strcmp(r.output, output) != 0) {
        fprintf(stderr, "  %s\n  line %d: %s [%s]\n", source, r.diag.line, r.diag.msg, r.output);
        return false;
    }
    return true;
}

static bool refuses(const char *source, const char *words)
{
    vm_run(source, &r);
    if (r.ok || strstr(r.diag.msg, words) == NULL) {
        fprintf(stderr, "  %s\n  \"%s\" not in: %s\n", source, words, r.ok ? r.output : r.diag.msg);
        return false;
    }
    return true;
}

static bool warns(const char *source, const char *words)
{
    vm_run(source, &r);
    for (int i = 0; i < r.warning_count; i++) {
        if (strstr(r.warnings[i].msg, words) != NULL) {
            return r.ok;
        }
    }
    return false;
}

#define TWICE "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\nint twice(int x) { return 2 * x; }\nint less(int x) { return x - 1; }\nvoid quiet(void) { }\n"
#define RUN(body) TWICE "int main(void) { " body " return 0; }"

static void test_function_pointers(void)
{
    CHECK(prints(RUN("int (*f)(int) = twice; int (*g)(int) = &less; printf(\"%d %d %d\", f(3), (*g)(3), f == g);"), "6 2 0"));
    CHECK(prints(RUN("int (*t[])(int) = {twice, less, NULL}; int s = 0; for (int i = 0; t[i]; i++) s += t[i](10); printf(\"%d %d\", s, (int)sizeof t);"), "29 12"));
    CHECK(prints(TWICE "typedef int (*F)(int);\nF pick(int k) { return k ? twice : less; }\nint main(void) { printf(\"%d %d\", pick(1)(4), pick(0)(4)); return 0; }", "8 3"));
    /* where a value is asked for, and where it is called */
    CHECK(refuses(RUN("int (*f)(int) = quiet;"), "assinatura de função incompatível"));
    CHECK(refuses(RUN("int (*f)(int) = 3;"), "é um ponteiro de função"));
    CHECK(refuses(RUN("int (*f)(int) = twice; f = f + 1;"), "não para contas"));
    CHECK(refuses(RUN("int (*f)(int) = NULL; printf(\"%d\", f(1));"), "NULL"));
    CHECK(refuses(RUN("int (*t[2])(int) = {twice, less}; int i = 2; printf(\"%d\", t[i](1));"), "acesso fora do limite"));
    CHECK(refuses(RUN("int (*f)(const char *) = strlen;"), "é da biblioteca"));
    /* a name is visible in its own initializer, but holds nothing yet */
    CHECK(prints(RUN("int *p = malloc(sizeof *p); *p = 7; printf(\"%d\", *p); free(p);"), "7"));
    CHECK(prints(TWICE "static inline int half(int x) { return x / 2; }\nint main(void) { printf(\"%d\", half(9)); return 0; }", "4"));
    CHECK(refuses("inline int half(int x) { return x / 2; }\nint main(void) { return half(9); }", "static inline"));
}

#define LOG "#include <stdarg.h>\n#include <stdio.h>\nint sum(int n, ...) { int s = 0; va_list ap; va_start(ap, n); for (int i = 0; i < n; i++) s += va_arg(ap, int); va_end(ap); return s; }\n"

static void test_variadic(void)
{
    CHECK(prints(LOG "int main(void) { char c = 5; printf(\"%d %d\", sum(0), sum(3, 1, c, sum(1, 4))); return 0; }", "0 10"));
    CHECK(refuses(LOG "int main(void) { return sum(3, 1, 2); }", "só vieram 2"));
    CHECK(refuses(LOG "int main(void) { return sum(1, 2.5); }", "'double'"));
    CHECK(refuses(LOG "int main(void) { return sum(); }", "pelo menos 1"));
    CHECK(refuses("int f(int n, ...) { va_list ap; return n; }\nint main(void) { return f(1); }", "va_list"));
    CHECK(refuses("#include <stdarg.h>\nint f(int n, ...) { va_list ap; return va_arg(ap, int); }\nint main(void) { return f(1, 2); }", "não está aberta"));
    CHECK(refuses("#include <stdarg.h>\nint f(int n, ...) { va_list ap; va_start(ap, n); char c = va_arg(ap, char); va_end(ap); return c; }\nint main(void) { return f(1, 2); }", "chega às reticências como 'int'"));
}

#define BAG "#include <stdio.h>\n#include <stdlib.h>\nstruct Bag { int n; int v[]; };\n"

static void test_flexible_and_bytes(void)
{
    CHECK(prints(BAG "int main(void) { struct Bag *b = malloc(sizeof(struct Bag) + 3 * sizeof(int)); b->n = 3; for (int i = 0; i < 3; i++) b->v[i] = i * i; printf(\"%d %d\", (int)sizeof(struct Bag), b->v[2]); free(b); return 0; }", "4 4"));
    CHECK(refuses(BAG "int main(void) { struct Bag *b = malloc(sizeof(struct Bag) + 2 * sizeof(int)); b->v[2] = 1; free(b); return 0; }", "acesso fora do limite"));
    CHECK(refuses("int f(int a) { return a; }\nint main(void) { int (*z)(int, int) = f; return 0; }", "recebeu 'int (*)(int)'"));
    CHECK(refuses("struct Bad { int n; int v[]; int m; };\nint main(void) { return 0; }", "só pode ser o último campo"));
    CHECK(refuses("struct Bad { int v[]; int n; };\nint main(void) { return 0; }", "falta o tamanho"));
    CHECK(refuses("struct Small { unsigned a : 3; };\nint main(void) { return 0; }", "campos de bits"));
    CHECK(prints("#include <stdio.h>\nint main(void) { unsigned char c = 250; c += 10; signed char s = (signed char)200; printf(\"%d %d\", c, s); return 0; }", "4 -56"));
}

static void test_aliasing(void)
{
    const char *words = "strict aliasing";
    CHECK(warns(RUN("float f = 1.0f; unsigned u = *(unsigned *)&f; printf(\"%u\", u);"), words));
    CHECK(!warns(RUN("float f = 1.0f; unsigned u; memcpy(&u, &f, sizeof u); printf(\"%u\", u);"), words));
    CHECK(!warns(RUN("int x = 1; unsigned char *b = (unsigned char *)&x; unsigned *u = (unsigned *)&x; printf(\"%d %u\", b[0], *u);"), words));
}

static void test_new_facts(void)
{
    VmFacts facts;
    VmFile file = {"fatos.c", RUN("int (*f)(int) = twice; int x = f(1) & 3; x <<= 1; x = ~x; float *p = (float *)&x; printf(\"%d\", x + less(*p > 0));")};
    CHECK(vm_compile(&file, 1, NULL, &r) != 0);
    vm_facts(0, &facts);
    CHECK(facts.indirect_calls == 1 && facts.bit_ops == 3 && facts.type_puns == 1);
}

void test_vm_callbacks(void)
{
    test_function_pointers();
    test_variadic();
    test_flexible_and_bytes();
    test_aliasing();
    test_new_facts();
}
