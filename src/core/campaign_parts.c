#include "core/campaign_parts.h"

#include <stdio.h>

int32_t case_pick(uint32_t *rng, int32_t lo, int32_t hi)
{
    *rng ^= *rng << 13;
    *rng ^= *rng >> 17;
    *rng ^= *rng << 5;
    return lo + (int32_t)(*rng % (uint32_t)(hi - lo + 1));
}

void case_add(MissionInput *in, int32_t v)
{
    in->v[in->count++] = v;
}

void case_list(MissionInput *in, uint32_t *rng, int n, int32_t lo, int32_t hi)
{
    case_add(in, n);
    for (int i = 0; i < n; i++) {
        case_add(in, case_pick(rng, lo, hi));
    }
}

bool case_fixed(const Fixed *list, int n, int i, MissionInput *in)
{
    if (i >= n) {
        return false;
    }
    for (int k = 0; k < list[i].count; k++) {
        case_add(in, list[i].v[k]);
    }
    return true;
}

void case_print(const int32_t *v, int n, char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    for (int i = 0; i < n; i++) {
        used += (size_t)snprintf(out + used, size - used, "%d ", (int)v[i]);
    }
    snprintf(out + used, size - used, "\n");
}
