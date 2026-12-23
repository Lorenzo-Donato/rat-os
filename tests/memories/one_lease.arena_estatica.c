#include <stdio.h>
#include <stdlib.h>

struct No {
    int valor;
    struct No *prox;
};

static char area[256];
static int usado = 0;

void *arena_alloc(int bytes)
{
    if (usado + bytes > 256) {
        return NULL;
    }
    void *p = area + usado;
    usado += bytes;
    return p;
}

int main(void)
{
    int n = ler();
    struct No *lista = NULL;
    for (int i = 0; i < n; i++) {
        struct No *novo = arena_alloc(sizeof(struct No));
        if (novo == NULL) {
            return 1;
        }
        novo->valor = ler();
        novo->prox = lista;
        lista = novo;
    }
    for (struct No *p = lista; p != NULL; p = p->prox) {
        printf("%d ", p->valor);
    }
    printf("\n");
    usado = 0;
    return 0;
}
