/* Division and remainder. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int size[6] = {50, 20, 10, 5, 2, 1};
    for (int i = 0; i < 6; i++) {
        printf("%d ", n / size[i]);
        n %= size[i];
    }
    printf("\n");
    return 0;
}
