/* RatVM v1: functions, several files, headers, linking and host APIs. */
#include <string.h>

#include "test.h"
#include "vm/vm.h"

static bool runs_to(const char *src, const char *expected)
{
    static VmResult r;
    vm_run(src, &r);
    return r.ok && strcmp(r.output, expected) == 0;
}

static bool fails_with(const char *src, const char *msg_part)
{
    static VmResult r;
    vm_run(src, &r);
    return !r.ok && strstr(r.diag.msg, msg_part) != NULL;
}

/* A small host: one counter and a log of the last value pushed. */
typedef struct {
    int pushes;
    int last;
} Probe;

static int32_t host_push(void *ctx, const int32_t *args, int argc)
{
    Probe *p = ctx;
    (void)argc;
    p->pushes++;
    p->last = args[0];
    return 0;
}

static int32_t host_twice(void *ctx, const int32_t *args, int argc)
{
    (void)ctx;
    (void)argc;
    return args[0] * 2;
}

static int32_t host_refuse(void *ctx, const int32_t *args, int argc)
{
    (void)ctx;
    (void)argc;
    if (args[0] < 0) {
        vm_host_fail("direção inválida: %d", args[0]);
    }
    return args[0];
}

void test_vm_project(void)
{
    /* functions, parameters, return values and recursion */
    CHECK(runs_to("int dobro(int x) { return x * 2; }\n"
                  "int main(void) { printf(\"%d\", dobro(21)); return 0; }", "42"));
    CHECK(runs_to("int fat(int n) { if (n <= 1) return 1; return n * fat(n - 1); }\n"
                  "int main(void) { printf(\"%d\", fat(6)); return 0; }", "720"));
    CHECK(runs_to("int soma(int a, int b);\n"
                  "int main(void) { printf(\"%d\", soma(2, 3)); return 0; }\n"
                  "int soma(int a, int b) { return a + b; }", "5"));
    CHECK(runs_to("void diz(int n) { printf(\"<%d>\", n); }\n"
                  "int main(void) { diz(1); diz(2); return 0; }", "<1><2>"));
    /* each call has its own variables */
    CHECK(runs_to("int f(int n) { int x = n + 1; return x; }\n"
                  "int main(void) { int x = 10; int y = f(1); printf(\"%d %d\", x, y); return 0; }", "10 2"));

    /* mistakes the compiler and the linker catch */
    CHECK(fails_with("int main(void) { f(1); return 0; }", "não foi declarada"));
    CHECK(fails_with("int f(int a);\nint main(void) { f(1); return 0; }", "referência indefinida para 'f'"));
    CHECK(fails_with("int f(int a) { return a; }\nint main(void) { return f(1, 2); }", "espera 1 argumento(s) e recebeu 2"));
    CHECK(fails_with("void f(void) { }\nint main(void) { int x = f(); return x; }", "é void"));
    CHECK(fails_with("void f(void) { return 1; }\nint main(void) { return 0; }", "'return' com valor"));
    CHECK(fails_with("int f(int a);\nvoid f(int a) { }\nint main(void) { return 0; }", "tipos conflitantes"));
    CHECK(fails_with("int f(void) { return f(); }\nint main(void) { return f(); }", "pilha de chamadas estourou"));
    CHECK(fails_with("int main(void) { decimal c; return 0; }", "tipo desconhecido 'decimal'"));

    /* a project: two translation units and a header */
    VmFile files[] = {
        {"include/math.h", "#ifndef MATH_H\n#define MATH_H\nint quadrado(int x);\n#endif\n"},
        {"src/main.c", "#include \"math.h\"\n#include \"math.h\"\nint main(void) {\n  printf(\"%d\", quadrado(7));\n  return 0;\n}\n"},
        {"src/math.c", "int quadrado(int x) {\n  return x * x;\n}\n"},
    };
    static VmResult r;
    int prog = vm_compile(files, 3, NULL, &r);
    CHECK(prog != 0 && r.ok);
    CHECK(vm_has_function(prog, "quadrado") && !vm_has_function(prog, "cubo"));
    vm_call(prog, "main", NULL, 0, 0, &r);
    CHECK(r.ok && strcmp(r.output, "49") == 0);
    int32_t arg = 5;
    vm_call(prog, "quadrado", &arg, 1, 0, &r);
    CHECK(r.ok && r.exit_code == 25);

    /* without the header, main.c does not know quadrado */
    VmFile no_header[] = {
        {"src/main.c", "int main(void) {\n  return quadrado(7);\n}\n"},
        {"src/math.c", "int quadrado(int x) { return x * x; }\n"},
    };
    CHECK(vm_compile(no_header, 2, NULL, &r) == 0);
    CHECK(strcmp(r.diag.file, "src/main.c") == 0 && r.diag.line == 2);

    /* the same function defined twice is a link error, naming both places */
    VmFile twice[] = {
        {"a.c", "int f(void) { return 1; }\n"},
        {"b.c", "int f(void) { return 2; }\nint main(void) { return f(); }\n"},
    };
    CHECK(vm_compile(twice, 2, NULL, &r) == 0);
    CHECK(strstr(r.diag.msg, "múltipla definição de 'f'") != NULL && strstr(r.diag.msg, "a.c:1") != NULL);
    char text[300];
    vm_format_diag(&r.diag, "ignored.c", text, sizeof text);
    CHECK(strncmp(text, "b.c:1:", 6) == 0);

    /* headers are only looked up inside the project */
    VmFile escape[] = {{"main.c", "#include \"../../etc/passwd\"\nint main(void) { return 0; }\n"}};
    CHECK(vm_compile(escape, 1, NULL, &r) == 0 && strstr(r.diag.msg, "dentro do projeto") != NULL);
    VmFile missing[] = {{"main.c", "#include \"nada.h\"\nint main(void) { return 0; }\n"}};
    CHECK(vm_compile(missing, 1, NULL, &r) == 0 && strstr(r.diag.msg, "não encontrado") != NULL);
    VmFile loop[] = {{"a.h", "#include \"a.h\"\n"}, {"main.c", "#include \"a.h\"\nint main(void) { return 0; }\n"}};
    CHECK(vm_compile(loop, 2, NULL, &r) == 0 && strstr(r.diag.msg, "aninhado demais") != NULL);

    /* runtime errors name the file where they happen */
    VmFile div[] = {
        {"main.c", "int parte(int a, int b);\nint main(void) { return parte(1, 0); }\n"},
        {"lib.c", "int parte(int a, int b) {\n  return a / b;\n}\n"},
    };
    prog = vm_compile(div, 2, NULL, &r);
    vm_call(prog, "main", NULL, 0, 0, &r);
    CHECK(!r.ok && strcmp(r.diag.file, "lib.c") == 0 && r.diag.line == 2);

    /* a host adds functions and constants; it can refuse a call */
    Probe probe = {0, 0};
    const VmHostFunc funcs[] = {
        {"push", 1, true, host_push},
        {"twice", 1, false, host_twice},
        {"check", 1, false, host_refuse},
    };
    const VmConst consts[] = {{"NORTH", 0}, {"EAST", 1}};
    VmHost host = {funcs, 3, consts, 2, &probe, 0};
    VmFile bot[] = {{"bot.c",
        "void on_turn(int n) {\n"
        "  push(twice(n) + EAST);\n"
        "  int x = check(n - 5);\n"
        "  printf(\"%d\", x);\n"
        "}\n"}};
    prog = vm_compile(bot, 1, &host, &r);
    CHECK(prog != 0);
    arg = 7;
    vm_call(prog, "on_turn", &arg, 1, 0, &r);
    CHECK(r.ok && probe.pushes == 1 && probe.last == 15 && strcmp(r.output, "2") == 0);
    arg = 1;
    vm_call(prog, "on_turn", &arg, 1, 0, &r);
    CHECK(!r.ok && r.diag.line == 3 && strstr(r.diag.msg, "direção inválida: -4") != NULL);
    /* the API cannot be redefined, and a step budget stops runaway code */
    VmFile clash[] = {{"bot.c", "int push(int a) { return a; }\n"}};
    CHECK(vm_compile(clash, 1, &host, &r) == 0 && strstr(r.diag.msg, "função da API") != NULL);
    VmFile spin[] = {{"bot.c", "void on_turn(void) { while (1) { } }\n"}};
    prog = vm_compile(spin, 1, &host, &r);
    vm_call(prog, "on_turn", NULL, 0, 50, &r);
    CHECK(!r.ok && strstr(r.diag.msg, "50 passos") != NULL);

    /* a program id goes stale when another program is compiled */
    int old = prog;
    vm_run("int main(void) { return 0; }", &r);
    vm_call(old, "on_turn", NULL, 0, 0, &r);
    CHECK(!r.ok && !vm_has_function(old, "on_turn"));

    /* Explicit activation must switch diagnostics too. A wrong host
     * cannot revive an old build, and eviction forces a rebuild. */
    CHECK(!vm_activate(old, NULL));
    CHECK(vm_activate(old, &host));
    vm_call(old, "on_turn", NULL, 0, 50, &r);
    CHECK(!r.ok && r.diag.kind == VM_ERR_STEPS && strcmp(r.diag.file, "bot.c") == 0);
    vm_run("int main(void) { return 1; }", &r);
    vm_run("int main(void) { return 2; }", &r);
    CHECK(!vm_activate(old, &host) && !vm_activate(0, NULL));

    /* the step trace shows the variables of the running call */
    vm_run("int f(int a) { int b = a + 1; return b; }\nint main(void) { int x = f(1); return x; }", &r);
    CHECK(r.ok && r.exit_code == 2);
    bool saw_param = false;
    for (int i = 0; i < r.trace_count; i++) {
        for (int v = 0; v < r.trace[i].var_count; v++) {
            if (strcmp(r.trace[i].names[v], "a") == 0 && r.trace[i].values[v] == 1) {
                saw_param = true;
            }
        }
    }
    CHECK(saw_param);
}
