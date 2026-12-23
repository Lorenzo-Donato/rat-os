/* The fewest jumps to each index. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int a[24];
    for (int i = 0; i < n; i++) a[i] = ler();
    int least[24];
    least[0] = 0;
    for (int i = 1; i < n; i++) {
        least[i] = 1000;
        for (int j = 0; j < i; j++) {
            if (j + a[j] >= i && least[j] + 1 < least[i]) least[i] = least[j] + 1;
        }
    }
    printf("%d\n", least[n - 1]);
    return 0;
}
