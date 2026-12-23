/* The highest wall on each side of every bar. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int water = 0;
    for (int i = 0; i < n; i++) {
        int left = 0, right = 0;
        for (int j = 0; j <= i; j++) if (a[j] > left) left = a[j];
        for (int j = i; j < n; j++) if (a[j] > right) right = a[j];
        water += (left < right ? left : right) - a[i];
    }
    printf("%d\n", water);
    return 0;
}
