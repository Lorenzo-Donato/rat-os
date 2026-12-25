#include "test.h"

#include <stdio.h>
#include <string.h>

#include "vm/vm.h"

/* char, texts, struct, enum, globals, matrices and the preprocessor.
 * What these print in a correct program is checked against gcc by
 * tests/c; here are the mistakes and what is refused. */

static VmResult r; /* large */

static bool faults(const char *src, VmFault fault, int line, const char *says)
{
    vm_run(src, &r);
    bool ok = !r.ok && r.diag.fault == fault && r.diag.line == line && strstr(r.diag.msg, says) != NULL;
    if (!ok) {
        fprintf(stderr, "  got ok=%d fault=%d line=%d: %s\n", r.ok, r.diag.fault, r.diag.line, r.diag.msg);
    }
    return ok;
}

static bool refuses(const char *src, const char *says)
{
    vm_run(src, &r);
    bool ok = !r.ok && r.diag.kind == VM_ERR_COMPILE && strstr(r.diag.msg, says) != NULL;
    if (!ok) {
        fprintf(stderr, "  got ok=%d '%s': %s\n", r.ok, r.output, r.diag.msg);
    }
    return ok;
}

static bool prints(const char *src, const char *wanted)
{
    vm_run(src, &r);
    bool ok = r.ok && strcmp(r.output, wanted) == 0;
    if (!ok) {
        fprintf(stderr, "  got ok=%d '%s' / %d: %s\n", r.ok, r.output, r.diag.line, r.diag.msg);
    }
    return ok;
}

static bool warns(const char *src, const char *says)
{
    vm_run(src, &r);
    for (int i = 0; i < r.warning_count; i++) {
        if (strstr(r.warnings[i].msg, says) != NULL) {
            return true;
        }
    }
    return false;
}

/* size_t has no sign, and sizeof takes any expression without running it.
 * tests/c/sizeof.c compares the values with a C compiler. */
static void test_sizes(void)
{
    CHECK(prints("int main(void) { printf(\"%d %d %d\", sizeof(int) > -1, strlen(\"abc\") > -1, sizeof(int) - 5 < 0); return 0; }", "0 0 0"));
    CHECK(prints("int main(void) { printf(\"%zu %zu\", sizeof(1 + 2), sizeof(1 ? (char)1 : (char)2)); return 0; }", "4 4"));
    CHECK(prints("_Static_assert(sizeof(int) > -1 == 0, \"no sign\");\nint main(void) { return 0; }", ""));
    CHECK(refuses("int main(void) { return sizeof(1 + 2; }", "esperado ')'"));
    CHECK(refuses("int main(void) { return sizeof(int[]); }", "precisa do tamanho"));
    CHECK(refuses("int main(void) { return sizeof(void); }", "não tem tamanho"));
    /* a name inside it is used, but not read */
    CHECK(!warns("int main(void) { int x; return sizeof(x + 1); }", "x"));
    CHECK(warns("int main(void) { int x; int n = sizeof x; return n + x; }", "inicializada"));
    CHECK(prints("int never(void);\nint main(void) { printf(\"%zu\", sizeof(never() + 1)); return 0; }", "4"));
    CHECK(refuses("int never(void);\nint main(void) { int n = sizeof(never()); return n + never(); }", "referência indefinida"));
}

