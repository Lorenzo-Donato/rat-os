#include <stdio.h>
struct Pair { int a, b; };
union Box { int n; char bytes[4]; };

int twice(int x) { return 2*x; }
int apply(struct Pair p, int (*op)(int), union Box b, int k)
{
    p.a = op(p.a);
    b.n += k;
    return p.a + p.b + b.n;
}

struct Pair make(int a, int b) { struct Pair p = {a, b}; return p; }

int main(void)
{
    struct Pair p = {3, 5};
    union Box b = {7};
    printf("%d %d %d\n", apply(p, twice, b, 11), p.a, b.n);
    struct Pair q = make(4, 6);
    printf("%d %d\n", q.a, q.b);
    return 0;
}
