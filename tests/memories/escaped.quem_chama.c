#include <stdio.h>

static int area[64];
static int usado = 0;

int *pede(int n)
{
    int *p = area + usado;
    usado += n;
    return p;
}

void dobros(int *d, int *v, int n)
{
    for (int i = 0; i < n; i++) {
        d[i] = 2 * v[i];
    }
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
    int *a = pede(n);
    int *b = pede(n);
    dobros(a, v, n);
    dobros(b, a, n);
    mostra(a, n);
    mostra(b, n);
    return 0;
}