/* tests/c/inicializadores.c compares the ones C accepts. */
static void test_initializers(void)
{
    CHECK(prints("int main(void) { int a[4] = {[2] = 3, 4}, m[2][2] = {1, 2, 3, 4}; printf(\"%d %d %d\", a[0], a[3], m[1][0]); return 0; }", "0 4 3"));
    CHECK(refuses("int main(void) { int a[4] = {[4] = 1}; return a[0]; }", "vão de 0 a 3"));
    CHECK(refuses("int main(void) { int a[4] = {[-1] = 1}; return a[0]; }", "vão de 0 a 3"));
    CHECK(refuses("int main(void) { int n = 1; int a[4] = {[n] = 1}; return a[0]; }", "precisa ser uma constante"));
    CHECK(refuses("int main(void) { int a[4] = {[1] 2}; return a[0]; }", "esperado '='"));
    CHECK(refuses("int main(void) { int a[4] = {.x = 2}; return a[0]; }", "esperado '['"));
    CHECK(refuses("int main(void) { int a[4] = {[3] = 2, 1}; return a[0]; }", "4 elemento(s), e aqui"));
    CHECK(refuses("int main(void) { int m[2][2] = {1, 2, 3, 4, 5}; return m[0][0]; }", "2 linha(s), e aqui"));
    CHECK(refuses("int main(void) { int a[2] = 1; return a[0]; }", "esperado '{'"));
    CHECK(refuses("int main(void) { int a[] = {[2000000000] = 1}; return a[0]; }", "não tem a posição"));
    CHECK(refuses("int main(void) { int a[4] = {[0 ... 3] = 1}; return a[0]; }", "extensão do GCC"));
    CHECK(refuses("struct P { int x; int y; };\nint main(void) { struct P p = (struct P){1, 2}; return p.x; }", "literais compostos"));
    CHECK(refuses("union U { int a; char b; };\nint main(void) { union U u = {.a = 1, .b = 2}; return u.a; }", "apenas um campo"));
    CHECK(refuses("struct P { int x; int y; };\nstruct Q { int z; };\nint main(void) { struct Q q = {1}; struct P p[1] = {q}; return p[0].x; }", "tipos incompatíveis"));
}

/* tests/c/ponteiros_vetor.c and tests/c/nulos.c compare the ones C accepts. */
static void test_whole_arrays(void)
{
    CHECK(prints("int main(void) { int a[3] = {1, 2, 3}; int (*p)[3] = &a; printf(\"%zu %d\", sizeof(*(&a)), (*p)[2]); return 0; }", "12 3"));
    CHECK(refuses("int main(void) { int a[3] = {1}; int *p = &a; return *p; }", "tire o '&'"));
    CHECK(refuses("int main(void) { int a[3] = {1}; int (*p)[4] = &a; return (*p)[0]; }", "vetor inteiro de 4"));
    CHECK(refuses("int main(void) { int a[3] = {1}; int (*p)[] = &a; return (*p)[0]; }", "precisa do tamanho"));
    CHECK(refuses("int main(void) { int a[3], b[3] = {1}; int (*p)[3] = &a; *p = b; return a[0]; }", "expressão sem efeito"));
    CHECK(refuses("int main(void) { int m[2][3] = {{1}}; int *p = m; return *p; }", "feita de linhas"));
    CHECK(refuses("int f(int m[][3]) { int q[3] = {9}; return (*m = q)[0]; }\nint main(void) { int m[2][3] = {{1}}; return f(m); }", "podem mudar de valor"));
    CHECK(faults("int main(void) {\n int a[3] = {1}; int (*p)[3] = &a;\n return (*p)[3]; }", FAULT_OUT_OF_BOUNDS, 3, "'a' tem 3"));
    CHECK(faults("int main(void) {\n int a[3] = {1}; int (*p)[3] = &a;\n return p[1][0]; }", FAULT_OUT_OF_BOUNDS, 3, "'a' tem 3"));
    CHECK(faults("int main(void) {\n int (*p)[3] = NULL;\n return (*p)[0]; }", FAULT_NULL, 3, "NULL"));
    CHECK(prints("int main(void) { char s[] = \"a\\0b\"; printf(\"%zu %zu %d %c\", sizeof s, strlen(s), s[1], s[2]); return 0; }", "4 1 0 b"));
    CHECK(refuses("int main(void) { char s[] = \"a\\400\"; return s[0]; }", "em octal"));
    CHECK(refuses("int main(void) { char s[] = \"a\\q\"; return s[0]; }", "escape desconhecida"));
    CHECK(!warns("int main(void) { char s[3] = \"a\\0b\"; return s[2]; }", "sem o \\0"));
}

