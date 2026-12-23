#include "livres.h"

int primeiro(int *livres, int n, int bytes)
{
    for (int i = 0; i < n; i++) {
        if (livres[i] >= bytes) {
            return i;
        }
    }
    return -1;
}

int melhor(int *livres, int n, int bytes)
{
    int m = -1;
    for (int i = 0; i < n; i++) {
        if (livres[i] >= bytes && (m == -1 || livres[i] < livres[m])) {
            m = i;
        }
    }
    return m;
}
