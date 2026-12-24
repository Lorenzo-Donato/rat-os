/* Structs and unions that functions return: each call has a place of its own. */
#include <stdio.h>
#include <stdlib.h>
typedef struct { int x, y; } V;
typedef struct { V pos; char nome[6]; double peso; int m[2][2]; } Rato;
typedef union { int n; char c[4]; } U;
V soma(V a, V b) { V r = {a.x + b.x, a.y + b.y}; return r; }
V vezes(V a, int k) { a.x *= k; a.y *= k; return a; }
Rato cria(int x) { Rato r = {{x, x + 1}, "rato", x / 2.0, {{x, 2}, {3, 4}}}; return r; }
Rato muda(Rato r) { r.pos = soma(r.pos, r.pos); r.nome[0] = 'g'; return r; }
Rato globo;
Rato *do_heap(void) { Rato *p = malloc(sizeof(Rato)); *p = cria(9); return p; }
Rato pelo_ponteiro(Rato *p) { return *p; }
Rato elemento(Rato v[], int i) { return v[i]; }
Rato global(void) { return globo; }
V rec(int n) { if (n == 0) { V z = {0, 1}; return z; } return soma(rec(n - 1), rec(n - 1)); }
V escolhe(int a) { switch (a) { case 0: return vezes(rec(1), 2); default: { V q = {a, a}; return q; } } }
V aplica(V (*op)(V, V), V a, V b) { return op(a, b); }
U un(int n) { U u; u.n = n; return u; }
int main(void) {
    V a = {1, 2};
    a = soma(a, a);
    a = soma(soma(a, a), vezes(a, 3));
    printf("%d %d\n", a.x, a.y);
    Rato v[3];
    for (int i = 0; i < 3; i++) { v[i] = cria(i); v[i] = muda(v[i]); }
    printf("%d %s %.1f %d\n", v[2].pos.y, v[1].nome, v[2].peso, v[2].m[0][0]);
    printf("%s %d %c\n", cria(3).nome, cria(3).m[1][1], cria(1).nome[2]);
    Rato *p = do_heap();
    Rato c = pelo_ponteiro(p);
    globo = elemento(v, 1);
    printf("%d %d %d\n", c.pos.x, global().pos.x, soma(global().pos, c.pos).y);
    printf("%d %d %d\n", rec(5).y, escolhe(0).y, escolhe(7).x);
    printf("%d %d\n", aplica(soma, a, a).x, un(65).c[0]);
    cria(1);
    int t = 0;
    for (int i = 0; i < 50 && soma(a, a).x > 0; i++) t += vezes(a, i).x;
    printf("%d\n", t);
    Rato arr[2] = {cria(4), cria(5)};
    struct { V a; V b; } par = {soma(a, a), {1, 2}};
    printf("%d %d %d\n", arr[1].pos.x, par.a.x, par.b.y);
    free(p);
    return 0;
}
