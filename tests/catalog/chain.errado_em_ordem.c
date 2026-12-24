/* Wrong: always from left to right. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int d[9];
    for (int i = 0; i <= n; i++) d[i] = ler();
    int cost = 0;
    for (int i = 2; i <= n; i++) cost += d[0] * d[i - 1] * d[i];
    printf("%d\n", cost);
    return 0;
}
