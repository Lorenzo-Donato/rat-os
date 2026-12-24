/* Wrong: a day just as warm is not a warmer one. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    for (int i = 0; i < n; i++) {
        int wait = 0;
        for (int j = i + 1; j < n && wait == 0; j++) {
            if (v[j] >= v[i]) wait = j - i;
        }
        printf("%d ", wait);
    }
    printf("\n");
    return 0;
}
