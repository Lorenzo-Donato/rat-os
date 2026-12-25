#include "test.h"

#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "core/farm.h"
#include "core/mission.h"
#include "progress/brain.h"
#include "term/font.h"
#include "term/utf8.h"
#include "trials.h"

#define PATH_TEST(priority) MAIN("int w[9], d[9], done[9]={0}; for(int i=0;i<9;i++){ w[i]=ler(); d[i]=99; } d[0]=0;" \
    "while(!done[8]) { int u=-1, best=999; for(int i=0;i<9;i++){ int p=" priority "; " \
    "if(!done[i] && d[i]<99 && p<best){ best=p; u=i; }} done[u]=1;" \
    "for(int j=0;j<9;j++){ int x=u%3-j%3,y=u/3-j/3; if(x*x+y*y==1 && d[u]+w[j]<d[j]) d[j]=d[u]+w[j]; }}" \
    "printf(\"Custo: %d\\n\",d[8]);")

#define PARTS "#include <threads.h>\ntypedef struct { int *v; int de; int ate; int s; } P;\n" \
    "int soma(void *arg) { P *p = arg; for (int i = p->de; i < p->ate; i++) { p->s += p->v[i]; } return 0; }\n"
#define SAFE(body) "#include <threads.h>\nint vezes, cofre; mtx_t m;\nint guarda(void *arg) { int *v = arg; " body " return 0; }\n" \
    MAIN("vezes = ler(); int a = ler(), b = ler(); thrd_t s, t; mtx_init(&m, mtx_plain); thrd_create(&s, guarda, &a); thrd_create(&t, guarda, &b);" \
         "thrd_join(s, NULL); thrd_join(t, NULL); mtx_destroy(&m); printf(\"Cofre: %d\\n\", cofre);")

