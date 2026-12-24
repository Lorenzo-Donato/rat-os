#include <stdio.h>
#include <stdlib.h>

typedef struct {
    char tipo;
    int valor;
} Rato;

int iguais(const Rato *a, const Rato *b)
{
    const char *x = (const char *)a;
    const char *y = (const char *)b;
    for (int i = 0; i < (int)sizeof(Rato); i++) {
        if (x[i] != y[i]) {
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    Rato *r = calloc(2, sizeof(Rato));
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
