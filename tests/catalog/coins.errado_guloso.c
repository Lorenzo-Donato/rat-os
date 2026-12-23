/* Wrong: greedy, always the largest coin that fits. */
#include <stdio.h>

int main(void)
{
    int n = ler(), amount = ler(), used = 0;
    int coin[16];
    for (int i = 0; i < n; i++) coin[i] = ler();
    while (amount > 0) {
        int best = 0;
        for (int i = 0; i < n; i++) {
            if (coin[i] <= amount && coin[i] > best) best = coin[i];
        }
        if (best == 0) {
            printf("-1\n");
            return 0;
        }
        amount -= best;
        used++;
    }
    printf("%d\n", used);
    return 0;
}
