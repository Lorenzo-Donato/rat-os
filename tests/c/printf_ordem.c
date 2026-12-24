/* printf: every argument is computed before anything of the line comes
 * out, so what an argument prints by itself comes first. */
#include <stdio.h>

static int calls;

static int area(int w, int h)
{
    printf("%d by %d\n", w, h);
    calls++;
    return w * h;
}

int main(void)
{
    char name[4] = "abc";
    printf("area: %d tiles\n", area(3, 4));
    printf("[%s] %.1f %d%%\n", name, area(2, 5) / 4.0, 50);
    return calls;
}
