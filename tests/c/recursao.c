#include <stdio.h>


int fib(int n)
{
    if (n < 2) {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

int mdc(int a, int b)
{
    if (b == 0) {
        return a;
    }
    return mdc(b, a % b);
}

int main(void)
{
    printf("%d %d\n", fib(12), mdc(84, 36));
    return 0;
}
