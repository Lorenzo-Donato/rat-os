/* Crossing out multiples, O(n log log n). */
#include <stdio.h>

int main(void)
{
    int n = ler(), primes = 0;
    int crossed[201] = {0};
    for (int p = 2; p <= n; p++) {
        if (crossed[p]) continue;
        primes++;
        for (int k = p * p; k <= n; k += p) crossed[k] = 1;
    }
    printf("%d\n", primes);
    return 0;
}
