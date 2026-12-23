/* Counts equal prefix sums. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler();
    int prefix[25] = {0};
    int found = 0;
    for (int i = 1; i <= n; i++) {
        prefix[i] = prefix[i - 1] + ler();
        for (int j = 0; j < i; j++) found += prefix[i] - prefix[j] == target;
    }
    printf("%d\n", found);
    return 0;
}
