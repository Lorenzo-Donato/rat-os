/* Wrong: only tries the whole front and each building alone. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int low = v[0], high = v[0];
    for (int i = 1; i < n; i++) {
        if (v[i] < low) low = v[i];
        if (v[i] > high) high = v[i];
    }
    printf("%d\n", low * n > high ? low * n : high);
    return 0;
}
