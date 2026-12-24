/* One sack at a time. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int size[6] = {50, 20, 10, 5, 2, 1};
    for (int i = 0; i < 6; i++) {
        int used = 0;
        while (n >= size[i]) {
            n -= size[i];
            used++;
        }
        printf("%d ", used);
    }
    printf("\n");
    return 0;
}
