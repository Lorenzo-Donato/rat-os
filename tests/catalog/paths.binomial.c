/* The closed form, multiplied and divided as it goes. */
#include <stdio.h>

int main(void)
{
    int m = ler(), n = ler(), ways = 1;
    for (int k = 1; k < n; k++) ways = ways * (m - 1 + k) / k;
    printf("%d\n", ways);
    return 0;
}
