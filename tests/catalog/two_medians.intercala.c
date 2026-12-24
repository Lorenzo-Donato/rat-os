/* Merges up to the middle. */
#include <stdio.h>

int main(void)
{
    int la = ler(), lb = ler();
    int a[10], b[10];
    for (int i = 0; i < la; i++) a[i] = ler();
    for (int i = 0; i < lb; i++) b[i] = ler();
    int n = la + lb, i = 0, j = 0, before = 0, now = 0;
    for (int k = 0; k <= n / 2; k++) {
        before = now;
        if (j >= lb || (i < la && a[i] <= b[j])) now = a[i++];
        else now = b[j++];
    }
    printf("%d\n", n % 2 == 1 ? 2 * now : before + now);
    return 0;
}
