#include "core/cases.h"

#include <stdio.h>
#include <string.h>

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

int case_text(const MissionInput *in, int at, char *out)
{
    const int n = at < in->count ? in->v[at] : 0;
    int k = 0;
    for (; k < n && k < MISSION_INPUTS - 1 && at + 1 + k < in->count; k++) {
        out[k] = (char)in->v[at + 1 + k];
    }
    out[k] = 0;
    return at + 1 + n;
}

static void put_char(char c, char *out, size_t size)
{
    size_t used = strlen(out);
    if (used + 1 < size) {
        out[used] = c;
        out[used + 1] = 0;
    }
}

void case_line(int blanks, char c, int n, char *out, size_t size)
{
    for (int i = 0; i < blanks; i++) {
        put_char(' ', out, size);
    }
    for (int i = 0; i < n; i++) {
        put_char(c, out, size);
    }
    put_char('\n', out, size);
}

void case_canvas(const MissionInput *in, bool rows, bool columns, bool rat, char *out, size_t size)
{
    int h = (int)in->v[0];
    int w = (int)in->v[1];
    out[0] = 0;
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            bool wall = (rows && (i == 0 || i == h - 1)) || (columns && (j == 0 || j == w - 1));
            put_char(rat && i == in->v[2] && j == in->v[3] ? 'R' : wall ? '#' : '.', out, size);
        }
        put_char('\n', out, size);
    }
}

int case_drawn(int *seed, int limit)
{
    *seed = (*seed * 75 + 74) % 65537;
    return *seed % limit;
}

void maior_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{4, {3, 2, 9, 4}}, {3, {2, -7, -3}}, {2, {1, -5}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, case_pick(rng, 1, 20), -99, i % 2 == 0 ? 99 : -1);
    }
}

int largest(const int32_t *v, int n)
{
    int max = v[0];
    for (int i = 1; i < n; i++) {
        max = v[i] > max ? v[i] : max;
    }
    return max;
}
