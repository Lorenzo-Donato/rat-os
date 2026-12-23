#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *v = malloc(24 * sizeof(int));
    int n = 0;
    for (int x = ler(); x != 0; x = ler()) {
        v[n++] = x;
    }
    printf("%d", n);
    for (int i = n - 1; i >= 0; i--) {
        printf(" %d", v[i]);
    }
    printf("\n");
    free(v);
    return 0;
}
