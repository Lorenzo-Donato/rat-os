#include <stdio.h>

/* break, continue, do/while, ?: and puts, alone and nested. */

int primeiro_multiplo(int v, int limite)
{
    for (int i = 1; i <= limite; i++) {
        if (i % v != 0) {
            continue;
        }
        return i;
    }
    return -1;
}

int conta(int n)
{
    int total = 0;
    while (1) {
        if (n == 0) {
            break;
        }
        n = n % 2 == 0 ? n / 2 : n - 1;
        total++;
    }
    return total;
}

int main(void)
{
    int soma = 0;
    for (int i = 0; i < 10; i++) {
        for (int k = 0; k < 10; k++) {
            if (k > i) {
                break;
            }
            if ((i + k) % 3 == 0) {
                continue;
            }
            soma += k;
        }
    }
    printf("%d\n", soma);
    int x = 100;
    do {
        x = x - 7;
        if (x < 50) {
            continue; /* still checks the condition */
        }
        if (x == 51) {
            puts("cinquenta e um, 100% certo");
        }
    } while (x > 20);
    printf("%d\n", x);
    do printf("uma vez\n"); while (0);
    int a = 3, b = 9;
    int *maior = a > b ? &a : &b;
    *maior = 0;
    printf("%d %d %d\n", a, b, a > 0 ? b > 0 ? 1 : 2 : 3);
    printf("%d %d %d\n", primeiro_multiplo(7, 50), primeiro_multiplo(60, 50), conta(1000));
    int i = 0;
    for (;;) {
        int dobro = i * 2;
        if (dobro > 10) break;
        i++;
    }
    printf("%d\n", i);
    return soma % 100;
}
