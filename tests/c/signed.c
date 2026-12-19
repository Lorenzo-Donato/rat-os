#include <stdio.h>

int main(void)
{
    signed int v[3] = {-3, 2, 5};
    signed *p = v;
    printf("%d %d %d\n", *p + 1, *(p + 1), p[2]);
    return 0;
}
