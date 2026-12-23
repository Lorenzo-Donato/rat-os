#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int p[4];
    for (int i = 0; i < 4; i++) {
        p[i] = ler();
    }
    for (int i = 3; i >= 0; i--) {
        printf("%d ", p[i]);
    }
    printf("\n");
    return 0;
}
