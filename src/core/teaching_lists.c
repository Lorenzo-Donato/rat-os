/* Sums and orders that the slips of several missions need. */
#include "core/teaching_lists.h"

int sum_of(const int32_t *v, int n)
{
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += v[i];
    }
    return sum;
}

int count_above(const int32_t *v, int n, int limit)
{
    int count = 0;
    for (int i = 0; i < n; i++) {
        count += v[i] > limit;
    }
    return count;
}

/* The largest of start and the n values, or the smallest with sign -1. */
int extreme_of(const int32_t *v, int n, int start, int sign)
{
    int best = start;
    for (int i = 0; i < n; i++) {
        best = v[i] * sign > best * sign ? v[i] : best;
    }
    return best;
}

void sort_passes(int32_t *v, int n, int passes, int sign)
{
    for (int p = 0; p < passes; p++) {
        for (int i = 0; i + 1 < n; i++) {
            if (v[i] * sign > v[i + 1] * sign) {
                int32_t t = v[i];
                v[i] = v[i + 1];
                v[i + 1] = t;
            }
        }
    }
}
