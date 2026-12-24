#include <stdio.h>
#include <stdlib.h>

/* the cleanup at the end of a function */
int soma(int n)
{
    int total = -1;
    int *a = NULL;
    int *b = NULL;
    a = malloc(sizeof(int) * 4);
    if (a == NULL || n > 4) goto fim;
    b = malloc(sizeof(int) * 4);
    if (b == NULL) goto fim;
    total = 0;
    for (int i = 0; i < n; i++) {
        a[i] = i;
        b[i] = 2 * i;
        total += a[i] + b[i];
    }
fim:
    free(b);
    free(a);
    return total;
}

/* out of two loops at once */
int acha(int m[][3], int alvo)
{
    int y, x;
    for (y = 0; y < 3; y++) {
        for (x = 0; x < 3; x++) {
            if (m[y][x] == alvo) goto achou;
        }
    }
    return -1;
achou:
    return y * 10 + x;
}

/* backwards: a loop made by hand, with a variable that keeps its value */
int volta(void)
{
    int i = 0;
de_novo:
    if (i == 1) goto usa;
    int v;
    v = 7;
    i++;
    goto de_novo;
usa:
    return v;
}

/* into the middle of statements */
void entra(int n)
{
    int i = 0;
    if (n == 0) goto no_for;
    if (n == 1) goto no_else;
    if (n == 2) goto no_switch;
    if (n == 3) goto no_do;
    while (i < 2) {
        printf("w%d ", i);
        if (n == 5) {
    no_bloco:
            printf("b ");
        }
        i++;
    }
    if (n == 4) { n = 6; goto no_bloco; }
    for (i = 0; i < 3; i++) {
        printf("f");
    no_for:
        printf("%d ", i);
    }
    if (n > 100) {
        printf("nunca ");
    } else {
        printf("else ");
    no_else:
        printf("resto ");
    }
    switch (n) {
    case 9:
        printf("nove ");
    no_switch:
        printf("dentro ");
        break;
    case 0:
        printf("zero ");
        break;
    default:
        printf("outro ");
    }
    do {
        printf("do ");
    no_do:
        i++;
    } while (i < 5);
    printf("%d\n", i);
}

/* a label and a variable may share a name; jumps between if and else */
int pingue(int n)
{
    int salto = 0;
salto:
    if (n > 0) {
        n--;
        goto lado;
    } else {
        return salto;
    lado:
        salto += 2;
    }
    goto salto;
}

int main(void)
{
    int m[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};
    int escolha = 1;
    printf("%d %d\n", soma(4), soma(9));
    printf("%d %d\n", acha(m, 6), acha(m, 42));
    printf("%d\n", volta());
    for (int n = 0; n < 6; n++) {
        entra(n);
    }
    printf("%d\n", pingue(5));
    for (int i = 0; i < 3; i++) {
        int k = i;
    a: b:
        if (k > 2) goto depois;
        k++;
        if (k % 2) goto a;
        goto b;
    depois:;
        printf("%d ", k);
    }
    switch (escolha) {
    case 0:;
        int v[2];
        break;
    case 1:
        v[0] = 3;
        v[1] = v[0] + 1;
        printf("%d\n", v[1]);
    }
    return 0;
}
