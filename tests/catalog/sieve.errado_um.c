/* Wrong: takes 1 for a prime. */
#include <stdio.h>

int main(void)
{
    int n = ler(), primes = 0;
    for (int k = 1; k <= n; k++) {
        int prime = 1;
        for (int d = 2; d * d <= k; d++) {
            if (k % d == 0) prime = 0;
        }
        primes += prime;
    }
    printf("%d\n", primes);
    return 0;
}
