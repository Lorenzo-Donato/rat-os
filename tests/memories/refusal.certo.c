#include <stdlib.h>

int *reservar(int n, int valor)
{
    int *v = malloc(n * sizeof(int));
    if (v == NULL) {
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        v[i] = valor;
    }
    return v;
}
