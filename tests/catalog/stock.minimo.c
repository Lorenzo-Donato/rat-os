/* The lowest price so far, O(n). */
#include <stdio.h>

int main(void)
{
    int n = ler(), low = ler(), best = 0;
    for (int i = 1; i < n; i++) {
        int price = ler();
        if (price - low > best) best = price - low;
        if (price < low) low = price;
    }
    printf("%d\n", best);
    return 0;
}
