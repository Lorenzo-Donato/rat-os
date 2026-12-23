#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *v = NULL;
    int usados = 0;
    int cabem = 0;
    int x = ler();
    while (x != 0) {
        if (usados == cabem) {
            cabem = cabem == 0 ? 1 : cabem * 2;
            int *maior = realloc(v, cabem * sizeof(int));
            if (maior == NULL) {
                free(v);
                return 1;
            }
            v = maior;
        }
        v[usados] = x;
        usados++;
        x = ler();
    }
    printf("%d", usados);
    for (int i = usados - 1; i >= 0; i--) {
        printf(" %d", v[i]);
    }
    printf("\n");
    free(v);
    return 0;
}
