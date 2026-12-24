#include <stdarg.h>
#include <stdio.h>

static int sum(int n, ...)
{
    va_list ap;
    int s = 0;
    va_start(ap, n);
    for (int i = 0; i < n; i++) s += va_arg(ap, int);
    va_end(ap);
    return s;
}

static void show(const char *types, ...)
{
    va_list ap, again;
    va_start(ap, types);
    va_copy(again, ap);
    for (const char *p = types; *p != 0; p++) {
        if (*p == 'd') printf("[%d]", va_arg(ap, int));
        else if (*p == 'f') printf("[%.2f]", va_arg(ap, double));
        else if (*p == 's') printf("[%s]", va_arg(ap, char *));
        else if (*p == 'u') printf("[%u]", va_arg(ap, unsigned));
    }
    va_end(ap);
    if (types[0] == 'd') printf(" first %d", va_arg(again, int));
    va_end(again);
    printf("\n");
}

int main(void)
{
    char c = 7;
    float f = 1.5f;
    void (*log)(const char *, ...) = show;
    printf("%d %d %d\n", sum(0), sum(1, 5), sum(4, 1, 2, 3, sum(2, 10, 20)));
    show("dsf", c, "rat", f);
    log("fu", 2.25, 4000000000u);
    show("");
    return 0;
}
