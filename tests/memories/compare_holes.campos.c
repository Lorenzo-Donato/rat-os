#include <stdio.h>
#include <stdlib.h>

typedef struct {
    char tipo;
    int valor;
} Rato;

int iguais(const Rato *a, const Rato *b)
{
    return a->tipo == b->tipo && a->valor == b->valor;
}

int main(void)
{
    Rato *r = malloc(2 * sizeof(Rato));
    if (r == NULL) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        r[i].tipo = ler();
        r[i].valor = ler();
    }
    printf("%d\n", iguais(&r[0], &r[1]));
    free(r);
    return 0;
}