static const Trial trials[] = {
    {"racao",
     {MAIN("int a = ler(); int b = ler(); int c = ler(); int t = a + b + c; printf(\"Total: %d\\nMedia: %d\\n\", t, t / 3);"),
      MAIN("int t = 0; for (int i = 0; i < 3; i++) { t += ler(); } printf(\"Total: %d\\n\", t); printf(\"Media: %d\\n\", t / 3);")},
     /* dividing each one first loses the remainders */
     MAIN("int a = ler(); int b = ler(); int c = ler(); printf(\"Total: %d\\nMedia: %d\\n\", a + b + c, a / 3 + b / 3 + c / 3);"),
     "1, 1, 2"},
    {"porta",
     {MAIN("int t = ler(); if (t > 70) { printf(\"ventilar\\n\"); } else if (t < 10) { printf(\"aquecer\\n\"); } else { printf(\"ok\\n\"); }"),
      MAIN("int t = ler(); if (t >= 10 && t <= 70) { printf(\"ok\\n\"); return 0; } if (t < 10) printf(\"aquecer\\n\"); else printf(\"ventilar\\n\");")},
     MAIN("int t = ler(); if (t >= 70) { printf(\"ventilar\\n\"); } else if (t < 10) { printf(\"aquecer\\n\"); } else { printf(\"ok\\n\"); }"),
     "70"},
    {"ronda",
     {MAIN("int n = ler(); int s = 0; for (int i = 0; i < n; i++) { s += ler(); } printf(\"Soma: %d\\n\", s);"),
      MAIN("int n = ler(); int s = 0; while (n > 0) { s = s + ler(); n--; } printf(\"Soma: %d\\n\", s);")},
     MAIN("int n = ler(); int s = ler(); for (int i = 1; i < n; i++) { s += ler(); } printf(\"Soma: %d\\n\", s);"),
     "não há mais leituras"},
    {"alarme",
     {MAIN("int c = 0; int x = ler(); while (x != -1) { if (x > 100) { c++; } x = ler(); } printf(\"Alarmes: %d\\n\", c);"),
      MAIN("int c = 0; for (int x = ler(); x >= 0; x = ler()) { c += x > 100; } printf(\"Alarmes: %d\\n\", c);")},
     MAIN("int c = 0; int x = ler(); while (x != -1) { if (x >= 100) { c++; } x = ler(); } printf(\"Alarmes: %d\\n\", c);"),
     "120, 40, 101, 100, -1"},
    {"maior",
     {MAIN("int n = ler(); int m = ler(); for (int i = 1; i < n; i++) { int x = ler(); if (x > m) { m = x; } } printf(\"Maior: %d\\n\", m);"),
      MAIN(READ "int k = 0; for (int i = 1; i < n; i++) { if (v[i] > v[k]) { k = i; } } printf(\"Maior: %d\\n\", v[k]);")},
     MAIN("int n = ler(); int m = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x > m) { m = x; } } printf(\"Maior: %d\\n\", m);"),
     "2, -7, -3"},
    {"limita",
     {"int limita(int v, int a, int b) { if (v < a) { return a; } if (v > b) { return b; } return v; }",
      "int menor(int a, int b) { if (a < b) { return a; } return b; }\nint limita(int v, int a, int b) { int x = menor(v, b); if (x < a) { x = a; } return x; }"},
     "int limita(int v, int a, int b) { if (v > b) { return b; } return v; }",
     "limita(-3, 0, 10)"},
    {"salas",
     {"#include \"sensores.h\"\n" MAIN("int n = quantas_salas(); int q = 0; for (int i = 0; i < n; i++) { if (temperatura() > 30) { q++; } } printf(\"Salas quentes: %d de %d\\n\", q, n);"),
      "#include \"sensores.h\"\nint conta(int n) { if (n == 0) { return 0; } int q = temperatura() > 30; return q + conta(n - 1); }\n" MAIN("int n = quantas_salas(); int q = conta(n); printf(\"Salas quentes: %d de %d\\n\", q, n);")},
     "#include \"sensores.h\"\n" MAIN("int n = quantas_salas(); int q = 0; for (int i = 0; i < n; i++) { if (temperatura() >= 30) { q++; } } printf(\"Salas quentes: %d de %d\\n\", q, n);"),
     "3, 20, 31, 30"},
    {"mdc",
     {"int mdc(int a, int b) { if (b == 0) { return a; } return mdc(b, a % b); }",
      "int mdc(int a, int b) { while (b != 0) { int r = a % b; a = b; b = r; } return a; }"},
     "int mdc(int a, int b) { int d = a; while (a % d != 0 || b % d != 0) { d--; } if (b == 0) { return 1; } return d; }",
     "mdc(9, 0)"},
    {"inverter",
     {MAIN(READ "for (int i = n - 1; i >= 0; i--) { printf(\"%d \", v[i]); } printf(\"\\n\");"),
      MAIN(READ "for (int i = 0; i < n / 2; i++) { int t = v[i]; v[i] = v[n - 1 - i]; v[n - 1 - i] = t; }" SHOW)},
     MAIN("int n = ler(); int v[10]; for (int i = 0; i < n; i++) { v[i] = ler(); } for (int i = n - 1; i >= 0; i--) { printf(\"%d \", v[i]); } printf(\"\\n\");"),
     "'v' tem 10 elemento(s)"},
    {"ordenar",
     {MAIN(READ "for (int k = 0; k < n; k++) { for (int i = 0; i < n - 1; i++) { if (v[i] > v[i + 1]) { int t = v[i]; v[i] = v[i + 1]; v[i + 1] = t; } } }" SHOW),
      MAIN(READ "for (int i = 1; i < n; i++) { int x = v[i]; int k = i; while (k > 0 && v[k - 1] > x) { v[k] = v[k - 1]; k--; } v[k] = x; }" SHOW)},
     MAIN(READ "for (int i = 0; i < n - 1; i++) { if (v[i] > v[i + 1]) { int t = v[i]; v[i] = v[i + 1]; v[i + 1] = t; } }" SHOW),
     "1 3 2 4"},
    {"troca",
     {"void troca(int *a, int *b) { int t = *a; *a = *b; *b = t; }",
      "void troca(int *a, int *b) { *a = *a + *b; *b = *a - *b; *a = *a - *b; }"},
     "void troca(int *a, int *b) { *a = *b; *b = *a; }",
     "troca(1, 2)"},
    {"extremos",
     {"void extremos(int *v, int n, int *a, int *b) { *a = v[0]; *b = v[0]; for (int i = 1; i < n; i++) { if (v[i] < *a) { *a = v[i]; } if (v[i] > *b) { *b = v[i]; } } }",
      "void extremos(int *v, int n, int *a, int *b) { int *p = v; int *fim = v + n; *a = *p; *b = *p; while (p != fim) { if (*p < *a) *a = *p; if (*p > *b) *b = *p; p++; } }"},
     "void extremos(int *v, int n, int *a, int *b) { *a = 0; *b = 0; for (int i = 0; i < n; i++) { if (v[i] < *a) { *a = v[i]; } if (v[i] > *b) { *b = v[i]; } } }",
     "menor=2 maior=9"},
    {"duplica",
     {"#include <stdlib.h>\nint *duplica(int *v, int n) { int *c = malloc(n * sizeof(int)); for (int i = 0; i < n; i++) { c[i] = v[i]; } return c; }",
      "#include <stdlib.h>\nint *duplica(int *v, int n) { int *c = calloc(n, sizeof *v); int *p = c; while (n > 0) { *p = *v; p++; v++; n--; } return c; }"},
     "int *duplica(int *v, int n) { return v; }",
     "duplica(3, 1, 2, 3)"},
    {"filtro",
     {MAIN("int n = ler(); int *p = malloc(n * sizeof(int)); int q = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x % 2 == 0) { p[q] = x; q++; } } for (int i = q - 1; i >= 0; i--) { printf(\"%d \", p[i]); } printf(\"\\n\"); free(p);"),
      MAIN("int n = ler(); int *p = malloc(sizeof(int) * n); for (int i = 0; i < n; i++) { p[i] = ler(); } for (int i = n - 1; i >= 0; i--) { if (p[i] % 2 == 0) { printf(\"%d \", p[i]); } } printf(\"\\n\"); free(p);")},
     MAIN("int n = ler(); int *p = malloc(n * sizeof(int)); int q = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x % 2 == 0) { p[q] = x; q++; } } for (int i = q - 1; i >= 0; i--) { printf(\"%d \", p[i]); } printf(\"\\n\");"),
     "vazamento"},
    {"apelido",
     {"#include <string.h>\n" MAIN("char a[12]; char b[12]; int n = ler(); for (int i = 0; i < n; i++) { a[i] = (char)ler(); } a[n] = 0; n = ler(); for (int i = 0; i < n; i++) { b[i] = (char)ler(); } b[n] = 0; int r = strcmp(a, b); printf(\"%d\\n\", r < 0 ? 1 : r > 0 ? 2 : 0);"),
      MAIN("char a[12]; char b[12]; int n = ler(); for (int i = 0; i < n; i++) { a[i] = (char)ler(); } a[n] = 0; n = ler(); for (int i = 0; i < n; i++) { b[i] = (char)ler(); } b[n] = 0; int i = 0; while (a[i] == b[i] && a[i] != 0) { i++; } printf(\"%d\\n\", a[i] == b[i] ? 0 : a[i] < b[i] ? 1 : 2);")},
     "#include <string.h>\n" MAIN("char a[12]; char b[12]; int n = ler(); for (int i = 0; i < n; i++) { a[i] = (char)ler(); } a[n] = 0; n = ler(); for (int i = 0; i < n; i++) { b[i] = (char)ler(); } b[n] = 0; printf(\"%d\\n\", strcmp(a, b) < 0 ? 1 : 2);"),
     "3, 114, 97, 116, 3, 114, 97, 116"},
    {"ficha",
     {"#include <stdio.h>\nstruct Rato { int vida; int fome; };\nvoid cura(struct Rato *r, int q) { r->vida += q; if (r->fome > 0) { r->fome--; } }\nint main(void) { struct Rato r = {ler(), ler()}; int n = ler(); for (int i = 0; i < n; i++) { cura(&r, ler()); } printf(\"Vida: %d Fome: %d\\n\", r.vida, r.fome); return 0; }",
      "#include <stdio.h>\nstruct Rato { int vida; int fome; };\nint main(void) { struct Rato r = {ler(), ler()}; int n = ler(); for (int i = 0; i < n; i++) { int q = ler(); r.vida += q; if (r.fome > 0) { r.fome--; } } printf(\"Vida: %d Fome: %d\\n\", r.vida, r.fome); return 0; }"},
     "#include <stdio.h>\nstruct Rato { int vida; int fome; };\nvoid cura(struct Rato *r, int q) { struct Rato c = *r; c.vida += q; if (c.fome > 0) { c.fome--; } }\nint main(void) { struct Rato r = {ler(), ler()}; int n = ler(); for (int i = 0; i < n; i++) { cura(&r, ler()); } printf(\"Vida: %d Fome: %d\\n\", r.vida, r.fome); return 0; }",
     "30, 5, 1, 10"},
    {"pesos", {PATH_TEST("d[i]"), PATH_TEST("d[i]+4-i%3-i/3")}, PATH_TEST("4-i%3-i/3"), "1, 9, 9"},
    {"estrela", {PATH_TEST("d[i]+4-i%3-i/3"), PATH_TEST("d[i]")}, PATH_TEST("4-i%3-i/3"), "1, 9, 9"},
    {"rede",
     {MAIN("int n = ler(); int m[6][6]; for (int i = 0; i < n; i++) { for (int j = 0; j < n; j++) { m[i][j] = ler(); } } int f[6]; int fim = 0; int seen[6] = {1, 0, 0, 0, 0, 0}; f[fim++] = 0; int c = 0; while (fim > 0) { int r = f[--fim]; c++; for (int j = 0; j < n; j++) { if (m[r][j] && !seen[j]) { seen[j] = 1; f[fim++] = j; } } } printf(\"Salas: %d\\n\", c);"),
      "#include <stdio.h>\nint m[6][6]; int n; int seen[6];\nint anda(int r) { if (seen[r]) { return 0; } seen[r] = 1; int c = 1; for (int j = 0; j < n; j++) { if (m[r][j]) { c += anda(j); } } return c; }\nint main(void) { n = ler(); for (int i = 0; i < n; i++) { for (int j = 0; j < n; j++) { m[i][j] = ler(); } } printf(\"Salas: %d\\n\", anda(0)); return 0; }"},
     MAIN("int n = ler(); int m[6][6]; for (int i = 0; i < n; i++) { for (int j = 0; j < n; j++) { m[i][j] = ler(); } } int f[36]; int fim = 0; int seen[6] = {0}; f[fim++] = 0; int c = 1; while (fim > 0) { int r = f[--fim]; for (int j = 0; j < n; j++) { if (m[r][j] && !seen[j]) { seen[j] = 1; f[fim++] = j; c++; } } } printf(\"Salas: %d\\n\", c);"),
     "2, 0, 1, 1, 0"},
    {"pilha",
     {MAIN("int p[20]; int t = 0; int e = 0; int n = ler(); for (int i = 1; i <= n; i++) { int x = ler(); if (x > 0) { p[t++] = x; } else if (e == 0) { if (t == 0 || p[t - 1] != -x) { e = i; } else { t--; } } } printf(\"Erro: %d\\n\", e);"),
      "#include <stdio.h>\nint lidos = 0; int n; int erro = 0;\n"
      "void abre(int k) { while (lidos < n && erro == 0) { int x = ler(); lidos++; if (x > 0) { abre(x); } else if (x == -k) { return; } else { erro = lidos; } } }\n"
      "int main(void) { n = ler(); abre(0); printf(\"Erro: %d\\n\", erro); return 0; }"},
     MAIN("int t = 0; int e = 0; int n = ler(); for (int i = 1; i <= n; i++) { int x = ler(); if (x > 0) { t++; } else if (t == 0) { if (e == 0) { e = i; } } else { t--; } } printf(\"Erro: %d\\n\", e);"),
     "3, 1, 2, -1"},
    {"fila",
     {MAIN("int q[9]; int f[48]; int a = 0; int b = 0; int n = ler(); for (int r = 1; r <= n; r++) { q[r] = ler(); f[b++] = r; } while (a < b) { int r = f[a++]; if (--q[r] > 0) { f[b++] = r; } else { printf(\"%d \", r); } } printf(\"\\n\");"),
      MAIN(READ "for (int k = 1; k <= 5; k++) { for (int i = 0; i < n; i++) { if (v[i] == k) { printf(\"%d \", i + 1); } } } printf(\"\\n\");")},
     MAIN(READ "for (int k = 1; k <= 5; k++) { for (int i = n - 1; i >= 0; i--) { if (v[i] == k) { printf(\"%d \", i + 1); } } } printf(\"\\n\");"),
     "4, 1, 1, 1, 1"},
    {"tabela",
     {"int t[64];\nint repetida(int *v, int n) { for (int i = 0; i < n; i++) { int g = v[i] % 64; while (t[g] != 0 && t[g] != v[i]) { g = (g + 1) % 64; } if (t[g] == v[i]) { return v[i]; } t[g] = v[i]; } return -1; }",
      "int repetida(int *v, int n) { for (int i = 1; i < n; i++) { for (int k = 0; k < i; k++) { if (v[k] == v[i]) { return v[i]; } } } return -1; }"},
     "int t[64];\nint repetida(int *v, int n) { for (int i = 0; i < n; i++) { if (t[v[i] % 64]) { return v[i]; } t[v[i] % 64] = 1; } return -1; }",
     "repetida(3, 65, 1, 129)"},
    {"lista",
     {"#include <stdlib.h>\n#include \"cano.h\"\nstruct Cano *insere(struct Cano *a, int m) { struct Cano *c = malloc(sizeof(struct Cano)); c->metros = m; c->proximo = a; if (a == NULL || m <= a->metros) { return c; } struct Cano *p = a; while (p->proximo != NULL && p->proximo->metros < m) { p = p->proximo; } c->proximo = p->proximo; p->proximo = c; return a; }",
      "#include <stdlib.h>\n#include \"cano.h\"\nstruct Cano *insere(struct Cano *a, int m) { struct Cano **p = &a; while (*p != NULL && (*p)->metros < m) { p = &(*p)->proximo; } struct Cano *c = malloc(sizeof(struct Cano)); c->metros = m; c->proximo = *p; *p = c; return a; }"},
     "#include <stdlib.h>\n#include \"cano.h\"\nstruct Cano *insere(struct Cano *a, int m) { struct Cano **p = &a; while (*p != NULL) { p = &(*p)->proximo; } struct Cano *c = malloc(sizeof(struct Cano)); c->metros = m; c->proximo = NULL; *p = c; return a; }",
     "insere(3, 4, 9, 6)"},
    {"arvore",
     {"#include <stdlib.h>\n#include \"tunel.h\"\nint altura(struct Tunel *r) { if (r == NULL) { return 0; } int e = altura(r->esq); int d = altura(r->dir); return 1 + (e > d ? e : d); }",
      "#include <stdlib.h>\n#include \"tunel.h\"\nint altura(struct Tunel *r) { struct Tunel *f[40]; int a = 0; int b = 0; int h = 0; if (r != NULL) { f[b++] = r; } while (a < b) { int fim = b; while (a < fim) { struct Tunel *t = f[a++]; if (t->esq != NULL) { f[b++] = t->esq; } if (t->dir != NULL) { f[b++] = t->dir; } } h++; } return h; }"},
     "#include <stdlib.h>\n#include \"tunel.h\"\nint altura(struct Tunel *r) { if (r == NULL) { return 0; } return 1 + altura(r->esq) + altura(r->dir); }",
     "altura(3, 5, 2, 8)"},
    {"triagem",
     {"void poe(int *h, int *n, int x) { int i = (*n)++; while (i > 0 && h[(i - 1) / 2] < x) { h[i] = h[(i - 1) / 2]; i = (i - 1) / 2; } h[i] = x; }",
      "void poe(int *h, int *n, int x) { int i = *n; while (i > 0 && h[i - 1] < x) { h[i] = h[i - 1]; i--; } h[i] = x; *n = *n + 1; }"},
     "void poe(int *h, int *n, int x) { int i = (*n)++; if (i > 0 && h[(i - 1) / 2] < x) { h[i] = h[(i - 1) / 2]; i = (i - 1) / 2; } h[i] = x; }",
     "poe(5, 1, 2, 3, 4, 5)"},
    {"bolha",
     {"int passada(int *v, int n) { int t = 0; for (int i = 0; i < n - 1; i++) { if (v[i] > v[i + 1]) { int x = v[i]; v[i] = v[i + 1]; v[i + 1] = x; t++; } } return t; }",
      "int passada(int *v, int n) { int t = 0; for (int i = n - 1; i > 0; i--) { if (v[i - 1] > v[i]) { int x = v[i]; v[i] = v[i - 1]; v[i - 1] = x; t = 1; } } return t; }"},
     "int passada(int *v, int n) { int t = 0; for (int i = 0; i < n - 2; i++) { if (v[i] > v[i + 1]) { int x = v[i]; v[i] = v[i + 1]; v[i + 1] = x; t++; } } return t; }",
     "passada(3, 3, 2, 1)"},
    {"encaixe",
     {"void encaixa(int *v, int i) { int x = v[i]; while (i > 0 && v[i - 1] > x) { v[i] = v[i - 1]; i--; } v[i] = x; }",
      "void encaixa(int *v, int i) { int k = 0; while (v[k] < v[i]) { k++; } int x = v[i]; for (int j = i; j > k; j--) { v[j] = v[j - 1]; } v[k] = x; }"},
     "void encaixa(int *v, int i) { int x = v[i]; while (i > 1 && v[i - 1] > x) { v[i] = v[i - 1]; i--; } v[i] = x; }",
     "encaixa(3, 3, 2, 1)"},
    {"salto",
     {"void passo(int *v, int n, int s) { for (int i = s; i < n; i++) { int x = v[i]; int k = i; while (k >= s && v[k - s] > x) { v[k] = v[k - s]; k -= s; } v[k] = x; } }",
      "void passo(int *v, int n, int s) { for (int c = 0; c < s; c++) { for (int i = c + s; i < n; i += s) { int x = v[i]; int k = i; for (; k >= s && v[k - s] > x; k -= s) { v[k] = v[k - s]; } v[k] = x; } } }"},
     "void passo(int *v, int n, int s) { for (int i = s; i < n; i += s) { int x = v[i]; int k = i; while (k >= s && v[k - s] > x) { v[k] = v[k - s]; k -= s; } v[k] = x; } }",
     "passo(7, 7, 6, 5, 4, 3, 2, 1)"},
    {"intercala",
     {"#include <stdlib.h>\nint *intercala(int *a, int n, int *b, int m) { int *v = malloc((n + m) * sizeof(int)); int i = 0; int j = 0; while (i < n && j < m) { if (a[i] <= b[j]) { v[i + j] = a[i]; i++; } else { v[i + j] = b[j]; j++; } } while (i < n) { v[i + j] = a[i]; i++; } while (j < m) { v[i + j] = b[j]; j++; } return v; }",
      "#include <stdlib.h>\nint *intercala(int *a, int n, int *b, int m) { int *v = malloc((n + m) * sizeof(int)); int i = 0; int j = 0; for (int k = 0; k < n + m; k++) { if (j == m || (i < n && a[i] < b[j])) { v[k] = a[i++]; } else { v[k] = b[j++]; } } return v; }"},
     "#include <stdlib.h>\nint *intercala(int *a, int n, int *b, int m) { int *v = malloc((n + m) * sizeof(int)); int i = 0; int j = 0; while (i < n && j < m) { if (a[i] <= b[j]) { v[i + j] = a[i]; i++; } else { v[i + j] = b[j]; j++; } } while (i < n) { v[i + j] = a[i]; i++; } return v; }",
     "intercala(1, 4, 2, 1, 4)"},
    {"pivo",
     {"int separa(int *v, int a, int b) { int l = a; for (int i = a; i < b; i++) { if (v[i] < v[b]) { int t = v[i]; v[i] = v[l]; v[l] = t; l++; } } int t = v[l]; v[l] = v[b]; v[b] = t; return l; }",
      "int separa(int *v, int a, int b) { int p = v[b]; while (a < b) { while (a < b && v[a] <= p) { a++; } v[b] = v[a]; while (a < b && v[b] >= p) { b--; } v[a] = v[b]; } v[a] = p; return a; }"},
     "int separa(int *v, int a, int b) { int l = a; for (int i = a; i < b; i++) { if (v[i] < v[b]) { int t = v[i]; v[i] = v[l]; v[l] = t; l++; } } int t = v[l]; v[l] = v[b]; v[b] = t; return b; }",
     "separa("},
    {"gavetas",
     {"void conta(int *v, int n) { int q[10] = {0}; int f = 0; for (int i = 0; i < n; i++) { q[v[i]]++; } for (int x = 0; x < 10; x++) { while (q[x] > 0) { v[f++] = x; q[x]--; } } }",
      "void conta(int *v, int n) { int f = 0; for (int x = 0; x < 10; x++) { for (int i = f; i < n; i++) { if (v[i] == x) { v[i] = v[f]; v[f++] = x; } } } }"},
     "void conta(int *v, int n) { int q[10] = {0}; int f = 0; for (int i = 0; i < n; i++) { q[v[i]]++; } for (int x = 1; x < 10; x++) { while (q[x] > 0) { v[f++] = x; q[x]--; } } }",
     "conta(3, 9, 0, 5)"},
    {"degraus",
     {"int s[31];\nint caminhos(int n) { if (n < 0) { return 0; } if (n == 0) { return 1; } if (s[n] == 0) { s[n] = caminhos(n - 1) + caminhos(n - 2) + caminhos(n - 3); } return s[n]; }",
      "int caminhos(int n) { int a = 1; int b = 0; int c = 0; while (n-- > 0) { int x = a + b + c; c = b; b = a; a = x; } return a; }"},
     "int caminhos(int n) { if (n < 0) { return 0; } if (n == 0) { return 1; } return caminhos(n - 1) + caminhos(n - 2) + caminhos(n - 3); }",
     "caminhos(30)"},
    {"recado",
     {"int palavras(char *s) { int t = 0; for (int i = 0; s[i] != 0; i++) { if (s[i] != ' ' && (i == 0 || s[i - 1] == ' ')) { t++; } } return t; }",
      "int palavras(char *s) { int t = 0; int d = 0; while (*s) { if (*s == ' ') { d = 0; } else if (!d) { d = 1; t++; } s++; } return t; }"},
     "int palavras(char *s) { int t = 0; for (int i = 1; s[i] != 0; i++) { if (s[i] != ' ' && s[i - 1] == ' ') { t++; } } return t; }",
     "5, 111, 105, 32, 101, 117"},
    {"cracha",
     {"void cracha(char *p, char *a, char *b) { int k = 0; for (int i = 0; a[i] != 0; i++) { p[k++] = a[i]; } p[k++] = '@'; for (int i = 0; b[i] != 0; i++) { p[k++] = b[i]; } p[k] = 0; }",
      "#include <string.h>\nvoid cracha(char *p, char *a, char *b) { strcpy(p, a); strcat(p, \"@\"); strcat(p, b); }"},
     "void cracha(char *p, char *a, char *b) { int k = 0; for (int i = 0; a[i] != 0; i++) { p[k++] = a[i]; } for (int i = 0; b[i] != 0; i++) { p[k++] = b[i]; } p[k] = 0; }",
     "3, 114, 97, 116, 2, 108, 97"},
    {"turma",
     {"#include \"rato.h\"\nstruct Rato *faminto(struct Rato *t, int n) { struct Rato *p = &t[0]; for (int i = 1; i < n; i++) { if (t[i].fome > p->fome) { p = &t[i]; } } return p; }",
      "#include \"rato.h\"\nstruct Rato *faminto(struct Rato *t, int n) { int k = 0; for (int i = 1; i < n; i++) { if (t[i].fome > t[k].fome) { k = i; } } return t + k; }"},
     "#include \"rato.h\"\nstruct Rato *faminto(struct Rato *t, int n) { int k = 0; for (int i = 1; i < n; i++) { if (t[i].fome >= t[k].fome) { k = i; } } return &t[k]; }",
     "2, 21, 4, 22, 4"},
    {"ilhas",
     {"#include <stdio.h>\nint l[8][8]; int v[8]; int n;\nvoid anda(int s) { v[s] = 1; for (int j = 0; j < n; j++) { if (l[s][j] && !v[j]) { anda(j); } } }\nint main(void) { n = ler(); int m = ler(); for (int i = 0; i < m; i++) { int a = ler(); int b = ler(); l[a][b] = 1; l[b][a] = 1; } int c = 0; for (int s = 0; s < n; s++) { if (!v[s]) { c++; anda(s); } } printf(\"Ilhas: %d\\n\", c); return 0; }",
      MAIN("int n = ler(); int m = ler(); int g[8]; for (int i = 0; i < n; i++) { g[i] = i; } int c = n; for (int k = 0; k < m; k++) { int a = g[ler()]; int b = g[ler()]; if (a != b) { c--; for (int i = 0; i < n; i++) { if (g[i] == a) { g[i] = b; } } } } printf(\"Ilhas: %d\\n\", c);")},
     "#include <stdio.h>\nint l[8][8]; int v[8]; int n;\nvoid anda(int s) { v[s] = 1; for (int j = 0; j < n; j++) { if (l[s][j] && !v[j]) { anda(j); } } }\nint main(void) { n = ler(); int m = ler(); for (int i = 0; i < m; i++) { int a = ler(); int b = ler(); l[a][b] = 1;  } int c = 0; for (int s = 0; s < n; s++) { if (!v[s]) { c++; anda(s); } } printf(\"Ilhas: %d\\n\", c); return 0; }",
     "3, 2, 2, 1, 1, 0"},
    {"boot",
     {MAIN("int n = ler(); int m = ler(); int a[10]; int b[10]; int w[8] = {0}; int o[8]; int f = 0; int u[8] = {0}; for (int i = 0; i < m; i++) { a[i] = ler(); b[i] = ler(); w[b[i]]++; } for (int s = 1; s <= n; s++) { if (w[s] == 0) { o[f++] = s; } } for (int h = 0; h < f; h++) { for (int i = 0; i < m; i++) { if (a[i] == o[h]) { if (--w[b[i]] == 0) { o[f++] = b[i]; } } } } if (f < n) { printf(\"Ciclo\\n\"); } else { for (int i = 0; i < n; i++) { printf(\"%d \", o[i]); } printf(\"\\n\"); }"),
      MAIN("int n = ler(); int m = ler(); int a[10]; int b[10]; int w[8] = {0}; int o[8]; int f = 0; int u[8] = {0}; for (int i = 0; i < m; i++) { a[i] = ler(); b[i] = ler(); w[b[i]]++; } for (int r = 0; r < n; r++) { for (int s = n; s > 0; s--) { if (u[s] == 0 && w[s] == 0) { u[s] = 1; o[f++] = s; for (int i = 0; i < m; i++) { if (a[i] == s) { w[b[i]]--; } } s = 0; } } } if (f < n) { printf(\"Ciclo\\n\"); } else { for (int i = 0; i < n; i++) { printf(\"%d \", o[i]); } printf(\"\\n\"); }")},
     MAIN("int n = ler(); int m = ler(); int a[10]; int b[10]; int w[8] = {0}; int o[8]; int f = 0; int u[8] = {0}; for (int i = 0; i < m; i++) { a[i] = ler(); b[i] = ler(); w[b[i]]++; } for (int s = 1; s <= n; s++) { if (w[s] == 0) { o[f++] = s; } } for (int h = 0; h < f; h++) { for (int i = 0; i < m; i++) { if (a[i] == o[h]) { if (--w[b[i]] >= 0) { o[f++] = b[i]; } } } } if (f < n) { printf(\"Ciclo\\n\"); } else { for (int i = 0; i < n; i++) { printf(\"%d \", o[i]); } printf(\"\\n\"); }"),
     "4, 3, 1, 2, 2, 3, 3, 2"},
    {"cabos",
     {"int raiz(int *pai, int s) { while (pai[s] != s) { s = pai[s]; } return s; }",
      "int raiz(int *pai, int s) { if (pai[s] == s) { return s; } return raiz(pai, pai[s]); }"},
     "int raiz(int *pai, int s) { return pai[pai[s]]; }",
     "4, 5, 0, 1, 1, 1, 2, 2"},
    {"selecao",
     {"int menor(int *v, int a, int n) { int k = a; for (int i = a + 1; i < n; i++) { if (v[i] < v[k]) { k = i; } } return k; }",
      "int menor(int *v, int a, int n) { int k = n - 1; while (n-- > a) { if (v[n] <= v[k]) { k = n; } } return k; }"},
     "int menor(int *v, int a, int n) { int k = a; for (int i = a + 1; i < n - 1; i++) { if (v[i] < v[k]) { k = i; } } return k; }",
     "menor(3, 3, 1, 2)"},
    {"baldes",
     {"void baldes(int *v, int n) { int b[10][24]; int q[10] = {0}; for (int i = 0; i < n; i++) { int d = v[i] / 10; int k = q[d]++; while (k > 0 && b[d][k - 1] > v[i]) { b[d][k] = b[d][k - 1]; k--; } b[d][k] = v[i]; } int f = 0; for (int d = 0; d < 10; d++) { for (int k = 0; k < q[d]; k++) { v[f++] = b[d][k]; } } }",
      "void baldes(int *v, int n) { int f = 0; for (int d = 0; d < 10; d++) { int c = f; for (int i = f; i < n; i++) { if (v[i] / 10 == d) { int x = v[i]; v[i] = v[f]; int k = f++; while (k > c && v[k - 1] > x) { v[k] = v[k - 1]; k--; } v[k] = x; } } } }"},
     "void baldes(int *v, int n) { int b[10][24]; int q[10] = {0}; for (int i = 0; i < n; i++) { int d = v[i] / 10; int k = q[d]++; while (k > 0 && b[d][k - 1] > v[i]) { b[d][k] = b[d][k - 1]; k--; } b[d][k] = v[i]; } int f = 0; for (int d = 0; d < 9; d++) { for (int k = 0; k < q[d]; k++) { v[f++] = b[d][k]; } } }",
     "3, 90, 5, 40"},
    /* 9 intermediate bridge missions */
    {"tipos",
     {MAIN("int a = ler(); int b = ler(); char c = (char)ler(); printf(\"Letra: %c\\nInteiro: %d\\nDecimal: %.1f\\nBytes: %d %d %d\\n\", c, a / b, (double)a / b, (int)sizeof(char), (int)sizeof(int), (int)sizeof(double));"),
      MAIN("int a = ler(); int b = ler(); int c = ler(); double da = a; printf(\"Letra: %c\\nInteiro: %d\\nDecimal: %.1f\\nBytes: %d %d %d\\n\", (char)c, a / b, da / b, (int)sizeof(char), (int)sizeof(int), (int)sizeof(double));")},
     MAIN("int a = ler(); int b = ler(); char c = (char)ler(); double d = a / b; printf(\"Letra: %c\\nInteiro: %d\\nDecimal: %.1f\\nBytes: 1 4 8\\n\", c, a / b, d);"),
     "7, 2, 65"},
    {"soma_v",
     {MAIN(READ "int lim = ler(); int s = 0, ac = 0; for (int i = 0; i < n; i++) { s += v[i]; if (v[i] > lim) ac++; } printf(\"Soma: %d\\nAcima: %d\\n\", s, ac);"),
      MAIN("int n = ler(); int v[20]; int s = 0; for (int i = 0; i < n; i++) { v[i] = ler(); s += v[i]; } int lim = ler(); int ac = 0; int i = n; while (i-- > 0) { ac += v[i] > lim; } printf(\"Soma: %d\\nAcima: %d\\n\", s, ac);")},
     MAIN(READ "int lim = ler(); int s = 0, ac = 0; for (int i = 0; i < n; i++) { s += v[i]; if (v[i] >= lim) ac++; } printf(\"Soma: %d\\nAcima: %d\\n\", s, ac);"),
     "4, 3, 10, 5, 12, 5"},
    {"buscar",
     {MAIN(READ "int alvo = ler(); int idx = -1, vez = 0; for (int i = 0; i < n; i++) { if (v[i] == alvo) { if (idx < 0) idx = i; vez++; } } printf(\"Indice: %d\\nVezes: %d\\n\", idx, vez);"),
      MAIN(READ "int alvo = ler(); int idx = -1, vez = 0; for (int i = n - 1; i >= 0; i--) { if (v[i] == alvo) { idx = i; vez++; } } printf(\"Indice: %d\\nVezes: %d\\n\", idx, vez);")},
     MAIN(READ "int alvo = ler(); int idx = -1, vez = 0; for (int i = 0; i < n; i++) { if (v[i] == alvo) { idx = i; vez++; } } printf(\"Indice: %d\\nVezes: %d\\n\", idx, vez);"),
     "5, 4, 7, 2, 7, 9, 7"},
    {"grade",
     {MAIN("int h = ler(), w = ler(); int m[4][4]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[y][x] = ler(); int best = 0, b = 0; for (int y = 0; y < h; y++) { int r = 0; for (int x = 0; x < w; x++) { r += m[y][x]; if (y == 0 || y == h - 1 || x == 0 || x == w - 1) b += m[y][x]; } if (y == 0 || r > best) best = r; } printf(\"Maior linha: %d\\nBorda: %d\\n\", best, b);"),
      MAIN("int h = ler(), w = ler(); int m[4][4]; int best = 0, b = 0; for (int y = 0; y < h; y++) { int r = 0; for (int x = 0; x < w; x++) { int v = ler(); m[y][x] = v; r += v; if (y == 0 || y == h - 1 || x == 0 || x == w - 1) b += v; } if (y == 0 || r > best) best = r; } printf(\"Maior linha: %d\\nBorda: %d\\n\", best, b);")},
     MAIN("int h = ler(), w = ler(); int m[4][4]; int best = 0, b = 0; for (int y = 0; y < h; y++) { int r = 0; for (int x = 0; x < w; x++) { m[y][x] = ler(); r += m[y][x]; if (y == 0 || y == h - 1 || x == 0 || x == w - 1) b += m[y][x]; } if (r > best) best = r; } printf(\"Maior linha: %d\\nBorda: %d\\n\", best, b);"),
     "2, 2, -5, -2, -9, -1"},
    {"endereco",
     {"void dobra(int *p) { *p = *p * 2; }",
      "void dobra(int *p) { *p += *p; }"},
     "void dobra(int *p) { *p = *p + 2; }",
     "5"},
    {"ponteiro_v",
     {"int soma_faixa(int *inicio, int *fim) { int s = 0; while (inicio < fim) { s += *inicio; inicio++; } return s; }",
      "int soma_faixa(int *inicio, int *fim) { int s = 0; for (int *p = inicio; p < fim; p++) { s += *p; } return s; }"},
     "int soma_faixa(int *inicio, int *fim) { int s = 0; while (inicio + 1 < fim) { s += *inicio; inicio++; } return s; }",
     "4, 3, 5, 2, 10"},
    {"zerado",
     {MAIN("int k = ler(), n = ler(); int *c = calloc(k, sizeof(int)); for (int i = 0; i < n; i++) { c[ler()]++; } for (int i = 0; i < k; i++) { printf(\"%d \", c[i]); } printf(\"\\n\"); free(c);"),
      MAIN("int k = ler(), n = ler(); int *c = malloc(k * sizeof(int)); for (int i = 0; i < k; i++) c[i] = 0; for (int i = 0; i < n; i++) { int s = ler(); c[s] = c[s] + 1; } for (int i = 0; i < k; i++) printf(\"%d \", c[i]); printf(\"\\n\"); free(c);")},
     MAIN("int k = ler(), n = ler(); int *c = calloc(k, sizeof(int)); for (int i = 0; i < n - 1; i++) { c[ler()]++; } for (int i = 0; i < k; i++) { printf(\"%d \", c[i]); } printf(\"\\n\"); free(c);"),
     "3, 6, 0, 2, 0, 1, 2, 0"},
    {"mapa_din",
     {MAIN("int h = ler(), w = ler(); int *g = malloc(h * w * sizeof(int)); for (int i = 0; i < h * w; i++) g[i] = ler(); int sy = ler(), sx = ler(); int dx[4] = {0, 1, 0, -1}; int dy[4] = {-1, 0, 1, 0}; int s = 0; for (int d = 0; d < 4; d++) { int ny = sy + dy[d], nx = sx + dx[d]; if (ny >= 0 && ny < h && nx >= 0 && nx < w && g[ny * w + nx] == 0) s++; } printf(\"Saidas: %d\\n\", s); free(g);"),
      MAIN("int h = ler(), w = ler(); int *g = calloc(h * w, sizeof(int)); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) g[y * w + x] = ler(); int sy = ler(), sx = ler(); int s = 0; if (sy > 0 && g[(sy - 1) * w + sx] == 0) s++; if (sy + 1 < h && g[(sy + 1) * w + sx] == 0) s++; if (sx > 0 && g[sy * w + sx - 1] == 0) s++; if (sx + 1 < w && g[sy * w + sx + 1] == 0) s++; printf(\"Saidas: %d\\n\", s); free(g);")},
     MAIN("int h = ler(), w = ler(); int *g = malloc(h * w * sizeof(int)); for (int i = 0; i < h * w; i++) g[i] = ler(); int sy = ler(), sx = ler(); int dx[4] = {0, 1, 0, -1}; int dy[4] = {-1, 0, 1, 0}; int s = 0; for (int d = 0; d < 4; d++) { int ny = sy + dy[d], nx = sx + dx[d]; if (ny >= 0 && ny < h && nx >= 0 && nx < w && g[ny * w + nx] == 1) s++; } printf(\"Saidas: %d\\n\", s); free(g);"),
     "3, 3, 0, 1"},
    {"labirinto",
     {MAIN("int h = ler(), w = ler(); int m[4][4], d[4][4]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { m[y][x] = ler(); d[y][x] = -1; } int qx[16], qy[16], ini = 0, fim = 0; qx[fim] = 0; qy[fim] = 0; fim++; d[0][0] = 0; int dx[4] = {0, 1, 0, -1}; int dy[4] = {-1, 0, 1, 0}; while (ini < fim) { int x = qx[ini], y = qy[ini]; ini++; for (int k = 0; k < 4; k++) { int nx = x + dx[k], ny = y + dy[k]; if (nx >= 0 && nx < w && ny >= 0 && ny < h && m[ny][nx] == 0 && d[ny][nx] < 0) { d[ny][nx] = d[y][x] + 1; qx[fim] = nx; qy[fim] = ny; fim++; } } } printf(\"Passos: %d\\n\", d[h - 1][w - 1]);"),
      MAIN("int h = ler(), w = ler(); int *m = malloc(h * w * sizeof(int)); int *d = malloc(h * w * sizeof(int)); for (int i = 0; i < h * w; i++) { m[i] = ler(); d[i] = -1; } int q[16], ini = 0, fim = 0; q[fim++] = 0; d[0] = 0; int dx[4] = {1, -1, 0, 0}; int dy[4] = {0, 0, 1, -1}; while (ini < fim) { int u = q[ini++]; int y = u / w, x = u % w; for (int k = 0; k < 4; k++) { int ny = y + dy[k], nx = x + dx[k]; if (ny >= 0 && ny < h && nx >= 0 && nx < w) { int v = ny * w + nx; if (m[v] == 0 && d[v] < 0) { d[v] = d[u] + 1; q[fim++] = v; } } } } printf(\"Passos: %d\\n\", d[h * w - 1]); free(m); free(d);")},
     MAIN("int h = ler(), w = ler(); for (int i = 0; i < h * w; i++) ler(); printf(\"Passos: %d\\n\", (h - 1) + (w - 1));"),
     "3, 3, 0, 1, 0, 1, 1, 0"},
    /* the exit code, drawings, functions, rows on the heap */
    {"saida",
     {MAIN("if (ler() > 90) { printf(\"falha\\n\"); return 1; } printf(\"ok\\n\");"),
      "#include <stdio.h>\nint main(void) { int alta = ler() > 90; printf(\"%s\", alta ? \"falha\" : \"ok\"); return alta; }"},
     MAIN("if (ler() > 90) { printf(\"falha\\n\"); return 0; } printf(\"ok\\n\");"),
     "[saida: 1]"},
    {"escada",
     {MAIN("int n = ler(); for (int i = 1; i <= n; i++) { for (int j = 0; j < i; j++) { printf(\"*\"); } printf(\"\\n\"); }"),
      MAIN("int n = ler(); char s[10] = \"\"; for (int i = 0; i < n; i++) { s[i] = '*'; s[i + 1] = 0; puts(s); }")},
     MAIN("int n = ler(); for (int i = 1; i <= n; i++) { for (int j = 0; j < i; j++) { printf(\" *\"); } printf(\"\\n\"); }"),
     "esperava \"*\", saiu \" *\""},
    {"piramide",
     {MAIN("int n = ler(); for (int i = 0; i < n; i++) { for (int j = 0; j < n - 1 - i; j++) printf(\" \"); for (int j = 0; j < 2 * i + 1; j++) printf(\"#\"); printf(\"\\n\"); }"),
      MAIN("int n = ler(); for (int i = 0; i < n; i++) { for (int j = 0; j < n + i; j++) printf(\"%c\", j < n - 1 - i ? ' ' : '#'); printf(\"\\n\"); }")},
     MAIN("int n = ler(); for (int i = 0; i < n; i++) { for (int j = 0; j < 2 * i + 1; j++) printf(\"#\"); printf(\"\\n\"); }"),
     "esperava \"  #\", saiu \"#\""},
    {"area",
     {"int area(int l, int a) { return l * a; }",
      "int area(int l, int a) { int t = 0; while (a-- > 0) { t += l; } return t; }"},
     "#include <stdio.h>\nint area(int l, int a) { printf(\"%d\\n\", l * a); return 0; }",
     "area(3, 4)"},
    {"losango",
     {"#include <stdio.h>\nvoid linha(int e, int c) { while (e-- > 0) printf(\" \"); while (c-- > 0) printf(\"*\"); printf(\"\\n\"); }\n"
      "int main(void) { int n = ler(); for (int i = 1; i <= n; i++) linha(n - i, 2 * i - 1); for (int i = n - 1; i >= 1; i--) linha(n - i, 2 * i - 1); return 0; }",
      MAIN("int n = ler(); for (int i = 1 - n; i < n; i++) { int d = i < 0 ? -i : i; for (int j = 0; j < 2 * n - 1 - d; j++) putchar(j < d ? ' ' : '*'); putchar('\\n'); }")},
     MAIN("int n = ler(); for (int k = 0; k < 2 * n; k++) { int i = k < n ? k + 1 : 2 * n - k; for (int j = i; j < n; j++) printf(\" \"); for (int j = 1; j < 2 * i; j++) printf(\"*\"); printf(\"\\n\"); }"),
     "esperava \" ***\", saiu \"*****\""},
    {"senha",
     {"int senha(void) { static int n = 0; n++; return n; }", "static int dadas;\nint senha(void) { return ++dadas; }"},
     "int senha(void) { static int n = 0; return n++; }",
     "0 1 2"},
    {"esteira",
     {"void gira(int v[], int n) { int u = v[n - 1]; for (int i = n - 1; i > 0; i--) { v[i] = v[i - 1]; } v[0] = u; }",
      "void gira(int v[], int n) { for (int i = 1; i < n; i++) { int t = v[0]; v[0] = v[i]; v[i] = t; } }"},
     "void gira(int v[], int n) { for (int i = n - 1; i > 0; i--) { v[i] = v[i - 1]; } }",
     "1 1 2 3"},
    {"transposta",
     {MAIN("int h = ler(), w = ler(); int m[4][5]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[y][x] = ler(); for (int x = 0; x < w; x++) { for (int y = 0; y < h; y++) printf(\"%d \", m[y][x]); printf(\"\\n\"); }"),
      MAIN("int h = ler(), w = ler(); int t[5][4]; for (int i = 0; i < h * w; i++) t[i % w][i / w] = ler(); for (int i = 0; i < w; i++) { for (int j = 0; j < h; j++) printf(\"%d \", t[i][j]); printf(\"\\n\"); }")},
     MAIN("int h = ler(), w = ler(); int m[4][5]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[y][x] = ler(); for (int x = 0; x < h; x++) { for (int y = 0; y < w; y++) printf(\"%d \", m[x][y]); printf(\"\\n\"); }"),
     "1 4"},
    {"tela",
     {MAIN("char t[9][9]; int h = ler(), w = ler(), y = ler(), x = ler(); for (int i = 0; i < h; i++) for (int j = 0; j < w; j++) t[i][j] = i == 0 || i == h - 1 || j == 0 || j == w - 1 ? '#' : '.'; t[y][x] = 'R';"
           "for (int i = 0; i < h; i++) { for (int j = 0; j < w; j++) printf(\"%c\", t[i][j]); printf(\"\\n\"); }"),
      MAIN("char t[9][10]; int h = ler(), w = ler(), y = ler(), x = ler(); for (int i = 0; i < h; i++) { for (int j = 0; j < w; j++) t[i][j] = '#'; t[i][w] = 0; }"
           "for (int i = 1; i < h - 1; i++) for (int j = 1; j < w - 1; j++) t[i][j] = '.'; t[y][x] = 'R'; for (int i = 0; i < h; i++) printf(\"%s\\n\", t[i]);")},
     MAIN("char t[9][9]; int h = ler(), w = ler(), y = ler(), x = ler(); for (int i = 0; i < h; i++) for (int j = 0; j < w; j++) t[i][j] = i == 0 || i == h - 1 ? '#' : '.'; t[y][x] = 'R';"
          "for (int i = 0; i < h; i++) { for (int j = 0; j < w; j++) printf(\"%c\", t[i][j]); printf(\"\\n\"); }"),
     "#..R.#"},
    {"linhas",
     {"#include <stdlib.h>\nint **cria(int h, int w) { int **m = malloc(h * sizeof(int *)); for (int y = 0; y < h; y++) m[y] = malloc(w * sizeof(int)); return m; }\n"
      "void libera(int **m, int h) { for (int y = 0; y < h; y++) free(m[y]); free(m); }",
      "#include <stdlib.h>\nint **cria(int h, int w) { int **m = malloc(h * sizeof(int *)); int *d = malloc(h * w * sizeof(int)); for (int y = 0; y < h; y++) m[y] = d + y * w; return m; }\n"
      "void libera(int **m, int h) { free(m[0]); free(m); }"},
     "#include <stdlib.h>\nint **cria(int h, int w) { int **m = malloc(h * sizeof(int *)); for (int y = 0; y < h; y++) m[y] = malloc(w * sizeof(int)); return m; }\n"
     "void libera(int **m, int h) { free(m); }",
     "vazamento"},
    {"pascal",
     {MAIN("int n = ler(); int **t = malloc(n * sizeof(int *)); for (int i = 0; i < n; i++) { t[i] = malloc((i + 1) * sizeof(int)); for (int j = 0; j <= i; j++) {"
           "t[i][j] = j > 0 && j < i ? t[i - 1][j - 1] + t[i - 1][j] : 1; printf(\"%d \", t[i][j]); } printf(\"\\n\"); } for (int i = 0; i < n; i++) free(t[i]); free(t);"),
      MAIN("int n = ler(); int *v = calloc(n, sizeof(int)); v[0] = 1; for (int i = 0; i < n; i++) { for (int j = i; j > 0; j--) v[j] += v[j - 1]; for (int j = 0; j <= i; j++) printf(\"%d \", v[j]); printf(\"\\n\"); } free(v);")},
     MAIN("int n = ler(); int **t = malloc(n * sizeof(int *)); for (int i = 0; i < n; i++) { t[i] = malloc((i + 1) * sizeof(int)); for (int j = 0; j <= i; j++) {"
          "t[i][j] = i > 0 && j > 0 ? t[i - 1][j - 1] + t[i - 1][j] : 1; printf(\"%d \", t[i][j]); } printf(\"\\n\"); } for (int i = 0; i < n; i++) free(t[i]); free(t);"),
     "índice"},
    /* threads */
    {"turno",
     {"#include <threads.h>\nint dobra(void *arg) { int *p = arg; *p *= 2; return 0; }\n"
      MAIN("int x = ler(); thrd_t t; thrd_create(&t, dobra, &x); thrd_join(t, NULL); printf(\"Dobro: %d\\n\", x);"),
      "#include <threads.h>\nint dobro(void *arg) { return *(int *)arg * 2; }\n"
      MAIN("int x = ler(), r = 0; thrd_t t; thrd_create(&t, dobro, &x); thrd_join(t, &r); printf(\"Dobro: %d\\n\", r);")},
     "#include <threads.h>\nint dobra(void *arg) { int *p = arg; *p *= 2; return 0; }\n"
     MAIN("int x = ler(); thrd_t t; thrd_create(&t, dobra, &x); printf(\"Dobro: %d\\n\", x); thrd_join(t, NULL);"),
     "corrida de dados em 'x'"},
    {"metades",
     {PARTS MAIN(READ "P a = {v, 0, n / 2, 0}; P b = {v, n / 2, n, 0}; thrd_t s, t; thrd_create(&s, soma, &a); thrd_create(&t, soma, &b); thrd_join(s, NULL); thrd_join(t, NULL); printf(\"Soma: %d\\n\", a.s + b.s);"),
      PARTS MAIN(READ "P p[2]; thrd_t t[2]; for (int i = 0; i < 2; i++) { p[i].v = v; p[i].de = i * (n / 2); p[i].ate = i ? n : n / 2; p[i].s = 0; thrd_create(&t[i], soma, &p[i]); }"
                       "int s = 0; for (int i = 0; i < 2; i++) { thrd_join(t[i], NULL); s += p[i].s; } printf(\"Soma: %d\\n\", s);")},
     PARTS MAIN(READ "P a = {v, 0, n / 2, 0}; P b = {v, n / 2, n - 1, 0}; thrd_t s, t; thrd_create(&s, soma, &a); thrd_create(&t, soma, &b); thrd_join(s, NULL); thrd_join(t, NULL); printf(\"Soma: %d\\n\", a.s + b.s);"),
     "4, 1, 2, 3, 4"},
    {"cofre",
     {SAFE("for (int i = 0; i < vezes; i++) { mtx_lock(&m); cofre += *v; mtx_unlock(&m); }"),
      SAFE("int s = 0; for (int i = 0; i < vezes; i++) { s += *v; } mtx_lock(&m); cofre += s; mtx_unlock(&m);")},
     SAFE("for (int i = 0; i < vezes; i++) { mtx_lock(&m); cofre += *v; }"),
     "impasse"},
};

