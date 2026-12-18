#include <stdio.h>
#include <stdlib.h>

/* Compiled and run by the packaged game: heap, pointers, loops. */
int main(void)
{
    int *v = malloc(10 * sizeof(int));
    int sum = 0;
    for (int i = 0; i < 10; i++) {
        v[i] = i + 1;
    }
    for (int i = 0; i < 10; i++) {
        sum += v[i];
    }
    free(v);
    printf("sum=%d\n", sum);
    return 3;
}
