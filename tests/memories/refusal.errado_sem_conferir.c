#include <stdlib.h>

int *reservar(int n, int valor)
{
    int *v = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        v[i] = valor;
    }
    return v;
}
