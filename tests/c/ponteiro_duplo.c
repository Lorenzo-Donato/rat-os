/* Steps through a pointer as whole statements, and pointers to pointers. */
#include <stdio.h>
#include <string.h>

static void conta(int *n) { (*n)++; }
static void tira(int *n) { (*n)--; }
static void proximo(char **s) { (*s)++; }
static void troca(char **a, char **b) { char *t = *a; *a = *b; *b = t; }
static void aponta(int **onde, int *v) { *onde = v; (**onde)++; ++(*onde); }

struct Rato { int fome; char *nome; };

int main(void)
{
    int n = 3;
    conta(&n);
    conta(&n);
    tira(&n);
    printf("%d\n", n);

    char *nomes[] = {"rita", "caco", "nina"};
    char **p = nomes;
    troca(&nomes[0], &nomes[1]);
    troca(p + 1, p + 2);
    printf("%s %s %s %c\n", p[0], *(p + 1), nomes[2], p[1][2]);
    proximo(&nomes[0]);
    printf("%s %c %d\n", nomes[0], **p, (int)strlen(*p));

    int v[3] = {4, 5, 6};
    int *seta = NULL;
    aponta(&seta, v);
    printf("%d %d %d\n", v[0], *seta, (int)(seta - v));

    struct Rato r = {7, "bit"};
    struct Rato *q = &r;
    (q->fome)--;
    (*q).fome++;
    (r.nome)++;
    printf("%d %s\n", r.fome, r.nome);
    return 0;
}
