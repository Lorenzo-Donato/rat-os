/* Fixes the key once, then a comparison is enough. */
#include <stdio.h>

int main(void)
{
    int n = ler(), k = ler();
    while (k < 0) k += 26;
    k %= 26;
    for (int i = 0; i < n; i++) {
        int letter = ler() + k;
        if (letter > 26) letter -= 26;
        printf("%d ", letter);
    }
    printf("\n");
    return 0;
}