static void test_texts(void)
{
    /* the classic: no room for the \0 */
    CHECK(faults("int main(void) {\n char s[4] = {'r', 'a', 't', 'o'};\n return strlen(s); }", FAULT_OUT_OF_BOUNDS, 3, "'s' tem 4"));
    CHECK(faults("int main(void) {\n char s[4];\n strcpy(s, \"rato\");\n return 0; }", FAULT_OUT_OF_BOUNDS, 3, "'s' tem 4"));
    CHECK(refuses("int main(void) { char s[3] = \"rato\"; return 0; }", "precisa de 5"));
    /* C lets only the \0 out: the letters fit, and it is no text */
    CHECK(warns("int main(void) { char s[4] = \"rato\"; return s[3]; }", "sem o \\0"));
    CHECK(!warns("int main(void) { char s[5] = \"rato\"; return s[4]; }", "sem o \\0"));
    CHECK(faults("int main(void) {\n char s[4] = \"rato\";\n return strlen(s); }", FAULT_OUT_OF_BOUNDS, 3, "'s' tem 4"));
    CHECK(faults("int main(void) {\n char *s = \"rato\";\n s[0] = 'R';\n return 0; }", FAULT_READ_ONLY, 3, "não pode ser mudado"));
    CHECK(faults("int main(void) {\n char *s = malloc(4);\n strcpy(s, \"rato\");\n return 0; }", FAULT_OUT_OF_BOUNDS, 3, "linha 2 tem 4"));
    CHECK(faults("int main(void) {\n char s[8];\n s[0] = 'a';\n return strlen(s); }", FAULT_UNWRITTEN, 4, "'s[1]'"));
    CHECK(faults("int main(void) {\n char *s = NULL;\n printf(\"%s\", s);\n return 0; }", FAULT_NULL, 3, "NULL"));
    CHECK(warns("int main(void) { char s[] = \"a\"; if (s == \"a\") { return 1; } return 0; }", "strcmp"));
    CHECK(refuses("int main(void) { char c = \"a\"; return c; }", "recebeu 'char *'"));
    CHECK(refuses("int main(void) { char c = 'ab'; return c; }", "aspas duplas"));
    CHECK(refuses("int main(void) { char c = 'ã'; return c; }", "mais de um"));
    CHECK(refuses("int main(void) { int n = 1; printf(\"%s\", n); return 0; }", "%s mostra um texto"));
    CHECK(prints("int main(void){double x=1.5;float y=.25f;printf(\"%.2f %d %d %d\",x+y,(int)x,sizeof x,sizeof y);return 0;}", "1.75 1 8 4"));
    CHECK(prints("int main(void){double v[2]={1,2};double *p=v;p[1]+=0.5;printf(\"%.1f %.1f\",*p,p[1]);return 0;}", "1.0 2.5"));
    CHECK(prints("int main(void){double a=0.25; if(a){a*=2;} printf(\"%d %d\",a<1,(_Bool)a);return 0;}", "1 1"));
    CHECK(refuses("int main(void){return 3.25 % 2;}","operação inválida"));
    CHECK(refuses("int main(void){int a[3];return a[1.5];}","precisa de int"));
    CHECK(refuses("int main(void){return 1e999;}","intervalo"));
    /* a char moves a pointer by one byte, an int by four */
    CHECK(prints("int main(void) { char s[3] = \"ab\"; int v[2] = {1, 2}; printf(\"%d %d\", (char *)&s[1] - s, &v[1] - v); return 0; }", "1 1"));
    CHECK(prints("int main(void) { int x = 258; char *p = (char *)&x; printf(\"%d %d\", p[0], p[1]); return 0; }", "2 1"));
    /* a program may have its own strlen */
    CHECK(prints("int strlen(char *s) { return 9; }\nint main(void) { printf(\"%d\", strlen(\"a\")); return 0; }", "9"));
    CHECK(prints("int main(void) { printf(\"%d %d\", strncmp(\"abc\", \"abd\", -1) < 0, strncmp(\"abc\", \"abc\", -1) == 0); return 0; }", "1 1"));
}

