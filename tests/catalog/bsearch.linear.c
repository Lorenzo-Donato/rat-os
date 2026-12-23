/* Straight search: slower, and right. */
#include <stdio.h>

int main(void)
{
    int n = ler(), target = ler(), at = -1;
    for (int i = 0; i < n; i++) {
        if (ler() == target) at = i;
    }
    printf("%d\n", at);
    return 0;
}
