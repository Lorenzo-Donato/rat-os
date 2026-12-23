#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int *marcas;
    int n;
} Ficha;

int soma(Ficha f)
{
    int s = 0;
    for (int i = 0; i < f.n; i++) {
        s += f.marcas[i];
    }
    return s;
}

int main(void)
{
    Ficha a;
    a.n = ler();
    a.marcas = malloc(a.n * sizeof(int));
    if (a.marcas == NULL) {
        return 1;
    }
    for (int i = 0; i < a.n; i++) {
        a.marcas[i] = ler();
    }
    Ficha b = a;
    b.marcas = malloc(b.n * sizeof(int));
    if (b.marcas == NULL) {
        free(a.marcas);
        return 1;
    }
    for (int i = 0; i < b.n; i++) {
        b.marcas[i] = a.marcas[i];
    }
    b.marcas[0] += 100;
    printf("%d %d\n", soma(a), soma(b));
    free(a.marcas);
    free(b.marcas);
    return 0;
}