static void test_structs(void)
{
    CHECK(refuses("struct P { int x; };\nint main(void) { struct P p; p.y = 1; return 0; }", "não tem um campo 'y'"));
    CHECK(refuses("struct P { int x; };\nint main(void) { struct P p; p->x = 1; return 0; }", "use '.'"));
    CHECK(refuses("struct P { int x; };\nint f(struct P *p) { return p.x; }\nint main(void) { return 0; }", "use '->'"));
    CHECK(prints("struct P { int x; int y; }; int f(struct P p, int d){p.x+=d;return p.x+p.y;}"
                 "int main(void){struct P p={1,2};printf(\"%d %d\",f(p,4),p.x);return 0;}", "7 1"));
    /* records come back by value, each call in its own place */
    CHECK(prints("struct P { int x; int y; }; struct P make(int a, int b) { struct P p = {a, b}; return p; }"
                 "int main(void) { struct P q = make(1, 2); printf(\"%d %d\", q.x, q.y); return 0; }", "1 2"));
    CHECK(prints("struct P { int x; }; struct P a(int x) { struct P p = {x}; return p; } struct P b(int y) { struct P p = {y}; return p; }"
                 "int sum(struct P p, struct P q) { return p.x + q.x; }"
                 "int main(void) { printf(\"%d\", sum(a(1), b(2))); return 0; }", "3"));
    CHECK(prints("struct P { int x; int y; }; struct P make(void) { struct P p = {4, 5}; return p; }"
                 "int main(void) { printf(\"%d\", make().y); return 0; }", "5"));
    CHECK(prints("struct P { int n; }; struct P down(int n) { struct P p = {n}; if (n > 0) { struct P q = down(n - 1); p.n += q.n; } return p; }"
                 "int main(void) { printf(\"%d\", down(3).n); return 0; }", "6"));
    CHECK(prints("union U { int n; char c; }; union U make(void) { union U u; u.n = 66; return u; }"
                 "int main(void) { printf(\"%d %c\", make().n, make().c); return 0; }", "66 B"));
    CHECK(refuses("struct P { int x; }; struct P f(void) { return; } int main(void) { return 0; }", "com valor"));
    CHECK(refuses("struct A{int a;}; struct B{int b;}; int f(struct A a){return a.a;}"
                  "int main(void){struct B b={2};return f(b);}", "incompat"));
    CHECK(refuses("struct P { int x; };\nint main(void) { struct P p = {1}; return p; }", "tipos incompatíveis"));
    CHECK(refuses("struct P { int x; };\nint main(void) { struct P p = {1}; if (p) { return 1; } return 0; }", "precisa de um valor"));
    CHECK(refuses("int main(void) { struct Q q; return 0; }", "ainda não tem campos"));
    CHECK(refuses("struct P { int x; };\nint main(void) { struct P p = {1, 2}; return p.x; }", "valores a mais"));
    CHECK(faults("struct P { int x; int y; };\nint main(void) {\n struct P p;\n p.x = 1;\n return p.y; }", FAULT_UNWRITTEN, 5, "'p.y'"));
    CHECK(faults("struct P { int x; int y; };\nint main(void) {\n struct P *p = malloc(4);\n p->x = 1;\n return 0; }", FAULT_OUT_OF_BOUNDS, 4, "sizeof"));
    CHECK(faults("struct P { int x; };\nint main(void) {\n struct P *p = NULL;\n return p->x; }", FAULT_NULL, 4, "NULL"));
    CHECK(prints("union U { int x; char c[4]; }; int main(void) { union U u = {0}; u.x = 258; printf(\"%d %d\", u.c[0], u.c[1]); return 0; }", "2 1"));
    CHECK(prints("union U { int x; char c[4]; }; int main(void) { union U u = {0}; u.c[0] = 3; printf(\"%d\", u.x); return 0; }", "3"));
    CHECK(faults("union U { int x; char c[4]; };\nint main(void) {\n union U u;\n u.c[0] = 1;\n return u.x; }", FAULT_UNWRITTEN, 5, "'u.x'"));
    CHECK(refuses("union U { int a; }; int main(void) { union U u; u->a = 2; }", "use '.'"));
    /* inside the struct, but past the field's own array */
    CHECK(faults("struct P { int v[2]; int x; };\nint main(void) {\n struct P p = {{1, 2}, 3};\n int i = 2;\n return p.v[i]; }", FAULT_OUT_OF_BOUNDS, 5, "'p.v' tem 2"));
    CHECK(refuses("enum { A, B, A };\nint main(void) { return 0; }", "redeclaração de 'A'"));
}

/* The error names the exact field or element, as the program writes it. */
static bool places(const char *body, VmFault fault, const char *place, const char *says)
{
    char src[900];
    snprintf(src, sizeof src,
             "typedef struct { int x, y; } V;\n"
             "typedef struct { V pos; char nome[4]; double peso; int m[2][3]; union { int n; char c[4]; float f; } u; V rota[2]; } R;\n"
             "V meia(void) { V v; v.x = 1; return v; }\n"
             "int ler_em(int m[][3], int y, int x) { return m[y][x]; }\n"
             "int main(void) { int i = 2; i++; i--;\n%s\nreturn 0; }", body);
    vm_run(src, &r);
    bool ok = !r.ok && r.diag.fault == fault && strcmp(r.diag.place, place) == 0 && strstr(r.diag.msg, says) != NULL;
    if (!ok) {
        fprintf(stderr, "  %s\n  got ok=%d fault=%d '%s': %s\n", body, r.ok, r.diag.fault, r.diag.place, r.diag.msg);
    }
    return ok;
}

