#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int donos;
    int valor;
} Mapa;

Mapa *cria(int valor)
{
    Mapa *m = malloc(sizeof(Mapa));
    if (m != NULL) {
        m->donos = 1;
        m->valor = valor;
    }
    return m;
}

void solta(Mapa *m)
{
    m->donos--;
    if (m->donos == 0) {
        free(m);
    }
}

void troca(Mapa **lugar, Mapa *novo)
{
    if (*lugar == novo) {
        return;
    }
    solta(*lugar);
    novo->donos++;
    *lugar = novo;
}

int main(void)
{
    Mapa *mesa = cria(ler());
    if (mesa == NULL) {
        return 1;
    }
    if (ler() == 1) {
        troca(&mesa, mesa);
    } else {
        Mapa *outro = cria(2 * mesa->valor);
        if (outro != NULL) {
            troca(&mesa, outro);
            solta(outro);
        }
    }
    printf("%d\n", mesa->valor);
    solta(mesa);
    return 0;
}
