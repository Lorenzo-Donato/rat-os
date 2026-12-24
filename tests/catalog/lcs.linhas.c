/* Two rows of the table. */
#include <stdio.h>

int main(void)
{
    int la = ler(), lb = ler();
    int a[10], b[10];
    for (int i = 0; i < la; i++) a[i] = ler();
    for (int i = 0; i < lb; i++) b[i] = ler();
    int row[11] = {0};
    for (int i = 0; i < la; i++) {
        int corner = 0;
        for (int j = 0; j < lb; j++) {
            int above = row[j + 1];
            if (a[i] == b[j]) row[j + 1] = corner + 1;
            else if (row[j] > above) row[j + 1] = row[j];
            corner = above;
        }
    }
    printf("%d\n", row[lb]);
    return 0;
}
