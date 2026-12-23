#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *p = malloc(4 * sizeof(int));
    if (p == NULL) {
        return 1;
    }
    for (int i = 0; i < 4; i++) {
        p[i] = ler();
    }
    for (int i = 3; i >= 0; i--) {
        printf("%d ", p[i]);
    }
    printf("\n");
    free(p);
    return 0;
}
