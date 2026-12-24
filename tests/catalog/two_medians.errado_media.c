/* Wrong: the median of both is not the mean of the medians. */
#include <stdio.h>

int main(void)
{
    int la = ler(), lb = ler();
    int a[10], b[10];
    for (int i = 0; i < la; i++) a[i] = ler();
    for (int i = 0; i < lb; i++) b[i] = ler();
    int ma = la > 0 ? a[(la - 1) / 2] + a[la / 2] : 0;
    int mb = lb > 0 ? b[(lb - 1) / 2] + b[lb / 2] : 0;
    if (la == 0) ma = mb;
    if (lb == 0) mb = ma;
    printf("%d\n", (ma + mb) / 2);
    return 0;
}
