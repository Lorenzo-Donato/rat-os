#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* &v is the address of the whole array, and int (*p)[3] keeps one. */
struct Rato { char nome[6]; int itens[3]; int (*mapa)[3]; };
typedef int (*Linhas)[3];

static int g[3] = {7, 8, 9};
static int (*de_g)[3] = &g;
static int campo[2][3] = {{1, 2, 3}, {4, 5, 6}};

static int soma(int (*m)[3], int linhas)
{
    int s = 0;
    for (int i = 0; i < linhas; i++)
        for (int j = 0; j < 3; j++) s += m[i][j];
    return s;
}
static int soma_igual(int m[][3], int linhas) { return soma(m, linhas); }
static void zera(int (*v)[3]) { memset(v, 0, sizeof *v); }
static int anda(int (*m)[3]) { m++; int a = (*m)[0]; m -= 1; return a * 10 + **m; }
static Linhas segunda(Linhas m) { return m + 1; }
static int cubo(int (*c)[2][3]) { return (*c)[1][2] + c[0][0][1]; }

int main(void)
{
    int a[3] = {1, 2, 3}, b[3] = {4, 5, 6};
    printf("%d %d %d\n", (int)sizeof(*(&a)), (int)sizeof(*&a), (int)sizeof(&a) == (int)sizeof(int *));
    int (*p)[3] = &a;
    (*p)[1] = 20;
    p[0][2] += 5;
    printf("%d %d %d %d\n", a[1], a[2], **p, (int)(sizeof *p / sizeof **p));
    p = &b;
    printf("%d %d %d %d\n", (*p)[0], p == &b, p != &a, p == NULL);

    /* one more is a whole array further */
    printf("%d %d %d\n", (int)((char *)(&a + 1) - (char *)&a), (int)((int *)(&a + 1) - a), (int)(&a + 1 - &a));
    int m[4][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}};
    p = m;
    p++;
    printf("%d ", (*p)[0]);
    printf("%d ", (*++p)[1]);
    printf("%d ", (*p--)[2]);
    p += 2;
    printf("%d %d\n", p[0][0], (int)(p - m));
    p = &m[1];
    printf("%d %d %d %d\n", (*p)[2], p[-1][0], (int)(&m[3] - p), p < &m[2]);
    for (int (*q)[3] = m; q < m + 4; q++) printf("%d ", (*q)[2]);
    printf("\n%d %d %d\n", soma(m, 4), soma_igual(&a, 1), soma(&m[2], 1));
    printf("%d %d %d\n", anda(m), *segunda(m)[0], (*segunda(m + 1))[1]);

    /* the address of a matrix, and what comes out of it */
    int (*todo)[4][3] = &m;
    printf("%d %d %d\n", (int)sizeof *todo, (int)sizeof(**todo), (*todo)[2][1]);
    printf("%d %d\n", cubo(&campo), (int)sizeof(*&campo));

    /* globals, fields, texts and arrays of other things */
    (*de_g)[0]++;
    struct Rato r = {"bia", {3, 4, 5}, campo}, *pr = &r;
    int (*itens)[3] = &pr->itens;
    char (*nome)[6] = &r.nome;
    int *ptrs[2] = {a, b}, *(*pp)[2] = &ptrs;
    struct Rato turma[2] = {r, r}, (*pt)[2] = &turma;
    (*pt)[1].itens[0] = 99;
    printf("%d %d %s %d %d\n", g[0], (*itens)[2], *nome, (int)sizeof *nome, r.mapa[1][2]);
    printf("%d %d %s %d\n", (*pp)[1][2], turma[1].itens[0], (*pt)[0].nome, (int)sizeof *&"rato");
    printf("%d %d\n", (int)sizeof(&*m[1]) == (int)sizeof(int *), (int)sizeof(&r.itens[1]) == (int)sizeof(&r.itens));
    int (*dois[2])[3] = {&a, &b};
    printf("%d %d\n", (*dois[1])[0], (int)(sizeof dois / sizeof dois[0]));

    /* from the heap, through void *, and by a cast */
    int (*h)[3] = malloc(2 * sizeof *h);
    memcpy(h, m, 2 * sizeof *h);
    memcpy(&b, &h[1], sizeof b);
    void *cru = &a;
    int (*volta)[3] = (int (*)[3])cru;
    int (*chata)[3] = (int (*)[3])((int *)m + 3);
    printf("%d %d %d %d\n", h[1][0], b[2], (*volta)[0], (*chata)[0]);
    zera(&h[0]);
    zera(&a);
    printf("%d %d %d %d\n", soma(h, 2), a[1], (1 ? &a : &b) == &a, (int)sizeof(int (*)[3]) == (int)sizeof(void *));
    free(h);
    return soma(&g, 1);
}