static MissionReport rep; /* large */

static bool passes(int mission, const char *source)
{
    mission_check(mission_at(mission), source, &rep);
    if (rep.status != MISSION_PASSED) {
        fprintf(stderr, "  %s: %s\n", mission_at(mission)->id, rep.feedback);
        return false;
    }
    return true;
}

static bool drawable(const char *s)
{
    uint32_t cp;
    size_t used;
    for (; (used = utf8_decode(s, &cp)) > 0; s += used) {
        if (cp != '\n' && !font_has_glyph(cp)) {
            fprintf(stderr, "  U+%04X is not in the font\n", (unsigned)cp);
            return false;
        }
    }
    return true;
}

void test_campaign(void)
{
    const int basic = (int)(sizeof trials / sizeof trials[0]);
    const int count = basic + ADVANCED_TRIALS + POINTING_TRIALS + KERNEL_TRIALS;
    CHECK(mission_count() == count + 1); /* the first one has its own test */
    VmDiag missing = {0};
    CHECK(!mission_compiles(mission_at(0), "int dobro(int x) { return x * 2; }", &missing));
    CHECK(strcmp(missing.file, "missao.c") == 0 && strstr(missing.msg, "main") != NULL);
    CHECK(missing.line == 1 && missing.col == 1);
    CHECK(mission_compiles(mission_at(0), "int main(void) { return 0; }", &missing));
    CHECK(mission_count() <= BRAIN_MISSIONS && mission_count() <= FARM_PLOTS);
    int act = 1;
    for (int i = 0; i < mission_count(); i++) {
        const Mission *m = mission_at(i);
        CHECK(mission_find(m->id) == i);
        CHECK(m->act >= act); /* acts never go back */
        act = m->act;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            const char *texts[] = {m->title[lang], m->brief[lang], m->hint[lang], m->starter};
            for (int t = 0; t < 4; t++) {
                CHECK(drawable(texts[t]));
            }
        }
        mission_check(m, m->starter, &rep);
        CHECK(rep.status != MISSION_PASSED);
        MissionStatus status = rep.status;
        if (m->starter_en != NULL) { /* the same mistake in English */
            mission_check(m, m->starter_en, &rep);
            CHECK(rep.status == status);
        }
    }
    for (int i = 0; i < count; i++) {
        const Trial *t = i < basic                     ? &trials[i]
                         : i < basic + ADVANCED_TRIALS ? &advanced_trials[i - basic]
                         : i < basic + ADVANCED_TRIALS + POINTING_TRIALS
                             ? &pointing_trials[i - basic - ADVANCED_TRIALS]
                             : &kernel_trials[i - basic - ADVANCED_TRIALS - POINTING_TRIALS];
        int m = mission_find(t->id);
        CHECK(m >= 0);
        for (int k = 0; k < 2; k++) {
            CHECK(passes(m, t->good[k]));
            CHECK(rep.cases == MISSION_CASES + MISSION_EXTRA_CASES);
            if (strcmp(t->id, "filtro") == 0) {
                CHECK(rep.vm.peak_heap_bytes == 16);
                CHECK(rep.peak_heap_bytes > rep.vm.peak_heap_bytes && rep.peak_heap_bytes <= 80);
            }
        }
        /* the best of the two earns the full yield */
        int steps = rep.steps;
        passes(m, t->good[0]);
        int best = rep.steps < steps ? rep.steps : steps;
        if (farm_yield(best, mission_at(m)->par) != 3) {
            fprintf(stderr, "  %s: par %d, best %d\n", t->id, mission_at(m)->par, best);
            CHECK(farm_yield(best, mission_at(m)->par) == 3);
        }
        mission_check(mission_at(m), t->wrong, &rep);
        CHECK(rep.status != MISSION_PASSED);
        if (strstr(rep.feedback, t->mentions) == NULL) {
            fprintf(stderr, "  %s: \"%s\" not in: %s\n", t->id, t->mentions, rep.feedback);
            CHECK(strstr(rep.feedback, t->mentions) != NULL);
        }
    }
    /* the starters of the memory missions fail in the way they teach */
    mission_check(mission_at(mission_find("duplica")), mission_at(mission_find("duplica"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_DEAD_FRAME);
    mission_check(mission_at(mission_find("filtro")), mission_at(mission_find("filtro"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_OUT_OF_BOUNDS);
    mission_check(mission_at(mission_find("inverter")), mission_at(mission_find("inverter"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_UNWRITTEN);
    mission_check(mission_at(mission_find("linhas")), mission_at(mission_find("linhas"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_UNWRITTEN);
    static const char *const racing[] = {"turno", "cofre"};
    for (int i = 0; i < 2; i++) {
        mission_check(mission_at(mission_find(racing[i])), mission_at(mission_find(racing[i]))->starter, &rep);
        CHECK(rep.vm.diag.fault == FAULT_RACE && mission_fault_lesson(&rep) != NULL);
        CHECK(mission_mistake(&rep) == MISTAKE_MEMORY);
    }
    /* a program without main, and one that skips the concept */
    mission_check(mission_at(1), "int f(void) { return 1; }", &rep);
    CHECK(rep.status == MISSION_VM_ERROR && strstr(rep.feedback, "int main(void)") != NULL);
    mission_check(mission_at(mission_find("salas")),
                  "/* #include \"sensores.h\" */\nint quantas_salas(void);\nint temperatura(void);\n"
                  MAIN("int n = quantas_salas(); int q = 0; for (int i = 0; i < n; i++) { q += temperatura() > 30; } printf(\"Salas quentes: %d de %d\\n\", q, n);"), &rep);
    CHECK(rep.status == MISSION_MISSING_CONCEPT);
}

static MissionStatus status_of(const char *id, const char *source)
{
    mission_check(mission_at(mission_find(id)), source, &rep);
    return rep.status;
}

/* The spaces of a drawing count, but not the ones nobody sees. */
static void test_drawings(void)
{
    const char *trailing = MAIN("int n = ler(); for (int i = 1; i <= n; i++) { for (int j = 0; j < i; j++) { printf(\"*\"); } printf(\"  \\n\"); } printf(\"\\n\");");
    CHECK(status_of("escada", trailing) == MISSION_PASSED);
    CHECK(status_of("escada", MAIN("int n = ler(); for (int i = 1; i <= n; i++) { for (int j = 0; j < i; j++) { printf(\"* \"); } printf(\"\\n\"); }")) == MISSION_WRONG_OUTPUT);
    CHECK(status_of("piramide", mission_at(mission_find("piramide"))->starter) == MISSION_WRONG_OUTPUT);
    CHECK(rep.diff.line == 1 && rep.diff.want_col == 0 && strcmp(rep.diff.want, "  #") == 0);
    OutputDiff d;
    output_diff_exact(" a\n", " a", &d);
    CHECK(d.kind == DIFF_NONE);
    output_diff_exact(" a\n b\n", " a\n", &d);
    CHECK(d.kind == DIFF_VALUES && d.line == 2 && d.got_ended);
}

/* What the act on threads asks for is in what ran, not in the text. */
static void test_new_needs(void)
{
    CHECK(status_of("turno", MAIN("printf(\"Dobro: %d\\n\", ler() * 2);")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("metades", PARTS MAIN(READ "P a = {v, 0, n, 0}; thrd_t t; thrd_create(&t, soma, &a); thrd_join(t, NULL); printf(\"Soma: %d\\n\", a.s);")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("pascal", MAIN("int n = ler(), v[10] = {1}; for (int i = 0; i < n; i++) { for (int j = i; j > 0; j--) v[j] += v[j - 1]; for (int j = 0; j <= i; j++) printf(\"%d \", v[j]); printf(\"\\n\"); }")) == MISSION_MISSING_CONCEPT);
    /* main without a return is worth 0, and only main */
    CHECK(status_of("saida", "#include <stdio.h>\nint main(void) { if (ler() > 90) { puts(\"falha\"); return 1; } puts(\"ok\"); }") == MISSION_PASSED);
}

/* Right is right, however it is written. */
void test_freedom(void)
{
    test_drawings();
    test_new_needs();
    /* other loops, other shapes of a choice, other ways to print */
    CHECK(status_of("ronda", MAIN("int n = ler(); int s = 0; do { if (n == 0) break; s += ler(); } while (--n > 0); printf(\"Soma: %d\\n\", s);")) == MISSION_PASSED);
    CHECK(status_of("ronda", MAIN("int n = ler(); int s = 0; while (1) { if (n == 0) { break; } n--; s += ler(); } printf(\"Soma: %d\\n\", s);")) == MISSION_PASSED);
    CHECK(status_of("alarme", MAIN("int c = 0; int x; do { x = ler(); if (x <= 100) { continue; } c++; } while (x != -1); printf(\"Alarmes: %d\\n\", c);")) == MISSION_PASSED);
    CHECK(status_of("alarme", MAIN("int c = 0, x; while ((x = ler()) != -1) c += x > 100; printf(\"Alarmes: %d\\n\", c);")) == MISSION_PASSED);
    CHECK(status_of("inverter", MAIN(READ "for (int i = 0, j = n - 1; i < j; i++, j--) { int t = v[i]; v[i] = v[j]; v[j] = t; } int *p = v; while (n--) printf(\"%d \", *p++);")) == MISSION_PASSED);
    CHECK(status_of("limita", "int limita(int v, int a, int b) { return v < a ? a : v > b ? b : v; }") == MISSION_PASSED);
    CHECK(status_of("porta", MAIN("int t = ler(); if (t > 70) puts(\"ventilar\"); else if (t < 10) puts(\"aquecer\"); else puts(\"ok\");")) == MISSION_PASSED);
    /* spacing nobody asked about */
    CHECK(status_of("porta", MAIN("int t = ler(); if (t > 70) printf(\"ventilar\"); else if (t < 10) printf(\"  aquecer  \\n\\n\"); else printf(\"ok \\n\");")) == MISSION_PASSED);
    CHECK(status_of("inverter", MAIN(READ "for (int i = n - 1; i >= 0; i--) { printf(\"%d\", v[i]); if (i > 0) { printf(\" \"); } }")) == MISSION_PASSED);
    /* a slow program wins all the same; only the farm notices */
    CHECK(status_of("limita", "int limita(int v, int a, int b) { int x = a; for (int i = 0; i < 100; i++) { if (x < v && x < b) { x++; } } return x; }") == MISSION_PASSED);
    CHECK(farm_yield(rep.steps, mission_at(mission_find("limita"))->par) == 1);

    /* the concept is looked up in the program, not in the text */
    CHECK(status_of("acordar", MAIN("int a = 1; int b = 3; printf(\"Terminal restaurado: %d ratos.\\n\", a + b);")) == MISSION_PASSED);
    CHECK(status_of("acordar", MAIN("/* int */ printf(\"Terminal restaurado: %d ratos.\\n\", 2 * 2);")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("acordar", MAIN("int x = 1; x++; printf(\"Terminal\"); printf(\" restaurado: 4 ratos.\\n\");")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("filtro", MAIN("/* malloc */ int n = ler(); int p[20]; for (int i = 0; i < n; i++) { p[i] = ler(); } for (int i = n - 1; i >= 0; i--) { if (p[i] % 2 == 0) { printf(\"%d \", p[i]); } } printf(\"\\n\");")) == MISSION_MISSING_CONCEPT);

    /* A technique in unreachable code was never used. */
    CHECK(status_of("filtro", MAIN("if (0) { malloc(8); } " READ "while(n--) if(v[n]%2 == 0) printf(\"%d \", v[n]);")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("acordar", MAIN("int n=4; if (0) printf(\"%d\", n); printf(\"Terminal restaurado: 4 ratos.\\n\");")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("acordar", MAIN("int n=4; printf(\"Terminal restaurado: %d ratos.\\n\", 0 ? n : 4);")) == MISSION_MISSING_CONCEPT);
    CHECK(status_of("acordar", "int total(void) { int n=2; return n+n; }\n" MAIN("printf(\"Terminal restaurado: %d ratos.\\n\", total());")) == MISSION_PASSED);

    /* each kind of mistake has its name */
    CHECK(status_of("racao", MAIN("int t = ler() + ler() + ler(); printf(\"Total: %d Media: %d\\n\", t, t / 3);")) == MISSION_FORMAT && rep.diff.kind == DIFF_SPACES);
    CHECK(status_of("racao", MAIN("int t = ler() + ler() + ler(); printf(\"total = %d\\nmedia = %d\\n\", t, t / 3);")) == MISSION_FORMAT && rep.diff.kind == DIFF_TEXT);
    CHECK(status_of("racao", MAIN("int t = ler() + ler(); printf(\"Total: %d\\nMedia: %d\\n\", t, t / 3);")) == MISSION_WRONG_OUTPUT);
    CHECK(mission_mistake(&rep) == MISTAKE_LOGIC && rep.cases == 1 && rep.planned == MISSION_CASES + MISSION_EXTRA_CASES);
    CHECK(status_of("racao", MAIN("while (1) { }")) == MISSION_VM_ERROR && mission_mistake(&rep) == MISTAKE_ENDLESS);
    CHECK(status_of("racao", MAIN("int *p = NULL; *p = 1;")) == MISSION_VM_ERROR && mission_mistake(&rep) == MISTAKE_MEMORY);
    CHECK(status_of("racao", MAIN("int a = 1")) == MISSION_VM_ERROR && mission_mistake(&rep) == MISTAKE_SYNTAX);
    CHECK(status_of("racao", MAIN("int a = ler() / 0; a++;")) == MISSION_VM_ERROR && mission_mistake(&rep) == MISTAKE_RUNTIME);
}

static bool differs(const char *want, const char *got, DiffKind kind, int line, int col)
{
    OutputDiff d;
    output_diff(want, got, &d);
    bool ok = d.kind == kind && d.line == line && d.got_col == col;
    if (!ok) {
        fprintf(stderr, "  \"%s\" / \"%s\": kind %d, line %d, column %d\n", want, got, (int)d.kind, d.line, d.got_col);
    }
    return ok;
}

void test_diff(void)
{
    CHECK(differs("a b\n", "a b\n", DIFF_NONE, 0, 0));
    CHECK(differs("a b\n", "a   b  \r\n\n", DIFF_NONE, 0, 0));
    CHECK(differs("1 2 \n", "1 2", DIFF_NONE, 0, 0));
    CHECK(differs("\n", "", DIFF_NONE, 0, 0));
    CHECK(differs("1 2\n", "12\n", DIFF_SPACES, 1, 1));
    CHECK(differs("a\nb\n", "a b\n", DIFF_SPACES, 1, 1));
    CHECK(differs("Soma: 10\n", "soma: 10\n", DIFF_TEXT, 1, 0));
    CHECK(differs("Soma: 10\n", "Soma: 11\n", DIFF_VALUES, 1, 7));
    CHECK(differs("Soma: -1\n", "Soma: 1\n", DIFF_VALUES, 1, 6));
    CHECK(differs("ok\n", "OK\n", DIFF_VALUES, 1, 0)); /* no numbers: the words are the answer */
    CHECK(differs("a\nb\n", "a\n", DIFF_VALUES, 2, 0));
    CHECK(differs("a\n", "a\nb\n", DIFF_VALUES, 2, 0));
    CHECK(differs("pão 1\n", "pão 2\n", DIFF_VALUES, 1, 4));
    OutputDiff d;
    char big[600];
    memset(big, 'x', sizeof big - 1);
    big[sizeof big - 1] = 0;
    output_diff("y", big, &d);
    CHECK(strlen(d.got) == DIFF_LINE_BYTES - 1);
    output_diff("a\n", "a\nb\n", &d);
    CHECK(d.want_ended && !d.got_ended && strcmp(d.got, "b") == 0);
}

/* The same program again teaches nothing; another one does. */
void test_brain_repetition(void)
{
    static Brain b;
    memset(&b, 0, sizeof b);
    const int m = mission_find("limita");
    const char *one = "int limita(int v, int a, int b) { if (v < a) { return a; } if (v > b) { return b; } return v; }";
    const char *renamed = "/* outra? */\nint limita(int valor, int min, int max) {\n if (valor < min) { return min; }\n if (valor > max) { return max; }\n return valor; }";
    const char *other = "int limita(int v, int a, int b) { return v < a ? a : v > b ? b : v; }";
    const char *bad = "int limita(int v, int a, int b) { return v; }";
    for (int i = 0; i < 5; i++) { /* F5, F5, F5 */
        mission_check(mission_at(m), bad, &rep);
        brain_record(&b, m, &rep);
    }
    CHECK(b.missions[m].failures == 1 && brain_help(&b, m) == HELP_NONE);
    b.missions[m].failures_before = 4;
    mission_check(mission_at(m), one, &rep);
    brain_record(&b, m, &rep);
    int first = brain_mastery(&b, CONCEPT_FUNCTIONS);
    brain_record(&b, m, &rep);
    mission_check(mission_at(m), renamed, &rep);
    brain_record(&b, m, &rep);
    CHECK(b.missions[m].passes == 3 && b.missions[m].solutions == 1);
    CHECK(brain_mastery(&b, CONCEPT_FUNCTIONS) == first);
    mission_check(mission_at(m), other, &rep);
    brain_record(&b, m, &rep);
    CHECK(b.missions[m].solutions == 2 && brain_mastery(&b, CONCEPT_FUNCTIONS) > first);
}

void test_farm(void)
{
    const char *path = "ratos_test_farm.dat";
    const long long day = 24LL * 60 * 60;
    const long long now = 20000 * day + 100;

    CHECK(farm_yield(20, 20) == 3 && farm_yield(21, 20) == 2 && farm_yield(60, 20) == 2 && farm_yield(61, 20) == 1);

    /* the same plot pays three times a day; another still pays */
    Farm f = {0};
    for (int i = 0; i < FARM_DAILY_RUNS; i++) {
        CHECK(farm_record(&f, 0, 2, now) == 2);
    }
    CHECK(farm_record(&f, 0, 3, now) == 0);
    CHECK(f.units == 6 && f.level[0] == 3 && f.runs == 4); /* a better program still counts */
    CHECK(farm_record(&f, 1, 1, now) == 1);
    CHECK(farm_record(&f, 0, 3, now - 2 * day) == 0); /* a clock set back pays nothing */
    CHECK(farm_record(&f, 0, 3, now + day) == 3);
    CHECK(farm_auto_rate(&f) == 4);

    /* saving and loading round-trip */
    f.last_seen = 500;
    CHECK(farm_save(path, &f));
    Farm back = {0};
    CHECK(farm_load(path, &back));
    CHECK(memcmp(&back, &f, sizeof f) == 0);

    /* a farm saved before the campaign keeps producing */
    FILE *old = fopen(path, "w");
    CHECK(old != NULL);
    fprintf(old, "# RatOS farm\nunits=5\nruns=2\nbest_steps=12\nlast_seen=500\n");
    fclose(old);
    Farm legacy = {0};
    CHECK(farm_load(path, &legacy));
    CHECK(legacy.units == 5 && legacy.runs == 2 && farm_auto_rate(&legacy) == 3);
    remove(path);

    /* automation: no program, no production */
    Farm idle = {.last_seen = 1000};
    CHECK(farm_auto_rate(&idle) == 0 && farm_collect(&idle, 1000 + 3600) == 0);
    Farm automatic = {.level = {3}, .last_seen = 10000};
    CHECK(farm_collect(&automatic, 10000 + 125) == 6);    /* 2 full minutes */
    CHECK(farm_collect(&automatic, 10125) == 0);
    CHECK(farm_collect(&automatic, 500) == 0 && automatic.last_seen == 500);
    Farm first = {.level = {3}};
    CHECK(farm_collect(&first, now) == 0 && first.last_seen == now);

    /* away time is capped at a week, units at the farm's cap */
    Farm away = {.level = {1}, .last_seen = 1};
    CHECK(farm_collect(&away, 1 + 30 * day) == 7 * 24 * 60);
    Farm full = {.units = FARM_UNIT_CAP - 1, .level = {3}, .last_seen = 1};
    CHECK(farm_collect(&full, 1 + 3600) == 1 && full.units == FARM_UNIT_CAP);
}

static void record(Brain *b, int mission, MissionStatus status, VmErrorKind kind, int times)
{
    memset(&rep, 0, sizeof rep);
    rep.status = status;
    rep.vm.diag.kind = kind;
    rep.steps = 10;
    for (int i = 0; i < times; i++) {
        brain_record(b, mission, &rep);
    }
}

void test_brain(void)
{
    const char *path = "ratos_test_brain.dat";
    static Brain b;
    memset(&b, 0, sizeof b);
    CHECK(brain_advice(&b).kind == ADVICE_NEXT && brain_advice(&b).mission == 0);
    CHECK(brain_habit(&b) == HABIT_COUNT && brain_help(&b, 0) == HELP_NONE);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 0);

    /* an easy pass is worth more than a fought one; redoing repairs it */
    record(&b, 0, MISSION_PASSED, VM_ERR_COMPILE, 1);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 33); /* one of three missions (acordar, racao, tipos) */
    record(&b, 1, MISSION_WRONG_OUTPUT, VM_ERR_COMPILE, 2);
    CHECK(brain_help(&b, 1) == HELP_QUESTION);
    record(&b, 1, MISSION_FORMAT, VM_ERR_COMPILE, 1); /* a missing space is no doubt about the concept */
    CHECK(brain_help(&b, 1) == HELP_QUESTION);
    record(&b, 1, MISSION_WRONG_OUTPUT, VM_ERR_COMPILE, 2);
    CHECK(brain_help(&b, 1) == HELP_HINT);
    record(&b, 1, MISSION_PASSED, VM_ERR_COMPILE, 1);
    CHECK(brain_help(&b, 1) == HELP_NONE);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 53);
    CHECK(brain_advice(&b).mission == 2);
    CHECK(brain_habit(&b) == HABIT_OUTPUT);

    /* stuck: go back to the shaky mission of another concept, then on */
    record(&b, 2, MISSION_VM_ERROR, VM_ERR_STEPS, 5);
    Advice a = brain_advice(&b);
    CHECK(a.kind == ADVICE_REVIEW && a.mission == 2 && a.review == 1);
    CHECK(brain_habit(&b) == HABIT_LOOP);
    record(&b, 1, MISSION_PASSED, VM_ERR_COMPILE, 2);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 66);
    CHECK(brain_advice(&b).kind == ADVICE_NEXT);
    record(&b, mission_find("tipos"), MISSION_PASSED, VM_ERR_COMPILE, 1);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 100);

    b.last = 2;
    CHECK(brain_save(path, &b));
    static Brain back;
    memset(&back, 0, sizeof back);
    CHECK(brain_load(path, &back));
    CHECK(memcmp(&back, &b, sizeof b) == 0);
    /* a whole trail with the largest numbers fits in the file */
    static Brain full;
    for (int i = 0; i < mission_count(); i++) {
        const int most = 1000000;
        full.missions[i] = (MissionRecord){most, most, most, most, most, most, {~0u, ~0u, ~0u, ~0u}, 0};
    }
    full.fields[field_count() - 1].wins = 1; /* the last line of the file */
    memset(&back, 0, sizeof back);
    CHECK(brain_save(path, &full) && brain_load(path, &back) && memcmp(&back, &full, sizeof full) == 0);
    /* a damaged file keeps what still makes sense */
    FILE *f = fopen(path, "w");
    CHECK(f != NULL);
    fprintf(f, "last nada\nmission porta -4 1 1 1 1\nmission racao 1 2 2 0 9\nhabit memory xx\nlixo\n");
    fclose(f);
    memset(&back, 0, sizeof back);
    CHECK(brain_load(path, &back));
    CHECK(back.last == 0 && back.missions[2].passes == 0 && back.missions[1].best_steps == 9);
    remove(path);
    remove("ratos_test_brain.dat.bak");

    for (int i = 0; i < mission_count(); i++) {
        record(&b, i, MISSION_PASSED, VM_ERR_COMPILE, 1);
    }
    CHECK(brain_advice(&b).kind == ADVICE_DONE);
}
