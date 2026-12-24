/* XOR of all badges and all places. */
#include <stdio.h>

int main(void)
{
    int n = ler(), x = n;
    for (int i = 0; i < n; i++) x ^= i ^ ler();
    printf("%d\n", x);
    return 0;
}