static void test_places(void)
{
    static const struct { const char *body, *place; } unwritten[] = {
        {"R r; r.pos.x = 1; return r.pos.y;", "r.pos.y"},
        {"R r; return r.m[1][i];", "r.m[1][2]"},
        {"R r; r.nome[0] = 'a'; return strlen(r.nome);", "r.nome[1]"},
        {"R v[3]; double d = v[1].peso; return d;", "v[1].peso"},
        {"R v[2]; return v[1].rota[1].y;", "v[1].rota[1].y"},
        /* the member of a union that was asked for */
        {"R r; return r.u.n;", "r.u.n"},
        {"R r; return r.u.c[2];", "r.u.c[2]"},
        {"R r; float f = r.u.f; return f;", "r.u.f"},
        {"int m[2][3]; m[0][0] = 1; return m[1][2];", "m[1][2]"},
        {"int m[2][3]; return ler_em(m, 1, 1);", "m[1][1]"},
        {"double d[2]; d[0] = 1; return d[1];", "d[1]"},
        {"V v; int *p = &v.y; return *p;", "v.y"},
        {"return meia().y;", "meia().y"},
        /* a block has no name: the struct used in it says the rest */
        {"R *p = malloc(sizeof(R)); return p->pos.y;", "->pos.y"},
        {"R *p = malloc(3 * sizeof(R)); return p[2].m[1][0];", "[2].m[1][0]"},
        {"R *p = malloc(3 * sizeof(R)); V *q = &p[1].rota[1]; return q->y;", "[1].rota[1].y"},
    };
    for (size_t k = 0; k < sizeof unwritten / sizeof unwritten[0]; k++) {
        CHECK(places(unwritten[k].body, FAULT_UNWRITTEN, unwritten[k].place, unwritten[k].place));
    }
    CHECK(places("double *p = malloc(16); p[0] = 1; return p[1];", FAULT_UNWRITTEN, "", "o elemento 1 do bloco"));
    CHECK(places("struct { char a; int b; } z; z.a = 1; char *c = (char *)&z; return c[2];", FAULT_UNWRITTEN, "", "o byte 2 de 'z'"));

    CHECK(places("R r; return r.m[i][0];", FAULT_OUT_OF_BOUNDS, "r.m[2]", "'r.m' tem 2"));
    CHECK(places("R r; return r.m[1][i + 1];", FAULT_OUT_OF_BOUNDS, "r.m[1][3]", "'r.m[1]' tem 3"));
    CHECK(places("R r; r.nome[i * 2] = 0;", FAULT_OUT_OF_BOUNDS, "r.nome[4]", "'r.nome' tem 4"));
    CHECK(places("R *p = malloc(sizeof(R)); p->rota[i].x = 1;", FAULT_OUT_OF_BOUNDS, "->rota[2]", "'->rota' do bloco da linha 6 tem 2"));
    /* the row that does not exist, whatever the column */
    CHECK(places("int m[2][3] = {{0}}; return m[i][0];", FAULT_OUT_OF_BOUNDS, "m[2]", "'m' tem 2"));
    CHECK(places("int m[2][3] = {{0}}; m[i][2] = 1;", FAULT_OUT_OF_BOUNDS, "m[2]", "'m' tem 2"));
    CHECK(places("int m[2][3] = {{0}}; return ler_em(m, 2, 1);", FAULT_OUT_OF_BOUNDS, "m[2]", "'m' tem 2"));
    CHECK(places("V m[2][3]; m[i][1].x = 1;", FAULT_OUT_OF_BOUNDS, "m[2]", "'m' tem 2"));
    CHECK(places("int m[3][3] = {{0}}; return m[1][i + 1];", FAULT_OUT_OF_BOUNDS, "m[1][3]", "'m[1]' tem 3"));
    CHECK(places("V v; strcpy((char *)&v, \"0123456789\");", FAULT_OUT_OF_BOUNDS, "", "'v' ocupa 8"));
    CHECK(prints("int main(void) { int m[2][3] = {{0}}; int n = 0; int *end = &m[2][0];"
                 "for (int *p = m[0]; p != end; p++) { n++; } printf(\"%d\", n); return 0; }", "6"));

    CHECK(places("R *p = NULL; return p->rota[1].y;", FAULT_NULL, "", "campo 'rota' pelo endereço NULL"));
    CHECK(places("R *p = malloc(sizeof(R)); free(p); p->peso = 1;", FAULT_FREED, "", "campo 'peso'"));
}

