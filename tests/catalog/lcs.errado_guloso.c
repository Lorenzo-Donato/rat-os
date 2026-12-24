/* Wrong: takes the first match it finds. */
#include <stdio.h>

int main(void)
{
    int la = ler(), lb = ler();
    int a[10], b[10];
    for (int i = 0; i < la; i++) a[i] = ler();
    for (int i = 0; i < lb; i++) b[i] = ler();
    int j = 0, common = 0;
    for (int i = 0; i < la; i++) {
        for (int k = j; k < lb; k++) {
            if (a[i] == b[k]) {
                common++;
                j = k + 1;
                break;
            }
        }
    }
    printf("%d\n", common);
    return 0;
}
