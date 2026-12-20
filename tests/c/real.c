#include <stdio.h>
struct Sample { float x; double weight; };
double scale(double x, float y) { return x * y; }
double combine(struct Sample s, double (*op)(double, float))
{
    return op(s.weight, s.x);
}

int main(void)
{
    struct Sample s = {1.25f, 4.0};
    double v[3] = {.25, 0.5, 1e-2};
    double total = combine(s, scale);
    for (int i = 0; i < 3; i++) total += v[i];
    float f = 16777216.0f;
    f += 1.0f;
    printf("%.4f %.1f %d %d\n", total, f, (int)total, 0.5 && total > 5.0);
    return 0;
}
