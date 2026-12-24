/* Wrong: only adds. */
#include <stdio.h>

int main(void)
{
    int n = ler(), total = 0;
    for (int i = 0; i < n; i++) total += ler();
    printf("%d\n", total);
    return 0;
}
