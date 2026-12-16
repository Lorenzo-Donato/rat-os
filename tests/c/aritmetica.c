#include <stdio.h>

int main(void)
{
    int a = -7, b = 3;
    printf("%d %d %d %d\n", a / b, a % b, -a / b, a * b - b);
    printf("%d %d %d\n", 1 + 2 * 3 - 4 / 2 % 3, (1 + 2) * 3, 10 - 4 - 3);
    printf("%d %d %d %d\n", a < b, a <= -7, b >= 4, 1 < 2 == 1);
    printf("%d %d %d\n", !a, !0, -(-5));
    printf("%d %d\n", a != 0 && b / a == 0, 0 || 0);
    int max = 2147483647;
    printf("%d\n", max + 1);
    a += 10; a -= 1; a *= 5; a /= 3; a %= 4;
    a++; --a;
    return a;
}
