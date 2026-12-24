#include "test.h"

#include <string.h>

#include "vm/vm.h"

/* <threads.h>: what runs is right, and what depends on luck is refused
 * every time, with the line that explains it. */

#define TOP "#include <stdio.h>\n#include <threads.h>\n"

static VmResult r;

static bool prints(const char *source, const char *want)
{
    vm_run(source, &r);
    if (!r.ok || strcmp(r.output, want) != 0) {
        fprintf(stderr, "  got ok=%d '%s' / %d: %s\n", r.ok, r.output, r.diag.line, r.diag.msg);
        return false;
    }
    return true;
}

static bool fails(const char *source, VmErrorKind kind, int line, const char *text)
{
    vm_run(source, &r);
    if (r.ok || r.diag.kind != kind || r.diag.line != line || strstr(r.diag.msg, text) == NULL) {
        fprintf(stderr, "  got ok=%d kind=%d line=%d: %s\n", r.ok, (int)r.diag.kind, r.diag.line, r.diag.msg);
        return false;
    }
    return true;
}

static bool races(const char *source, int line, const char *text)
{
    return fails(source, VM_ERR_MEMORY, line, text) && r.diag.fault == FAULT_RACE;
}

static void test_running(void)
{
    CHECK(prints(TOP "int twice(void *arg) { int *p = arg; *p *= 2; return 7; }\n"
                     "int main(void) { thrd_t t; int x = 21, r = 0; thrd_create(&t, twice, &x); thrd_join(t, &r);\n"
                     "printf(\"%d %d\", x, r); return 0; }", "42 7"));
    CHECK(r.threads == 1);
    /* one after the other needs no mutex: the join says who comes first */
    CHECK(prints(TOP "int total;\nint add(void *arg) { total += *(int *)arg; return 0; }\n"
                     "int main(void) { thrd_t t; int v[3] = {1, 2, 3};\n"
                     "for (int i = 0; i < 3; i++) { thrd_create(&t, add, &v[i]); thrd_join(t, NULL); }\n"
                     "printf(\"%d\", total); return 0; }", "6"));
    CHECK(r.threads == 3);
    /* neighbours in an array are not the same memory */
    CHECK(prints(TOP "int fill(void *arg) { int *p = arg; *p = 5; return 0; }\n"
                     "int main(void) { thrd_t a, b; int v[2]; thrd_create(&a, fill, &v[0]); thrd_create(&b, fill, &v[1]);\n"
                     "thrd_join(a, NULL); thrd_join(b, NULL); printf(\"%d\", v[0] + v[1]); return 0; }", "10"));
    /* two may read what nobody writes */
    CHECK(prints(TOP "int see(void *arg) { return *(int *)arg; }\n"
                     "int main(void) { thrd_t a, b; int x = 4, p, q; thrd_create(&a, see, &x); thrd_create(&b, see, &x);\n"
                     "thrd_join(a, &p); thrd_join(b, &q); printf(\"%d\", p + q); return 0; }", "8"));
    CHECK(prints("#include <stdio.h>\nint main(void) { printf(\"1\"); return 0; }", "1") && r.threads == 0);
}

