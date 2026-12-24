/* Wrong: forgets the diagonals. */
#include <stdio.h>

int main(void)
{
    int n = ler(), ways = 1;
    for (int i = 2; i <= n; i++) ways *= i;
    printf("%d\n", ways);
    return 0;
}
