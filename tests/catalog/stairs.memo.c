/* Recursion that remembers. */
#include <stdio.h>

int memo[40];

int ways(int n)
{
    if (n <= 1) return 1;
    if (memo[n] == 0) memo[n] = ways(n - 1) + ways(n - 2);
    return memo[n];
}

int main(void)
{
    printf("%d\n", ways(ler()));
    return 0;
}
