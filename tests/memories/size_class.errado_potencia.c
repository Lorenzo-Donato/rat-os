#include "classes.h"

int classe(int bytes)
{
    int c = 16;
    while (c < bytes) {
        c *= 2;
    }
    return c;
}
