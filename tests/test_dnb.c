#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "core/dnb.h"

/* Five songs, five tempos: the soundtrack is synthesized, not sampled,
 * so it must be deterministic, distinct, audible and without clipping. */
void test_dnb(void)
{
    const int rate = 22050;
    CHECK(dnb_bpm(DNB_COUNT) == 0); /* past the last one */
    for (int i = 0; i < DNB_COUNT; i++) {
        CHECK(dnb_bpm((DnbSong)i) >= 150 && dnb_bpm((DnbSong)i) <= 180);
        for (int j = i + 1; j < DNB_COUNT; j++) {
            CHECK(dnb_bpm((DnbSong)i) != dnb_bpm((DnbSong)j));
            CHECK(dnb_frames(rate, (DnbSong)i) != dnb_frames(rate, (DnbSong)j));
        }
    }
    CHECK(dnb_frames(rate, DNB_TITLE) > dnb_frames(rate, DNB_BATTLE)); /* slower, longer */
    CHECK(dnb_frames(0, DNB_TITLE) == 0);

    int most = dnb_frames(rate, DNB_TITLE);
    int16_t *a = malloc((size_t)most * sizeof *a);
    int16_t *b = malloc((size_t)most * sizeof *b);
    CHECK(a != NULL && b != NULL);
    if (a == NULL || b == NULL) {
        free(a);
        free(b);
        return;
    }
    for (int song = 0; song < DNB_COUNT; song++) {
        int frames = dnb_frames(rate, (DnbSong)song);
        CHECK(frames % (DNB_BARS * 16) == 0);           /* whole 16th notes */
        CHECK(frames > rate * 9 && frames < rate * 13); /* ten to twelve seconds */
        CHECK(dnb_render(a, rate, (DnbSong)song, 7) == frames);
        CHECK(dnb_render(b, rate, (DnbSong)song, 7) == frames);
        CHECK(memcmp(a, b, (size_t)frames * sizeof *a) == 0); /* same seed, same music */
        CHECK(dnb_render(b, rate, (DnbSong)song, 8) == frames);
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
    }
    free(a);
    free(b);
}
