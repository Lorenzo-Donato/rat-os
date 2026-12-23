/* Wrong: the capacity goes up, so an item can be taken again. */
#include <stdio.h>

int main(void)
{
    int n = ler(), room = ler();
    int best[32] = {0};
    for (int i = 0; i < n; i++) {
        int w = ler(), v = ler();
        for (int c = w; c <= room; c++) {
            if (best[c - w] + v > best[c]) best[c] = best[c - w] + v;
        }
    }
    printf("%d\n", best[room]);
    return 0;
}
