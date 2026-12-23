/* Twice the sum of the different values, less the sum of all: right only if each repeats exactly twice. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int all = 0, different = 0;
    for (int i = 0; i < n; i++) {
        int seen = 0;
        for (int j = 0; j < i; j++) seen = seen || a[j] == a[i];
        if (!seen) different += a[i];
        all += a[i];
    }
    printf("%d\n", 2 * different - all);
    return 0;
}
