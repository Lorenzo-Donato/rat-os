#include <stdio.h>

/* Assignments, ++ and -- used as values, and lists in a for. */

int proximo(int *onde)
{
    return (*onde)++;
}

int main(void)
{
    int v[8] = {5, 3, 8, 1, 9, 2};
    int n = 6;
    int pares[8];
    int q = 0;
    for (int i = 0; i < n; i++) {
        if (v[i] % 2 == 0) {
            pares[q++] = v[i];
        }
    }
    while (q > 0) {
        printf("%d ", pares[--q]);
    }
    printf("\n");
    for (int i = 0, j = n - 1; i < j; i++, j--) {
        int t = v[i];
        v[i] = v[j];
        v[j] = t;
    }
    int *p = v;
    int k = n;
    while (k-- > 0) {
        printf("%d ", *p++);
    }
    printf("\n");
    int a, b, c;
    a = b = c = 7;
    printf("%d %d %d\n", a, b, c);
    int lido;
    int conta = 0;
    int de_onde = 10;
    while ((lido = proximo(&de_onde)) != 15) {
        conta += lido;
    }
    printf("%d %d\n", conta, de_onde);
    int x = 4;
    int y = x++ + 10;
    int z = ++x * 2;
    printf("%d %d %d\n", x, y, z);
    printf("%d\n", (x += 5) > 10 ? x : -x);
    v[2]++;
    ++v[2];
    --*(v + 3);
    printf("%d %d %d\n", v[2], v[3], v[1] -= 4);
    int i;
    for (i = 0, k = 9; i < k; i += 2, --k) {
    }
    printf("%d %d\n", i, k);
    return 0;
}
