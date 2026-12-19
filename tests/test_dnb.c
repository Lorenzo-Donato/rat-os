#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "core/dnb.h"

/* The soundtrack is synthesized, not sampled: it must be deterministic,
 * audible, on the grid and without a seam or clipping. */
void test_dnb(void)
{
    const int rate = 22050;
    int frames = dnb_frames(rate);
    CHECK(frames % (DNB_BARS * 16) == 0);             /* whole 16th notes */
    CHECK(frames > rate * 10 && frames < rate * 12);  /* about 11 seconds */
    CHECK(dnb_frames(48000) > frames);                /* a higher rate takes more samples */

    int16_t *a = malloc((size_t)frames * sizeof *a);
    int16_t *b = malloc((size_t)frames * sizeof *b);
    CHECK(a != NULL && b != NULL);
    if (a == NULL || b == NULL) {
        free(a);
        free(b);
        return;
    }
    CHECK(dnb_render(a, rate, 7) == frames);
    CHECK(dnb_render(b, rate, 7) == frames);
    CHECK(memcmp(a, b, (size_t)frames * sizeof *a) == 0); /* same seed, same loop */
    CHECK(dnb_render(b, rate, 8) == frames);
    CHECK(memcmp(a, b, (size_t)frames * sizeof *a) != 0); /* another seed, another take */

    int peak = 0;
    long long sum = 0;
    for (int i = 0; i < frames; i++) {
        int v = a[i] < 0 ? -a[i] : a[i];
        if (v > peak) {
            peak = v;
        }
        sum += v;
    }
    CHECK(peak > 20000 && peak <= 32767); /* normalized, not clipped */
    CHECK(sum / frames > 300);            /* not silence */
    free(a);
    free(b);
}
