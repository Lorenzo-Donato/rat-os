#ifndef RATOS_TEACHING_LISTS_H
#define RATOS_TEACHING_LISTS_H

#include <stddef.h>
#include <stdint.h>

/* Sums and orders that the slips of several missions need. */
int sum_of(const int32_t *v, int n);
int count_above(const int32_t *v, int n, int limit);
int extreme_of(const int32_t *v, int n, int start, int sign);
void sort_passes(int32_t *v, int n, int passes, int sign);
void reversed(const int32_t *v, int n, int32_t *out);

#endif