/* What a correct goto does is in tests/c/goto.c. */
static void test_goto(void)
{
    CHECK(refuses("int main(void) { goto fim; return 0; }", "goto para 'fim'"));
    CHECK(refuses("int f(void) { fim: return 1; }\nint main(void) { goto fim; }", "goto para 'fim'"));
    CHECK(refuses("int main(void) { a: ; a: ; goto a; }", "já existe na linha 1"));
    CHECK(refuses("int main(void) { goto a; a: }", "precisa de uma instrução"));
    CHECK(refuses("int main(void) { goto a; a: int x = 1; return x; }", "precisa de uma instrução"));
    CHECK(refuses("int main(void) { goto 3; }", "nome de um rótulo"));
    CHECK(warns("int main(void) { a: return 0; }", "não é usado por nenhum goto"));
    /* a misspelled default is a label to C */
    CHECK(warns("int main(void) { switch (3) { case 1: return 1; defalt: return 2; } return 0; }", "'defalt'"));
    CHECK(warns("int main(void) { goto a; int x = 3; a: return x; }", "declaração de 'x'"));
    CHECK(warns("int main(void) { goto a; for (int i = 4; i < 5; i++) { a: ; } return 0; }", "declaração de 'i'"));
    CHECK(!warns("int main(void) { int x = 3; a: if (x < 5) { int y = 1; x += y; goto a; } return x; }", "declaração de"));
    CHECK(!warns("int main(void) { { int y = 1; if (y) { goto a; } } a: return 0; }", "declaração de"));
    CHECK(faults("int main(void) {\n goto a;\n int v[2] = {1, 2};\n a: return v[1]; }", FAULT_UNWRITTEN, 4, "'v[1]'"));
    vm_run("int main(void) { a: goto a; }", &r);
    CHECK(!r.ok && r.diag.kind == VM_ERR_STEPS);
    /* going back, a variable declared further on is not shown twice */
    vm_run("int main(void) { int n = 0; a: n++; int k = n; if (k < 30) { goto a; } return k; }", &r);
    CHECK(r.ok && r.exit_code == 30 && r.last.object_count == 0);
    bool twice = false;
    for (int i = 0; i < r.trace_count; i++) {
        twice = twice || r.trace[i].object_count > 2;
    }
    CHECK(!twice);
}

static void test_globals(void)
{
    CHECK(prints("int n;\nvoid mais(void) { n++; }\nint main(void) { mais(); mais(); printf(\"%d\", n); return 0; }", "2"));
    CHECK(refuses("int f(void) { return 1; }\nint n = f();\nint main(void) { return n; }", "começa com uma constante"));
    CHECK(refuses("int n;\nint main(void) { const int k = 2; k = 3; return k; }", "é const"));
    CHECK(refuses("const int k = 2;\nint main(void) { k++; return k; }", "é const"));
    CHECK(faults("int m[2][3];\nint main(void) {\n int j = 3;\n return m[0][j]; }", FAULT_OUT_OF_BOUNDS, 4, "'m[0]' tem 3"));
    CHECK(faults("int v[2];\nint main(void) {\n return v[2]; }", FAULT_OUT_OF_BOUNDS, 3, "'v' tem 2"));
    CHECK(refuses("int m[2][3];\nint main(void) { m[0] = 1; return 0; }", "expressão sem efeito"));
    CHECK(refuses("int f(int m[][4]) { return m[0][0]; }\nint m[2][3];\nint main(void) { return f(m); }", "linhas de 4"));
    CHECK(refuses("int main(void) { case 1: return 0; }", "dentro de um switch"));
    CHECK(refuses("int main(void) { switch (1) { case 1: case 1: return 0; } return 0; }", "já existe"));
    CHECK(faults("int main(void) {\n int n = 40;\n return 1 << n; }", FAULT_NONE, 3, "32 bits"));
    /* each run starts over */
    VmFile file = {"a.c", "int n = 5;\nint f(void) { return n++; }"};
    int p = vm_compile(&file, 1, NULL, &r);
    vm_call(p, "f", NULL, 0, 0, &r);
    vm_call(p, "f", NULL, 0, 0, &r);
    CHECK(r.ok && r.exit_code == 5);
}

