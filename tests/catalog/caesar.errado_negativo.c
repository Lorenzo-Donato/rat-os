/* Wrong: in C the remainder of a negative number is negative. */
#include <stdio.h>

int main(void)
{
    int n = ler(), k = ler();
    for (int i = 0; i < n; i++) printf("%d ", (ler() - 1 + k) % 26 + 1);
    printf("\n");
    return 0;
}
