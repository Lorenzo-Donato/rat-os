/* The position of the survivor, from 1 rat up to n. */
#include <stdio.h>

int main(void)
{
    int n = ler(), k = ler(), pos = 0;
    for (int m = 2; m <= n; m++) pos = (pos + k) % m;
    printf("%d\n", pos + 1);
    return 0;
}
