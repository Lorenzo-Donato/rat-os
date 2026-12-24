#include "mapa.h"

char segmento(const Faixa *mapa, int n, int endereco)
{
    for (int i = 0; i < n; i++) {
        if (endereco >= mapa[i].inicio) {
            return mapa[i].letra;
        }
    }
    return '?';
}
