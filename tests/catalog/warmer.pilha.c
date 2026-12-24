/* A stack of the days still waiting. */
#include <stdio.h>

int main(void)
{
    int n = ler();
    int v[24];
    for (int i = 0; i < n; i++) v[i] = ler();
    int wait[24] = {0}, stack[24];
    int top = 0;
    for (int i = 0; i < n; i++) {
        while (top > 0 && v[stack[top - 1]] < v[i]) {
            top--;
            wait[stack[top]] = i - stack[top];
        }
        stack[top++] = i;
    }
    for (int i = 0; i < n; i++) printf("%d ", wait[i]);
    printf("\n");
    return 0;
}
