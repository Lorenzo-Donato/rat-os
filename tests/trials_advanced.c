/* Solutions of the missions on bits, macros, memory seen in two ways,
 * callbacks and Data-Oriented Design. */
#include "trials.h"

/* habilidades: the orders, with a way to take a trade away. */
#define TRADES(take_away) MAIN("int r = 0, n = ler(); while (n-- > 0) { int o = ler(); int f = 1 << ler();" \
    "switch (o) { case 1: r |= f; break; case 2: " take_away " break; case 3: r ^= f; break; default: printf(\"%d \", !!(r & f)); } }" \
    "printf(\"\\nFlags: %d\\n\", r);")

/* maquina: the guard, with what investigating does with little noise. */
#define GUARD(quiet) "#include <stdio.h>\ntypedef struct G G; struct G { void (*f)(G *, int); };\n" \
    "void p(G *g, int r); void i(G *g, int r); void c(G *g, int r);\n" \
    "void p(G *g, int r) { g->f = r > 5 ? i : p; }\nvoid i(G *g, int r) { g->f = r > 5 ? c : " quiet "; }\nvoid c(G *g, int r) { if (r == 0) g->f = p; }\n" \
    MAIN("G g = {p}; int n = ler(); while (n--) { g.f(&g, ler()); putchar(g.f == p ? 'P' : g.f == i ? 'I' : 'C'); putchar(' '); }")

/* oficio: what a builder yields, as the whole colony is added up. */
#define COLONY(half) "typedef struct { int (*y)(int, int); int eats; } T;\nint a(int s, int h) { return s * h; }\n" \
    "int b(int s, int h) { return s + h; }\nint c(int s, int h) { return " half "; }\n" \
    MAIN("T t[] = {{a, 3}, {b, 1}, {c, 2}}; int h = ler(), n = ler(), y = 0, e = 0;" \
         "while (n--) { T *k = &t[ler()]; y += k->y(ler(), h); e += k->eats; } printf(\"Producao: %d\\nComida: %d\\n\", y, e);")

#define SORT(cmp, body) "#include <string.h>\nvoid ordena(void *v, int n, int bytes, int (*cmp)(const void *, const void *)) {\n" \
    "char *p = v; for (int i = 1; i < n; i++) for (int j = i; j > 0 && " cmp "; j--) {\n" \
    "char *a = p + (j - 1) * bytes, *b = p + j * bytes;\n" body " } }"

#define SPLIT "#include \"ratos.h\"\nvoid separa(struct Rato *t, int n, struct Ratos *r) { r->n = n; for (int i = 0; i < n; i++) {" \
    "r->id[i] = t[i].id; r->fome[i] = t[i].fome; r->energia[i] = t[i].energia; r->x[i] = t[i].x; } }\n"

