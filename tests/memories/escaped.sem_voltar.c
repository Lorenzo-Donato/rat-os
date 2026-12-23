#include <stdio.h>

static int area[64];
static int usado = 0;

int *pede(int n)
{
    int *p = area + usado;
    usado += n;
    return p;
}

int *dobros(int *v, int n)
{
    int *d = pede(n);
    for (int i = 0; i < n; i++) {
        d[i] = 2 * v[i];
    }
    return d;
}

void mostra(int *v, int n)
{
    for (int i = 0; i < n; i++) {
        printf("%d ", v[i]);
    }
    printf("\n");
}

int main(void)
{
    int n = ler();
    int *v = pede(n);
    for (int i = 0; i < n; i++) {
        v[i] = ler();
    }
    int *a = dobros(v, n);
    int *b = dobros(a, n);
    mostra(a, n);
    mostra(b, n);
    return 0;
}