static void test_races(void)
{
    CHECK(races(TOP "int total;\nint add(void *arg) {\n total++;\n return 0; }\n"
                    "int main(void) { thrd_t a, b; thrd_create(&a, add, NULL); thrd_create(&b, add, NULL);\n"
                    "thrd_join(a, NULL); thrd_join(b, NULL); return 0; }", 5, "'total'"));
    /* main looks before waiting */
    CHECK(races(TOP "int five(void *arg) {\n int *p = arg;\n *p = 5; return 0; }\n"
                    "int main(void) { thrd_t t; int x = 1; thrd_create(&t, five, &x);\n"
                    "printf(\"%d\", x);\n thrd_join(t, NULL); return 0; }", 5, "linha 7"));
    /* the address of the loop's variable, which goes on changing */
    CHECK(races(TOP "int see(void *arg) {\n return *(int *)arg; }\n"
                    "int main(void) { thrd_t t[2];\n for (int i = 0; i < 2; i++) { thrd_create(&t[i], see, &i); }\n"
                    " for (int i = 0; i < 2; i++) { thrd_join(t[i], NULL); }\n return 0; }", 4, "'i'"));
    /* the block is given back while a thread may still use it */
    CHECK(fails(TOP "#include <stdlib.h>\nint see(void *arg) { int *p = arg; return *p; }\n"
                    "int main(void) { thrd_t t; int *p = calloc(1, sizeof(int)); thrd_create(&t, see, p);\n"
                    "int x = *p; thrd_t u; thrd_create(&u, see, p); thrd_join(t, NULL);\n free(p);\n thrd_join(u, NULL); return x; }", VM_ERR_MEMORY, 4, "depois do free"));
    /* a mutex on one side only holds nobody */
    CHECK(races(TOP "mtx_t m; int total;\nint add(void *arg) { mtx_lock(&m);\n total++;\n mtx_unlock(&m); return 0; }\n"
                    "int main(void) { thrd_t t; mtx_init(&m, mtx_plain); thrd_create(&t, add, NULL);\n total++;\n"
                    "thrd_join(t, NULL); return 0; }", 5, "linha 8"));
}

static void test_order(void)
{
    const VmErrorKind run = VM_ERR_RUNTIME;
    CHECK(fails(TOP "int f(void *a) { return 0; }\nint main(void) { thrd_t t;\n thrd_create(&t, f, NULL); return 0; }", run, 5, "ninguém esperou"));
    CHECK(fails(TOP "int f(void *a) { return 0; }\nint main(void) { thrd_t t; thrd_create(&t, f, NULL); thrd_join(t, NULL);\n thrd_join(t, NULL); return 0; }",
                run, 5, "duas vezes"));
    CHECK(fails(TOP "int main(void) { mtx_t m; mtx_init(&m, mtx_plain); mtx_lock(&m);\n mtx_lock(&m); return 0; }", run, 4, "impasse"));
    CHECK(fails(TOP "mtx_t m; int f(void *a) {\n mtx_lock(&m); return 0; }\n"
                    "int main(void) { thrd_t t; mtx_init(&m, mtx_plain); mtx_lock(&m); thrd_create(&t, f, NULL); thrd_join(t, NULL); return 0; }",
                run, 4, "linha 5"));
    CHECK(fails(TOP "int main(void) { mtx_t m = 0;\n mtx_lock(&m); return 0; }", run, 4, "mtx_init"));
    CHECK(fails(TOP "int main(void) { mtx_t m; mtx_init(&m, mtx_plain);\n mtx_unlock(&m); return 0; }", run, 4, "sem mtx_lock"));
    CHECK(fails(TOP "int f(void *a) { return 0; }\nint main(void) { thrd_t t; for (int i = 0; i < 9; i++) {\n thrd_create(&t, f, NULL); thrd_join(t, NULL); } return 0; }",
                run, 5, "threads demais"));
}

static void test_refused(void)
{
    const VmErrorKind compile = VM_ERR_COMPILE;
    CHECK(fails("int f(void *a) { return 0; }\nint main(void) { int t;\n thrd_create(&t, f, 0); return 0; }", compile, 3, "#include <threads.h>"));
    CHECK(fails(TOP "int f(void) { return 0; }\nint main(void) { thrd_t t;\n thrd_create(&t, f, NULL); return 0; }", compile, 5, "void *arg"));
    CHECK(fails(TOP "int f(void *a) { return 0; }\nint main(void) { thrd_t t;\n thrd_create(t, f, NULL); return 0; }", compile, 5, "thrd_create"));
}

void test_vm_threads(void)
{
    test_running();
    test_races();
    test_order();
    test_refused();
    CHECK(prints(TOP "int main(void) { return 0; }", "")); /* nothing is left from the runs above */
}
