/* Compares the numbers digit by digit in base 2. */
#include <stdio.h>

int main(void)
{
    int a = ler(), b = ler(), bits = 0;
    while (a > 0 || b > 0) {
        if (a % 2 != b % 2) bits++;
        a /= 2;
        b /= 2;
    }
    printf("%d\n", bits);
    return 0;
}
