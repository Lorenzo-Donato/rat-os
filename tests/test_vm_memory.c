#include "test.h"

#include <string.h>

#include "vm/vm.h"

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

static bool faults(const char *source, VmFault fault, int line)
{
    vm_run(source, &r);
    if (r.ok || r.diag.kind != VM_ERR_MEMORY || r.diag.fault != fault || r.diag.line != line) {
        fprintf(stderr, "  got ok=%d fault=%d line=%d: %s\n", r.ok, r.diag.fault, r.diag.line, r.diag.msg);
        return false;
    }
    return true;
}

static bool refuses(const char *source, const char *text)
{
    vm_run(source, &r);
    if (r.ok || r.diag.kind != VM_ERR_COMPILE || strstr(r.diag.msg, text) == NULL) {
        fprintf(stderr, "  got ok=%d: %s\n", r.ok, r.diag.msg);
        return false;
    }
    return true;
}

static void test_arrays(void)
{
    CHECK(prints("int main(void) { unsigned v[3] = {0, 1, ~0U};\n printf(\"%u\", v[2]); return 0; }", "4294967295"));
    bool visible = false;
    for (int i = 0; i < r.trace_count; ++i) {
        const VmSnapshot *s = &r.trace[i];
        if (s->line == 2 && s->object_count && s->objects[0].unsigned_values &&
            s->objects[0].shown == 3 && (uint32_t)s->cells[s->objects[0].first + 2] == UINT32_MAX) visible = true;
    }
    CHECK(visible);
    CHECK(prints("int main(void) { int v[4] = {3, 1, 2}; int s = 0; for (int i = 0; i < 4; i++) { s += v[i]; } printf(\"%d\", s); return 0; }", "6"));
    CHECK(prints("int main(void) { int v[] = {5, 6, 7}; printf(\"%d %d\", sizeof v / sizeof v[0], v[2]); return 0; }", "3 7"));
    CHECK(prints("int main(void) { int a = 1, b = 2, v[2]; v[0] = a; v[1] = b; v[0] += 10; v[1]--; printf(\"%d %d\", v[0], v[1]); return 0; }", "11 1"));
    /* the index is evaluated once, even with += */
    CHECK(prints("int n(int *c) { *c += 1; return 0; }\nint main(void) { int c = 0; int v[1] = {1}; v[n(&c)] += 1; printf(\"%d %d\", c, v[0]); return 0; }", "1 2"));
    CHECK(prints("int main(void) { int i = 5; i++; ++i; i -= 3; i *= 2; i /= 4; i %= 3; printf(\"%d\", i); return 0; }", "2"));

    CHECK(faults("int main(void) {\n int v[4] = {0};\n int i = 4;\n v[i] = 1;\n return 0; }", FAULT_OUT_OF_BOUNDS, 4));
    CHECK(r.diag.object_addr == r.last.objects[0].addr && r.diag.access_index == 4 && r.diag.access_count == 4);
    CHECK(strstr(r.diag.msg, "'v' tem 4 elemento(s), índices 0 a 3, e o índice usado foi 4") != NULL);
    CHECK(faults("int main(void) {\n int v[4] = {0}; int w[4] = {0};\n return v[6] + w[0]; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(faults("int main(void) {\n int v[4] = {0};\n return v[-1]; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(faults("int main(void) {\n int v[2];\n v[0] = 1;\n return v[1]; }", FAULT_UNWRITTEN, 4));
    CHECK(r.diag.object_addr && r.diag.access_index == 1 && r.diag.access_count == 2);
    CHECK(faults("int main(void) {\n int v[1];\n return v[0]; }", FAULT_UNWRITTEN, 3));
    /* a loop's array is new in every turn */
    CHECK(faults("int main(void) {\n for (int i = 0; i < 2; i++) {\n int v[2];\n if (i == 1) { return v[0]; }\n v[0] = 7; }\n return 0; }", FAULT_UNWRITTEN, 4));

    CHECK(refuses("int main(void) { int n = 3; int v[n]; return 0; }", "precisa ser um número"));
    CHECK(refuses("int main(void) { int v[2] = {1, 2, 3}; return 0; }", "recebeu 3 valores"));
    CHECK(refuses("int main(void) { int v[2]; v = 0; return 0; }", "é um vetor"));
    CHECK(refuses("int main(void) { int v[]; return 0; }", "falta o tamanho"));
    CHECK(refuses("int main(void) { int v[3000]; return 0; }", "de 1 a 1024"));
}

static void test_pointers(void)
{
    CHECK(prints("void troca(int *a, int *b) { int t = *a; *a = *b; *b = t; }\nint main(void) { int x = 1, y = 2; troca(&x, &y); printf(\"%d %d\", x, y); return 0; }", "2 1"));
    CHECK(prints("int soma(int v[], int n) { int s = 0; int *fim = v + n; while (v != fim) { s += *v; v++; } return s; }\nint main(void) { int v[3] = {1, 2, 3}; printf(\"%d\", soma(v, 3)); return 0; }", "6"));
    CHECK(prints("int main(void) { int x = 4; int *p = &x; int **q = &p; **q = 9; printf(\"%d %d\", x, *p == 9); return 0; }", "9 1"));
    CHECK(prints("int main(void) { int v[5] = {0}; int *a = &v[1]; int *b = &v[4]; printf(\"%d %d\", b - a, a < b); return 0; }", "3 1"));
    CHECK(prints("int main(void) { int *p = NULL; if (!p) { printf(\"nulo\"); } return 0; }", "nulo"));
    CHECK(prints("int main(void) { int x = 0; printf(\"%p\", &x); return 0; }", "0x1000"));
    /* sizeof of an array parameter is the size of a pointer, as in C */
    CHECK(prints("int t(int v[8]) { return sizeof v; }\nint main(void) { int v[8] = {0}; printf(\"%d %d\", t(v), sizeof(v)); return 0; }", "4 32"));

    CHECK(faults("int main(void) {\n int *p = NULL;\n *p = 1;\n return 0; }", FAULT_NULL, 3));
    CHECK(faults("int *f(void) { int x = 1; return &x; }\nint main(void) {\n int *p = f();\n return *p; }", FAULT_DEAD_FRAME, 4));
    /* the neighbor of a variable is not reachable through it */
    CHECK(faults("int main(void) {\n int a = 1; int b = 2; int *p = &a;\n p++;\n return *p + b; }", FAULT_OUT_OF_BOUNDS, 4));
    CHECK(faults("int main(void) {\n int a = 1; int *p = &a;\n p += 2;\n return 0; }", FAULT_OUT_OF_BOUNDS, 3));

    CHECK(refuses("int main(void) { int *p = 5; return 0; }", "tipos incompatíveis: 'p' é 'int *' e recebeu 'int'"));
    CHECK(refuses("int main(void) { int x = 1; int y = &x; return y; }", "tipos incompatíveis"));
    CHECK(refuses("int main(void) { int x = 1; return *x; }", "só um ponteiro"));
    CHECK(refuses("void f(int *p) { *p = 1; }\nint main(void) { int x = 0; f(x); return x; }", "o parâmetro 'p'"));
    CHECK(refuses("int main(void) { int x = 1; printf(\"%d\", &x); return 0; }", "%d mostra um int"));
    CHECK(refuses("int main(void) { int x; int *p = &x; return p * 2; }", "precisa de int"));
    CHECK(refuses("int f(int *p);\nint f(int p) { return p; }\nint main(void) { return 0; }", "tipos conflitantes"));
}

static void test_heap(void)
{
    CHECK(prints("int main(void) { int n = 4; int *v = malloc(n * sizeof(int)); for (int i = 0; i < n; i++) { v[i] = i * i; } printf(\"%d\", v[3]); free(v); return 0; }", "9"));
    CHECK(r.leaked_blocks == 0 && r.peak_heap_bytes == 16);
    CHECK(prints("int main(void) { char *a = malloc(3); char *b = malloc(5); free(a); char *c = malloc(2); free(c); free(b); return 0; }", ""));
    CHECK(r.peak_heap_bytes == 8 && !r.leaked_blocks);
    CHECK(prints("int main(void) { return 0; }", "") && r.peak_heap_bytes == 0 && !r.printed_variable);
    CHECK(prints("int main(void) { int *v = (int *)calloc(3, sizeof(int)); printf(\"%d\", v[2]); free(v); free(NULL); return 0; }", "0"));

    CHECK(prints("int main(void) {\n int *v = malloc(8);\n v[0] = 1;\n return 0; }", ""));
    CHECK(r.leaked_blocks == 1 && r.leak.line == 2 && r.leak.fault == FAULT_LEAK);
    CHECK(strstr(r.leak.msg, "8 bytes") != NULL);

    CHECK(faults("int main(void) {\n int *v = malloc(8);\n v[2] = 1;\n return 0; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(faults("int main(void) {\n int *v = malloc(3);\n v[0] = 1;\n return 0; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(strstr(r.diag.msg, "sizeof(int)") != NULL);
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n return v[0]; }", FAULT_UNWRITTEN, 3));
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n v[0] = 1;\n free(v);\n return v[0]; }", FAULT_FREED, 5));
    CHECK(strstr(r.diag.msg, "linha 2 foi liberado na linha 4") != NULL);
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n free(v);\n free(v);\n return 0; }", FAULT_DOUBLE_FREE, 4));
    CHECK(faults("int main(void) {\n int x = 1;\n free(&x);\n return x; }", FAULT_BAD_FREE, 3));
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n free(v + 1);\n return 0; }", FAULT_BAD_FREE, 3));

    /* realloc keeps the beginning, moves the block and leaves it alone when it cannot */
    CHECK(prints("int main(void) { int *v = malloc(8); v[0] = 5; v[1] = 6; v = realloc(v, 12); v[2] = 7; printf(\"%d %d %d\", v[0], v[1], v[2]); free(v); return 0; }", "5 6 7"));
    CHECK(r.leaked_blocks == 0 && r.peak_heap_bytes == 20 && r.heap_requests == 2);
    CHECK(prints("int main(void) { double *v = calloc(3, sizeof(double)); v[0] = 1.5; v = realloc(v, sizeof(double)); printf(\"%.1f\", v[0]); free(v); return 0; }", "1.5"));
    CHECK(prints("int main(void) { char *s = realloc(NULL, 3); strcpy(s, \"oi\"); char *t = realloc(s, 90000); printf(\"%s %d\", s, t == NULL); free(s); return 0; }", "oi 1"));
    CHECK(faults("int main(void) {\n int *v = malloc(4);\n v[0] = 1;\n int *w = realloc(v, 8);\n v[0] = 2;\n free(w);\n return 0; }", FAULT_FREED, 5));
    CHECK(faults("int main(void) {\n int *v = malloc(4);\n v[0] = 1;\n v = realloc(v, 8);\n return v[1]; }", FAULT_UNWRITTEN, 5));
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n v = realloc(v, 4);\n v[1] = 1;\n return 0; }", FAULT_OUT_OF_BOUNDS, 4));
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n free(v);\n v = realloc(v, 16);\n return 0; }", FAULT_FREED, 4));
    CHECK(faults("int main(void) {\n int x = 1;\n int *v = realloc(&x, 8);\n return v == NULL; }", FAULT_BAD_FREE, 3));
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n v = realloc(v + 1, 8);\n return 0; }", FAULT_BAD_FREE, 3));
    CHECK(faults("int main(void) {\n int *v = malloc(8);\n v = realloc(v, 0);\n return 0; }", FAULT_BAD_FREE, 3));
    CHECK(prints("int main(void) { int *v = NULL; for (int n = 1; n <= 60; n++) { v = realloc(v, n * sizeof(int)); v[n - 1] = n; } printf(\"%d %d\", v[0], v[59]); free(v); return 0; }", "1 60"));
    CHECK(refuses("struct S { int x; };\nint main(void) { struct S s = {1}; int *v = realloc(s, 8); return 0; }", "o primeiro argumento de realloc"));
    /* freed blocks are never joined: growing one by one ends in a refusal */
    CHECK(prints("int main(void) { int *v = NULL; int n = 1; while (1) { int *w = realloc(v, n * sizeof(int)); if (w == NULL) { break; } v = w; n++; } printf(\"%d\", n > 60 && n < 300); free(v); return 0; }", "1"));

    /* freed memory comes back once the heap runs out of fresh room */
    CHECK(prints("int main(void) { for (int i = 0; i < 2000; i++) { int *v = malloc(400); if (v == NULL) { printf(\"cheio\"); return 1; } v[99] = i; free(v); } printf(\"ok\"); return 0; }", "ok"));
    /* a full heap gives NULL, as in C */
    CHECK(prints("int main(void) { int n = 0; while (malloc(4096) != NULL) { n++; } printf(\"%d\", n); return 0; }", "3"));
    CHECK(prints("int main(void) { int *p = malloc(0 - 4); printf(\"%d\", p == NULL); return 0; }", "1"));
    CHECK(prints("int main(void) { int *a = calloc(0 - 2, 0 - 4); int *b = calloc(0 - 2, 0); int *c = calloc(0, 0 - 4);"
                 " printf(\"%d %d %d\", a == NULL, b == NULL, c == NULL); return 0; }", "1 1 1"));
    CHECK(faults("int main(void) {\n int x = 0;\n memcpy(&x, &x, -40000);\n return 0; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(faults("int main(void) {\n int x = 0;\n memset(&x, 0, -40000);\n return 0; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(faults("int main(void) {\n int v[2] = {1, 2};\n memcpy(&v[1], &v[0], 2147483647);\n return 0; }", FAULT_OUT_OF_BOUNDS, 3));
    /* library byte work respects the step budget immediately */
    VmFile heavy = {"h.c", "int main(void) { char buf[1024]; memset(buf, 1, 1024); return buf[0]; }"};
    int hp = vm_compile(&heavy, 1, NULL, &r);
    CHECK(hp != 0);
    vm_call(hp, "main", NULL, 0, 20, &r);
    CHECK(!r.ok && r.diag.kind == VM_ERR_STEPS);
}

static void test_view(void)
{
    vm_run("int f(int *v) {\n v[1] = 9;\n return 0; }\nint main(void) { int v[3] = {1, 2, 3}; int *h = malloc(8); f(v); free(h); return 0; }", &r);
    CHECK(r.ok);
    const VmSnapshot *inside = NULL;
    for (int i = 0; i < r.trace_count; i++) {
        if (r.trace[i].line == 3) {
            inside = &r.trace[i];
        }
    }
    CHECK(inside != NULL && inside->depth == 2);
    CHECK(strcmp(inside->frames[0], "f") == 0 && strcmp(inside->frames[1], "main") == 0);
    const VmObject *v = &inside->objects[0];
    CHECK(strcmp(v->name, "v") == 0 && v->cells == 3 && v->shown == 3 && v->addr == VM_STACK_BASE);
    CHECK(inside->cells[v->first + 1] == 9 && inside->written[v->first + 1]);
    const VmObject *heap = &inside->objects[inside->object_count - 1];
    CHECK(heap->heap && !heap->freed && heap->cells == 2 && !inside->written[heap->first]);
    /* main's h holds the heap block's address */
    const VmObject *h = &inside->objects[1];
    CHECK(h->pointers && inside->cells[h->first] == heap->addr);
    CHECK(r.last.object_count > 0);
    CHECK(r.last.objects[r.last.object_count - 1].freed);

    /* the state when a fault stops the program, for the explanation */
    CHECK(faults("int main(void) {\n int v[2] = {1, 2};\n return v[2]; }", FAULT_OUT_OF_BOUNDS, 3));
    CHECK(r.last.line == 3 && r.last.object_count == 1 && r.last.depth == 1);

    /* a chain of many variables and a big array fit the fixed snapshot */
    vm_run("int main(void) { int a[100] = {0}; int b[100] = {0}; return a[0] + b[0]; }", &r);
    CHECK(r.ok && r.last.cell_count <= VM_TRACE_CELLS);
}

void test_vm_memory(void)
{
    test_arrays();
    test_pointers();
    test_heap();
    test_view();
}
