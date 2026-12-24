/* Half the exponent in each call. */
#include <stdio.h>

int power(int b, int e, int m)
{
    if (e == 0) return 1;
    int half = power(b, e / 2, m);
    int r = half * half % m;
    return e % 2 ? r * b % m : r;
}

int main(void)
{
    int b = ler(), e = ler(), m = ler();
    printf("%d\n", power(b % m, e, m));
    return 0;
}
