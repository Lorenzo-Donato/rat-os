#include "arquivo.h"

int decodifica(const char *arquivo, int *valores)
{
    int grande = arquivo[0] == 'M' && arquivo[1] == 'M';
    if (!grande && (arquivo[0] != 'I' || arquivo[1] != 'I')) {
        return -1;
    }
    int n = arquivo[2];
    const char *p = arquivo + 3;
    for (int i = 0; i < n; i++) {
        unsigned int v = 0;
        for (int k = 0; k < 4; k++) {
            int byte = p[grande ? k : 3 - k] & 255;
            v = v << 8 | byte;
        }
        valores[i] = (int)v;
        p += 4;
    }
    return n;
}
