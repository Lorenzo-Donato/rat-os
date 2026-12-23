/* No stack: crosses out neighbours that match until nothing changes. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int changed = 1;
    while (changed) {
        changed = 0;
        for (int i = 0; i + 1 < n; i++) {
            if (a[i] > 0 && a[i + 1] == -a[i]) {
                for (int k = i; k + 2 < n; k++) a[k] = a[k + 2];
                n -= 2;
                changed = 1;
                break;
            }
        }
    }
    printf("%d\n", n == 0);
    return 0;
}
