#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Growing by doubling, shrinking, and a refusal that keeps the block. */
typedef struct {
    int *dados;
    int usados;
    int capacidade;
} Lista;

static int guarda(Lista *l, int valor)
{
    if (l->usados == l->capacidade) {
        int nova = l->capacidade == 0 ? 2 : l->capacidade * 2;
        int *maior = realloc(l->dados, nova * sizeof(int));
        if (maior == NULL) {
            return 0;
        }
        l->dados = maior;
        l->capacidade = nova;
    }
    l->dados[l->usados++] = valor;
    return 1;
}

int main(void)
{
    Lista l = {NULL, 0, 0};
    for (int i = 0; i < 21; i++) {
        guarda(&l, i * i);
    }
    int soma = 0;
    for (int i = 0; i < l.usados; i++) {
        soma += l.dados[i];
    }
    printf("%d %d %d\n", l.usados, l.capacidade, soma);
    l.dados = realloc(l.dados, 3 * sizeof(int));
    printf("%d %d %d\n", l.dados[0], l.dados[1], l.dados[2]);
    free(l.dados);

    char *nome = malloc(5);
    strcpy(nome, "rato");
    nome = realloc(nome, 9);
    strcat(nome, "eira");
    printf("%s\n", nome);
    free(nome);
    return 0;
}
