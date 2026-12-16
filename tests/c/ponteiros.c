#include <stdio.h>

void aponta(int **onde, int *alvo) { *onde = alvo; }

int main(void)
{
    int grade[4] = {1, 2, 3, 4};
    int *linhas[2];
    linhas[0] = grade;
    linhas[1] = grade + 2;
    linhas[1][1] = 40;
    int *p = NULL;
    aponta(&p, &grade[1]);
    *p += 5;
    *(p + 1) = *p * 2;
    printf("%d %d %d %d\n", grade[0], grade[1], grade[2], grade[3]);
    printf("%d %d %d\n", p - grade, p == linhas[0] + 1, *linhas[0]);
    return **linhas;
}