static bool builds(const VmFile *files, int count, const char *says)
{
    int p = vm_compile(files, count, NULL, &r);
    if (says == NULL) {
        vm_call(p, "main", NULL, 0, 0, &r);
    }
    bool ok = says == NULL ? r.ok : !r.ok && strstr(r.diag.msg, says) != NULL;
    if (!ok) {
        fprintf(stderr, "  got ok=%d %s:%d: %s\n", r.ok, r.diag.file, r.diag.line, r.diag.msg);
    }
    return ok;
}

static void test_files(void)
{
    static const char header[] = "#ifndef RATO_H\n#define RATO_H\n#define VIDA 5\ntypedef struct { int hp; } Rato;\n"
                                 "extern int total;\nvoid cria(Rato *r);\n#endif\n";
    VmFile files[] = {
        {"rato.h", header},
        {"rato.c", "#include \"rato.h\"\nint total;\nstatic int dobro(int n) { return 2 * n; }\n"
                   "void cria(Rato *r) { r->hp = dobro(VIDA); total++; }\n"},
        {"main.c", "#include \"rato.h\"\n#include \"rato.h\"\nstatic int dobro(int n) { return n + n; }\n"
                   "int main(void) { Rato r; cria(&r); printf(\"%d %d %d\", r.hp, total, dobro(1)); return 0; }\n"},
    };
    CHECK(builds(files, 3, NULL) && strcmp(r.output, "10 1 2") == 0);
    files[1].text = "#include \"rato.h\"\nvoid cria(Rato *r) { r->hp = 1; }\n";
    CHECK(builds(files, 3, "referência indefinida para 'total'"));
    files[0].text = "#pragma once\ntypedef struct { int hp; } Rato;\nint total;\nvoid cria(Rato *r);\n";
    CHECK(builds(files, 3, "use extern"));
    files[0].text = "typedef struct { int hp; } Rato;\nextern int total;\nvoid cria(Rato *r);\n";
    CHECK(builds(files, 3, "já foi definida"));
    CHECK(prints("int f(int x){return x+1;} int g(int x){return x*2;}"
                 "int main(void){int (*p)(int)=f; printf(\"%d\",p(3)); p=&g; printf(\"%d\",p(3));return 0;}", "46"));
    /* the same pointer outside a function, kept between calls */
    CHECK(prints("int f(int x){return x+1;} int g(int x){return x*2;} int (*p)(int) = f;"
                 "int main(void){printf(\"%d\",p(3)); p=&g; printf(\"%d\",p(3));return 0;}", "46"));
    CHECK(prints("int f(int x){return x+1;} int (*a)(int) = f; int (*b)(int) = f;"
                 "int main(void){b=a; printf(\"%d\",b(3)); return 0;}", "4"));
    CHECK(prints("struct P{int x;}; int get(struct P p){return p.x;} int (*op)(struct P) = get;"
                 "int main(void){struct P p={7}; printf(\"%d\",op(p)); return 0;}", "7"));
    CHECK(refuses("int f(int n){return n;} int main(void){int (*p)(void)=f;return 0;}", "assinatura"));
    CHECK(prints("int main(void){int (*p)(int)=0; if (!p) printf(\"NULL\"); return 0;}", "NULL"));
    CHECK(refuses("int f(int n){return n;} int main(void){int (*p)(int)=f; p=3;return 0;}", "função do projeto"));
    CHECK(refuses("int f(int n){return n;} int main(void){int (*p)(int)=f;return p+1;}", "ponteiro"));
    CHECK(prints("#define DOBRO(x) ((x) * 2)\nint main(void) { printf(\"%d\", DOBRO(DOBRO(1+2))); return 0; }", "12"));
    CHECK(prints("#define STR(x) #x\nint main(void) { printf(\"%s\", STR(1 + 2)); return 0; }", "1 + 2"));
    CHECK(prints("#define CAT(a, b) a##b\nint main(void) { int xy = 7; printf(\"%d\", CAT(x, y)); return 0; }", "7"));
    CHECK(prints("#define GLUE(a, b, c) a##b##c\nint main(void) { printf(\"%d\", GLUE(1, 2, 3)); return 0; }", "123"));
    CHECK(prints("#define V(n) v##n\nint main(void) { int v2 = 5; printf(\"%d\", V(2)); return 0; }", "5"));
    CHECK(prints("#define CAT(a, b) a##b\nint main(void) { printf(\"%d\", CAT(, 4)); return 0; }", "4"));
    CHECK(prints("#define F(x) ((x)+1)\n#define A F\nint main(void) { printf(\"%d\", A /* gap */ (4)); return 0; }", "5"));
    CHECK(prints("#define PAIR 2,3\n#define ADD(a,b) ((a)+(b))\n#define WRAP(x) ADD(x)\n"
                 "int main(void) { printf(\"%d\", WRAP(PAIR)); return 0; }", "5"));
    CHECK(refuses("#define A\n#define B A A A A A A A A A A\n#define C B B B B B B B B B B\n"
                  "#define D C C C C C C C C C C\n#define E D D D D D D D D D D\n"
                  "E E E E E E E\nint main(void) { return 0; }", "expansões de macro demais"));
    CHECK(prints("#define SUB(x) 1-x\nint main(void) { printf(\"%d\", SUB(-2)); return 0; }", "3"));
    CHECK(prints("#define TAG(x) printf(\"x,%d\", x)\nint main(void) { TAG(3); return 0; }", "x,3"));
    CHECK(prints("#define F(x) x\n#undef F\n#define F 8\nint main(void) { printf(\"%d\", F); return 0; }", "8"));
    CHECK(refuses("#define DOBRO(x) x\nint main(void) { return DOBRO(1,2); }", "espera 1 argumento"));
    CHECK(refuses("#define F(x,x) x\nint main(void) { return 0; }", "repetido"));
    CHECK(refuses("#define F(x) x\nint main(void) { return F(2; }", "falta ')'"));
    CHECK(refuses("#define F(x) # 1\nint main(void) { return F(0); }", "precisa de um parâmetro"));
    CHECK(refuses("#define F(a,b,c,d,e,f,g) 0\nint main(void) { return 0; }", "até 6 nomes"));
    CHECK(refuses("#ifdef A\nint main(void) { return 0; }", "sem o #endif"));
    CHECK(prints("#define N 3\n#ifdef N\n#define M (N + 1)\n#else\n#define M 0\n#endif\nint main(void) { int v[M] = {N}; printf(\"%d %d\", v[0], M * 2); return 0; }", "3 8"));
    /* an error inside a macro points where it is used */
    vm_run("#define X (1 / 0)\nint main(void) {\n return X; }", &r);
    CHECK(!r.ok && r.diag.line == 3);
    CHECK(prints("#define A A\nint main(void) { int A = 2; printf(\"%d\", A); return 0; }", "2"));
}

