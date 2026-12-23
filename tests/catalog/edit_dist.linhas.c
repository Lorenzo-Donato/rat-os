/* Two rows instead of the table. */
#include <stdio.h>

int main(void)
{
    int la = ler(), lb = ler();
    int a[16], b[16], before[17], now[17];
    for (int i = 0; i < la; i++) a[i] = ler();
    for (int i = 0; i < lb; i++) b[i] = ler();
    for (int j = 0; j <= lb; j++) before[j] = j;
    for (int i = 1; i <= la; i++) {
        now[0] = i;
        for (int j = 1; j <= lb; j++) {
            int best = before[j - 1] + (a[i - 1] != b[j - 1]);
            if (before[j] + 1 < best) best = before[j] + 1;
            if (now[j - 1] + 1 < best) best = now[j - 1] + 1;
            now[j] = best;
        }
        for (int j = 0; j <= lb; j++) before[j] = now[j];
    }
    printf("%d\n", before[lb]);
    return 0;
}
