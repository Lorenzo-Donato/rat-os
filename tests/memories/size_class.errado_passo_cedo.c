#include "classes.h"

int classe(int bytes)
{
    int passo = 16;
    while (bytes > 4 * passo) {
        passo *= 2;
    }
    return (bytes + passo - 1) / passo * passo;
}
