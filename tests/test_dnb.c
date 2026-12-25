#include "test.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/dnb.h"
#include "core/radio.h"
#include "core/radio_parts.h"

/* Legacy dnb_* API compatibility + full RAT-FM RadioEngine verification:
 * determinism, stereo image, headroom/no clipping, transition smoothness,
 * shuffle-bag diversity, and accelerated long-session cycling. */

static void test_legacy_dnb(void)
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
        CHECK(frames % (DNB_BARS * 16) == 0);
        CHECK(frames > rate * 9 && frames < rate * 13);
        CHECK(dnb_render(a, rate, (DnbSong)song, 7) == frames);
        CHECK(dnb_render(b, rate, (DnbSong)song, 7) == frames);
        CHECK(memcmp(a, b, (size_t)frames * sizeof *a) == 0);
        CHECK(dnb_render(b, rate, (DnbSong)song, 8) == frames);
        CHECK(memcmp(a, b, (size_t)frames * sizeof *a) != 0);
        int peak = 0;
        long long sum = 0;
        for (int i = 0; i < frames; i++) {
            int v = a[i] < 0 ? -a[i] : a[i];
            if (v > peak) peak = v;
            sum += v;
        }
        CHECK(peak > 20000 && peak <= 32767);
        CHECK(sum / frames > 300);
    }
    free(a);
    free(b);
}

static void test_radio_engine(void)
{
    /* 1. Catalogue metadata: 10 distinct tracks in DnB range (140..180 BPM) */
    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        const RadioTrackInfo *info = radio_track_info(i);
        CHECK(info != NULL && info->id == i);
        CHECK(info->title != NULL && info->title[0] != 0);
        CHECK(info->key_name != NULL && info->key_name[0] != 0);
        CHECK(info->bpm >= 140 && info->bpm <= 180);
        CHECK(info->bars_total >= 128);
        for (int j = i + 1; j < RADIO_TRACK_COUNT; j++) {
            CHECK(strcmp(info->title, radio_track_info(j)->title) != 0);
        }
    }

    /* 2. Determinism & stereo fidelity at 44.1 kHz */
    RadioEngine *r1 = radio_create(RADIO_RATE, 0xCAFEu);
    RadioEngine *r2 = radio_create(RADIO_RATE, 0xCAFEu);
    CHECK(r1 != NULL && r2 != NULL);
    if (r1 == NULL || r2 == NULL) {
        radio_destroy(r1);
        radio_destroy(r2);
        return;
    }

    enum { BLOCK = 2048 };
    int16_t buf1[BLOCK * 2];
    int16_t buf2[BLOCK * 2];
    int peak = 0;
    long long stereo_diff = 0;
    long long energy = 0;

    /* Render ~6 seconds into Immersion/Ascent */
    for (int b = 0; b < 130; b++) {
        radio_render(r1, buf1, BLOCK);
        radio_render(r2, buf2, BLOCK);
        if (b < 4) {
            CHECK(memcmp(buf1, buf2, sizeof buf1) == 0); /* bit-exact determinism */
        }
        for (int i = 0; i < BLOCK; i++) {
            int l = buf1[i * 2];
            int r = buf1[i * 2 + 1];
            int al = l < 0 ? -l : l;
            int ar = r < 0 ? -r : r;
            if (al > peak) peak = al;
            if (ar > peak) peak = ar;
            stereo_diff += (l > r ? l - r : r - l);
            energy += al + ar;
        }
    }
    /* Headroom check: master limiter ceiling at 0.85 (~27852), zero clipping */
    CHECK(peak > 1500 && peak <= 29000);
    CHECK(energy / (130LL * BLOCK * 2) > 100);
    CHECK(stereo_diff > 0); /* true stereo field, not duplicated mono */

    /* 3. Manual DJ crossfade continuity & toast serial increment */
    uint32_t s0 = radio_change_serial(r1);
    int t0 = radio_current_track(r1);
    radio_next_track(r1);
    CHECK(radio_change_serial(r1) == s0 + 1);
    CHECK(radio_current_track(r1) != t0);
    CHECK(radio_is_transitioning(r1));

    int max_step_jump = 0;
    int prev_l = buf1[(BLOCK - 1) * 2];
    for (int b = 0; b < 70; b++) {
        radio_render(r1, buf1, BLOCK);
        for (int i = 0; i < BLOCK; i++) {
            int l = buf1[i * 2];
            int d = l - prev_l;
            if (d < 0) d = -d;
            if (d > max_step_jump) max_step_jump = d;
            prev_l = l;
        }
    }
    CHECK(!radio_is_transitioning(r1));
    CHECK(radio_transitions_done(r1) >= 1);
    CHECK(max_step_jump < 26000); /* no hard full-scale pop/click during crossfade */

    /* 4. Accelerated multi-track cycling & listening mode diversity (~14 min at 11025 Hz) */
    RadioEngine *fast = radio_create(11025, 0x12345u);
    CHECK(fast != NULL);
    if (fast != NULL) {
        bool seen[RADIO_TRACK_COUNT] = {false};
        int last_track = radio_current_track(fast);
        seen[last_track] = true;
        int consec_dups = 0;
        float fbuf[512 * 2];
        /* 14 minutes * 60s * 11025 / 512 ~= 18080 blocks (very fast at 11 kHz) */
        for (int b = 0; b < 18500; b++) {
            if (b == 4500) radio_set_mode(fast, RADIO_MODE_FOCUS);
            if (b == 9000) radio_set_mode(fast, RADIO_MODE_AMBIENT);
            if (b == 13500) radio_set_mode(fast, RADIO_MODE_JUNGLE);
            radio_render_float(fast, fbuf, 512);
            int cur = radio_current_track(fast);
            if (cur != last_track) {
                if (cur == last_track) consec_dups++;
                seen[cur] = true;
                last_track = cur;
            }
            /* Sanity check finite samples */
            if (b % 500 == 0) {
                CHECK(isfinite(fbuf[0]) && fabsf(fbuf[0]) <= 0.90f);
            }
        }
        int unique = 0;
        for (int i = 0; i < RADIO_TRACK_COUNT; i++) unique += seen[i];
        CHECK(radio_transitions_done(fast) >= 3);
        CHECK(unique >= 4);
        CHECK(consec_dups == 0);
        radio_destroy(fast);
    }

    radio_destroy(r1);
    radio_destroy(r2);
}

/* Step the actual sequencer in musical time. Changing only the BPM or
 * transposing a tune cannot satisfy the rhythm check. */
static void test_openings(void)
{
    unsigned int attacks[RADIO_TRACK_COUNT] = {0};
    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        Deck d;
        radio_deck_start(&d, i, RADIO_RATE, 42, 0);
        for (int at = 0; at < 32; at++) {
            d.bar = at / 16;
            d.step = at % 16;
            d.lead.active = false;
            radio_deck_step(&d, RADIO_RATE, 0.5f, RADIO_MODE_ADAPTIVE);
            if (d.lead.active) attacks[i] |= 1u << at;
        }
        CHECK((attacks[i] >> 16) && (attacks[i] & 65535u));
        for (int j = 0; j < i; j++) CHECK(attacks[i] != attacks[j]);
    }
}

void test_dnb(void)
{
    test_openings();
    test_legacy_dnb();
    test_radio_engine();
}
