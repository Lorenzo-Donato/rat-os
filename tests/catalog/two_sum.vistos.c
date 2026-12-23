/* One pass, remembering the last index of each value: finds the pair that ends first. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler();
    int a[24], where[256];
    for (int i = 0; i < 256; i++) where[i] = -1;
    for (int i = 0; i < n; i++) {
        a[i] = ler();
        int want = target - a[i] + 100;
        if (want >= 0 && want < 256 && where[want] >= 0) {
            printf("%d %d\n", where[want], i);
            return 0;
        }
        where[a[i] + 100] = i;
    }
    printf("-1 -1\n");
    return 0;
}
