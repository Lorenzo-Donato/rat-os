/* From the end: the nearest index that is already known to arrive. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int goal = n - 1;
    for (int i = n - 2; i >= 0; i--) {
        if (i + a[i] >= goal) goal = i;
    }
    printf("%d\n", goal == 0);
    return 0;
}
