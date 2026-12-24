/* Looks for the cut in the shorter line, O(log n). */
#include <stdio.h>

int main(void)
{
    int la = ler(), lb = ler();
    int a[10], b[10];
    for (int i = 0; i < la; i++) a[i] = ler();
    for (int i = 0; i < lb; i++) b[i] = ler();
    int *s = la <= lb ? a : b, *l = la <= lb ? b : a;
    int ns = la <= lb ? la : lb, nl = la + lb - ns;
    int half = (la + lb + 1) / 2, lo = 0, hi = ns;
    while (lo < hi) {
        int cut = (lo + hi) / 2;
        if (s[cut] < l[half - cut - 1]) lo = cut + 1;
        else hi = cut;
    }
    int other = half - lo;
    int left = -1000, right = 1000;
    if (lo > 0) left = s[lo - 1];
    if (other > 0 && l[other - 1] > left) left = l[other - 1];
    if (lo < ns) right = s[lo];
    if (other < nl && l[other] < right) right = l[other];
    printf("%d\n", (la + lb) % 2 == 1 ? 2 * left : left + right);
    return 0;
}