const Trial advanced_trials[ADVANCED_TRIALS] = {
    {"terminal",
     {MAIN("int n = ler(), c = 0; for (int i = 0; i < n; i++) { c = (c << 1) | ler(); } printf(\"Codigo: %d\\n\", c);"),
      MAIN("int c = 0; for (int i = ler() - 1; i >= 0; i--) { c |= ler() << i; } printf(\"Codigo: %d\\n\", c);")},
     MAIN("int n = ler(), c = 0; for (int i = 0; i < n; i++) { c = (c | ler()) << 1; } printf(\"Codigo: %d\\n\", c);"),
     "22"},
    {"quadrado",
     {"#include <stdio.h>\n#define Q(x) ((x) * (x))\n" MAIN("int a = ler(), b = ler(); printf(\"Area: %d\\nPartes: %d\\n\", Q(a + b), 400 / Q(b));"),
      "#include <stdio.h>\nstatic inline int q(int x) { return x * x; }\n" MAIN("int a = ler(), b = ler(); printf(\"Area: %d\\nPartes: %d\\n\", q(a + b), 400 / q(b));")},
     "#include <stdio.h>\n#define Q(x) (x) * (x)\n" MAIN("int a = ler(), b = ler(); printf(\"Area: %d\\nPartes: %d\\n\", Q(a + b), 400 / Q(b));"),
     "399"},
    {"portas",
     {"int abre(int cracha, int porta) { return (cracha & porta) == porta; }",
      "int abre(int cracha, int porta) { return !(porta & ~cracha); }"},
     "int abre(int cracha, int porta) { return (cracha | porta) != 0; }",
     "4, 5"},
    {"habilidades", {TRADES("r &= ~f;"), TRADES("if (r & f) r ^= f;")}, TRADES("r -= f;"), "2, 2, 0, 4, 0"},
    {"frequencia",
     {MAIN("int n = ler(); for (int i = 0; i < n; i++) { int s = ler(); printf(\"%d %d %d\\n\", s & 15, (s >> 4) & 7, (s >> 7) & 0x7F); }"),
      MAIN("int n = ler(); while (n--) { int s = ler(); printf(\"%d \", s & 15); s >>= 4; printf(\"%d \", s & 7); s >>= 3; printf(\"%d\\n\", s & 127); }")},
     MAIN("int n = ler(); while (n--) { int s = ler(); printf(\"%d %d %d\\n\", s & 15, (s >> 4) & 7, s >> 7); }"),
     "19765"},
    {"cada",
     {"void cada(int *v, int n, int (*f)(int)) { for (int i = 0; i < n; i++) { v[i] = f(v[i]); } }",
      "typedef int (*Ordem)(int);\nvoid cada(int *v, int n, Ordem f) { for (int *p = v; p != v + n; p++) *p = (*f)(*p); }"},
     "void cada(int *v, int n, int (*f)(int)) { for (int i = 1; i < n; i++) { v[i] = f(v[i]); } }",
     "0, 3, 1, 2, 3"},
    {"generica",
     {"#include <stddef.h>\nvoid troca_tudo(void *a, void *b, size_t n) { unsigned char *x = a, *y = b; for (size_t i = 0; i < n; i++) { unsigned char t = x[i]; x[i] = y[i]; y[i] = t; } }",
      "#include <string.h>\nvoid troca_tudo(void *a, void *b, size_t n) { char t[16]; memcpy(t, a, n); memcpy(a, b, n); memcpy(b, t, n); }"},
     "#include <stddef.h>\nvoid troca_tudo(void *a, void *b, size_t n) { char *x = a, *y = b; for (int i = 1; i < n; i++) { char t = x[i]; x[i] = y[i]; y[i] = t; } }",
     "3, 5, 3, 5"},
    {"carga",
     {"#include \"carga.h\"\nint peso(struct Carga *c) { switch (c->tipo) { case QUEIJO: return c->u.pecas * 200; case AGUA: return (int)(c->u.litros * 1000); default: return c->u.lados.largura * c->u.lados.altura * 10; } }",
      "#include \"carga.h\"\nint peso(struct Carga *c) { if (c->tipo == AGUA) return c->u.litros * 1000; struct Lados l = c->u.lados; return c->tipo == CAIXA ? 10 * l.largura * l.altura : l.largura * 200; }"},
     "#include \"carga.h\"\nint peso(struct Carga *c) { if (c->tipo == AGUA) return c->u.litros * 100; return c->tipo == CAIXA ? c->u.lados.largura * c->u.lados.altura * 10 : c->u.pecas * 200; }",
     "2, 0, 3, 0, 1, 3, 0"},
    {"termometro",
     {"#include <string.h>\nfloat le(unsigned bits) { float f; memcpy(&f, &bits, sizeof f); return f; }",
      "union U { unsigned bits; float f; };\nfloat le(unsigned bits) { union U u; u.bits = bits; return u.f; }"},
     "float le(unsigned bits) { unsigned *p = &bits; float *f = (float *)p; return *f; }",
     "memcpy"},
    {"carta",
     {"#include <stdlib.h>\n#include <string.h>\n#include \"carta.h\"\nstruct Carta *escreve(char *s) { int n = strlen(s); struct Carta *c = malloc(sizeof(struct Carta) + n + 1); c->tamanho = n; strcpy(c->texto, s); return c; }",
      "#include <stdlib.h>\n#include <stddef.h>\n#include \"carta.h\"\nstruct Carta *escreve(char *s) { int n = 0; while (s[n]) n++; struct Carta *c = calloc(1, offsetof(struct Carta, texto) + n + 1); c->tamanho = n; for (int i = 0; i < n; i++) c->texto[i] = s[i]; return c; }"},
     "#include <stdlib.h>\n#include <string.h>\n#include \"carta.h\"\nstruct Carta *escreve(char *s) { int n = strlen(s); struct Carta *c = malloc(sizeof(struct Carta) + n); c->tamanho = n; strcpy(c->texto, s); return c; }",
     "114, 97, 116"},
    {"colonia",
     {"void muda(unsigned *mapa, int rato, unsigned estado) { int c = 2 * rato; *mapa &= ~(3u << c); *mapa |= estado << c; }",
      "void muda(unsigned *mapa, int rato, unsigned estado) { int c = 2 * rato; *mapa ^= ((*mapa >> c & 3u) ^ estado) << c; }"},
     "void muda(unsigned *mapa, int rato, unsigned estado) { int c = 2 * rato; *mapa &= ~(1u << c); *mapa |= estado << c; }",
     "2, 2, 3, 2, 0"},
    {"visitadas",
     {"int visita(unsigned *bits, int casa) { unsigned m = 1u << casa % 32; int nova = (bits[casa / 32] & m) == 0; bits[casa / 32] |= m; return nova; }",
      "int visita(unsigned *bits, int casa) { unsigned *b = bits + (casa >> 5); int k = casa & 31; if (*b >> k & 1u) return 0; *b |= 1u << k; return 1; }"},
     "int visita(unsigned *bits, int casa) { unsigned m = 1u << casa % 32; int nova = (bits[casa / 32] & m) == 0; bits[casa / 32] = m; return nova; }",
     "Novas"},
    {"despacho",
     {"int a(int e, int v) { return e + v; } int b(int e, int v) { return e - v; } int c(int e, int v) { return e + 1; }\n"
      MAIN("int (*t[3])(int, int) = {a, b, c}; int e = 10, g = 0, n = ler(); while (n--) { int o = ler(), v = ler(); if (o < 0 || o >= 3) { g++; continue; } e = t[o](e, v); } printf(\"Energia: %d\\nIgnoradas: %d\\n\", e, g);"),
      "typedef void (*F)(int *, int);\nvoid a(int *e, int v) { *e += v; } void b(int *e, int v) { *e -= v; } void c(int *e, int v) { ++*e; }\nstatic const F t[8] = {a, b, c};\n"
      MAIN("int e = 10, g = 0; for (int n = ler(); n > 0; n--) { int o = ler(), v = ler(); if (o >= 0 && t[o]) t[o](&e, v); else g++; } printf(\"Energia: %d\\nIgnoradas: %d\\n\", e, g);")},
     "int a(int e, int v) { return e + v; } int b(int e, int v) { return e - v; } int c(int e, int v) { return e + 1; }\n"
     MAIN("int (*t[3])(int, int) = {a, b, c}; int e = 10, g = 0, n = ler(); while (n--) { int o = ler(), v = ler(); if (o > 3) { g++; continue; } e = t[o](e, v); } printf(\"Energia: %d\\nIgnoradas: %d\\n\", e, g);"),
     "3, 1, 1, 1"},
    {"humor",
     {"#include \"humor.h\"\nHumor proximo(Humor h, int perigo) { switch (h) { case CALMO: return perigo ? ALERTA : CALMO; case ALERTA: return perigo ? FUGINDO : CALMO; default: return perigo ? FUGINDO : ALERTA; } }",
      "#include \"humor.h\"\nHumor proximo(Humor h, int perigo) { static const Humor t[3][2] = {{CALMO, ALERTA}, {CALMO, FUGINDO}, {ALERTA, FUGINDO}}; return t[h][perigo]; }"},
     "#include \"humor.h\"\nHumor proximo(Humor h, int perigo) { return perigo ? h + 1 : h - 1; }",
     "fora"},
    {"maquina", {GUARD("p"), GUARD("(p)")}, GUARD("c"), "8, 2, 1"},
    {"eventos",
     {"#include \"eventos.h\"\nvoid assina(Canal *c, Ouvinte f, void *quem) { c->chama[c->n] = f; c->quem[c->n++] = quem; }\nvoid publica(Canal *c, int evento) { for (int i = 0; i < c->n; i++) { c->chama[i](c->quem[i], evento); } }",
      "#include \"eventos.h\"\nvoid assina(Canal *c, Ouvinte f, void *quem) { int i = c->n; c->n = i + 1; c->chama[i] = f; c->quem[i] = quem; }\nvoid publica(Canal *c, int evento) { int i = 0; while (i < c->n) { Ouvinte f = c->chama[i]; f(c->quem[i], evento); i++; } }"},
     "#include \"eventos.h\"\nvoid assina(Canal *c, Ouvinte f, void *quem) { c->chama[c->n] = f; c->quem[c->n++] = quem; }\nvoid publica(Canal *c, int evento) { for (int i = 0; i < c->n; i++) { c->chama[i](c->quem[0], evento); } }",
     "Soma: 15"},
    {"cerebro",
     {"#include \"planos.h\"\nPlano escolhe(struct Rato *r, int perigo) { if (perigo) return foge; if (r->energia < 4) return come; return procura; }",
      "#include \"planos.h\"\nPlano escolhe(struct Rato *r, int perigo) { static const Plano t[2][2] = {{procura, come}, {foge, foge}}; return t[perigo][r->energia < 4]; }"},
     "#include \"planos.h\"\nPlano escolhe(struct Rato *r, int perigo) { if (perigo) return foge; if (r->energia < 2) return come; return procura; }",
     "0, 0, 0"},
    {"oficio", {COLONY("s * h / 2"), COLONY("(s * h) >> 1")}, COLONY("s * h"), "4, 3, 0, 5, 1, 2, 2, 3"},
    {"diario",
     {"#include <stdarg.h>\n#include <stdio.h>\nvoid diario(const char *t, ...) { va_list ap; va_start(ap, t); for (int i = 0; t[i]; i++) { if (t[i] == 'd') printf(\"%d \", va_arg(ap, int)); else if (t[i] == 's') printf(\"%s \", va_arg(ap, char *)); else printf(\"%.1f \", va_arg(ap, double)); } va_end(ap); printf(\"\\n\"); }",
      "#include <stdarg.h>\n#include <stdio.h>\nvoid diario(const char *t, ...) { va_list ap; va_start(ap, t); while (*t) { switch (*t++) { case 'd': printf(\"%d \", va_arg(ap, int)); break; case 's': printf(\"%s \", va_arg(ap, const char *)); break; case 'f': printf(\"%.1f \", va_arg(ap, double)); break; } } va_end(ap); puts(\"\"); }"},
     "#include <stdarg.h>\n#include <stdio.h>\nvoid diario(const char *t, ...) { va_list ap; va_start(ap, t); for (; *t; t++) { if (*t == 's') printf(\"%s \", va_arg(ap, char *)); else printf(\"%d \", va_arg(ap, int)); } va_end(ap); printf(\"\\n\"); }",
     "double"},
    {"comparador",
     {SORT("cmp(p + (j - 1) * bytes, p + j * bytes) > 0", "for (int k = 0; k < bytes; k++) { char t = a[k]; a[k] = b[k]; b[k] = t; }"),
      SORT("cmp(p + j * bytes, p + (j - 1) * bytes) < 0", "char t[64]; memcpy(t, a, bytes); memcpy(a, b, bytes); memcpy(b, t, bytes);")},
     SORT("cmp(p + (j - 1) * bytes, p + j * bytes) > 0", "for (int k = 4; k < bytes; k++) { char t = a[k]; a[k] = b[k]; b[k] = t; }"),
     "3, 7, 1, 2, 9, 5, 4"},
    {"colunas",
     {SPLIT "int famintos(struct Ratos *r) { int t = 0; for (int i = 0; i < r->n; i++) { if (r->fome[i] > 5 && r->energia[i] < 4) t++; } return t; }",
      SPLIT "int famintos(struct Ratos *r) { int t = 0; const int *e = r->energia; for (int *f = r->fome; f < r->fome + r->n; f++, e++) { t += *f > 5 && *e < 4; } return t; }"},
     SPLIT "int famintos(struct Ratos *r) { int t = 0; for (int i = 0; i < r->n; i++) { if (r->fome[i] >= 5 && r->energia[i] < 4) t++; } return t; }",
     "Famintos"},
    {"sistemas",
     {"#include \"mundo.h\"\nstatic void move(int *x, const int *v, int n) { for (int i = 0; i < n; i++) x[i] += v[i]; }\n"
      "static void bate(int *x, int *v, int n) { for (int i = 0; i < n; i++) if (x[i] < 0 || x[i] > 99) { x[i] = x[i] < 0 ? 0 : 99; v[i] = -v[i]; } }\n"
      "static void cansa(int *e, const int *v, int n) { for (int i = 0; i < n; i++) if (v[i] != 0) e[i]--; }\n"
      "void passo(struct Mundo *m) { move(m->x, m->vx, m->n); bate(m->x, m->vx, m->n); cansa(m->energia, m->vx, m->n); }",
      "#include \"mundo.h\"\nvoid passo(struct Mundo *m) { for (int i = 0; i < m->n; i++) { int v = m->vx[i], x = m->x[i] + v; m->energia[i] -= v != 0;"
      "if (x < 0) { x = 0; m->vx[i] = -v; } else if (x > 99) { x = 99; m->vx[i] = -v; } m->x[i] = x; } }"},
     "#include \"mundo.h\"\nvoid passo(struct Mundo *m) { for (int i = 0; i < m->n; i++) { int v = m->vx[i], x = m->x[i] + v; m->energia[i] -= v != 0;"
     "if (x < 0) { x = 0; } else if (x > 99) { x = 99; } m->x[i] = x + (x == 99); } }",
     "Fora"},
    {"lotes",
     {"void em_lotes(int *v, int n, int lote, void (*f)(int *v, int n)) { for (int i = 0; i < n; i += lote) { int k = n - i < lote ? n - i : lote; f(v + i, k); } }",
      "void em_lotes(int *v, int n, int lote, void (*f)(int *v, int n)) { while (n > 0) { int k = n < lote ? n : lote; f(v, k); v += k; n -= k; } }"},
     "void em_lotes(int *v, int n, int lote, void (*f)(int *v, int n)) { for (int i = 0; i < n; i += lote) { f(v + i, n - i); } }",
     "1, 10, 4"},
};