void test_vm_types(void)
{
    test_sizes();
    test_initializers();
    test_whole_arrays();
    test_texts();
    CHECK(prints("int f(int a){return a*2;} int apply(int (*op)(int),int v){return op(v);}"
                 "int twice(int (*op)(int),int v){return apply(op,apply(op,v));}"
                 "int main(void){int (*p)(int)=f;printf(\"%d %d\",twice(p,3),apply(&f,1));return 0;}", "12 2"));
    CHECK(refuses("int f(int (*p)(int)){return p(3);} int main(void){return f(1);}", "função do projeto"));
    CHECK(refuses("int g(void){return 1;} int f(int (*p)(int)){return p(3);}"
                  "int main(void){return f(g);}", "assinatura"));
    CHECK(prints("int main(void){short a[3]={1,-2,3}; unsigned short b=65535; a[1]++;"
                 "printf(\"%d %d %d %hd %hu %lu\",sizeof a,sizeof(long),_Alignof(short),a[1],b,4UL);return 0;}", "6 4 2 -1 65535 4"));
    CHECK(prints("#define SAY(...) printf(__VA_ARGS__)\nint main(void){ SAY(\"%d %d\",1,2);return 0;}", "1 2"));
    CHECK(refuses("int main(void){long long n=3;return n;}","esperado"));
    test_structs();
    test_places();
    test_goto();
    test_globals();
    test_files();
}
