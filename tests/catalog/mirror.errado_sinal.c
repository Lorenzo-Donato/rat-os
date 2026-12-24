/* Wrong: reversing keeps the minus sign, and -121 passes. */
#include <stdio.h>

int main(void)
{
    int n = ler(), left = n, rev = 0;
    while (left != 0) {
        rev = rev * 10 + left % 10;
        left /= 10;
    }
    printf("%d\n", n == rev);
    return 0;
}
