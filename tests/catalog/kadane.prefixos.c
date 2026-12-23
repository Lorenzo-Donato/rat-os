/* Best difference between two prefix sums. */
#include <stdio.h>

int main(void)
{
    int n = ler(), sum = 0, low = 0, best = -100000;
    for (int i = 0; i < n; i++) {
        sum += ler();
        if (sum - low > best) best = sum - low;
        if (sum < low) low = sum;
    }
    printf("%d\n", best);
    return 0;
}
