/* Wrong: equal sums are not equal letters. */
#include <stdio.h>

int main(void)
{
    int n = ler(), sum = 0;
    for (int i = 0; i < n; i++) sum += ler();
    for (int i = 0; i < n; i++) sum -= ler();
    printf("%d\n", sum == 0);
    return 0;
}
