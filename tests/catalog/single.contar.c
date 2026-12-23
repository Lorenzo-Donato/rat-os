/* Counts each value. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int i = 0; i < n; i++) {
        int times = 0;
        for (int j = 0; j < n; j++) times += a[j] == a[i];
        if (times == 1) {
            printf("%d\n", a[i]);
            return 0;
        }
    }
    return 0;
}
