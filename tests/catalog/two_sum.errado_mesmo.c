/* Wrong: may use one element twice. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    for (int i = 0; i < n; i++) {
        for (int j = i; j < n; j++) {
            if (a[i] + a[j] == target) {
                printf("%d %d\n", i, j);
                return 0;
            }
        }
    }
    printf("-1 -1\n");
    return 0;
}
