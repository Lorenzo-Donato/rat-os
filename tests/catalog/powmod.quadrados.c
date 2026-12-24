/* Squaring, O(log e). */
#include <stdio.h>

int main(void)
{
    int b = ler(), e = ler(), m = ler(), r = 1;
    b %= m;
    while (e > 0) {
        if (e % 2 == 1) r = r * b % m;
        b = b * b % m;
        e /= 2;
    }
    printf("%d\n", r);
    return 0;
}
