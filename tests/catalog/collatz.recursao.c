/* Counting on the way back from the calls. */
#include <stdio.h>

int steps(int n)
{
    if (n == 1) return 0;
    return 1 + steps(n % 2 ? 3 * n + 1 : n / 2);
}

int main(void)
{
    printf("%d\n", steps(ler()));
    return 0;
}
