/* Which sums can be made, one box at a time. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int sum = 0;
    int can[106] = {0};
    for (int i = 0; i < n; i++) sum += v[i];
    if (sum % 2 == 1) {
        printf("0\n");
        return 0;
    }
    int half = sum / 2;
    can[0] = 1;
    for (int i = 0; i < n; i++) {
        for (int s = half; s >= v[i]; s--) {
            if (can[s - v[i]]) can[s] = 1;
        }
    }
    printf("%d\n", can[half]);
    return 0;
}
