#include <stdio.h>

int triple(int x) { return x * 3; }
int next(int x) { return x + 1; }
void show(int x) { printf("%d\n", x); }
int (*chosen)(int) = triple;

int main(void)
{
    int (*op)(int) = &triple;
    void (*const display)(int) = show;
    for (int i = 0; i < 4; i++) {
        if (i == 2) op = next;
        display(op(i));
    }
    show(chosen(3));
    chosen = next;
    show(chosen(3));
    return 0;
}
