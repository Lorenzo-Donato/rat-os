/* Offline exporter for the RatOS Original Soundtrack (RAT-FM).
 * Renders individual full-length stereo WAV tracks or continuous DJ-mixed
 * sessions directly from src/core/radio.c so the exported OST is 100%
 * identical to the in-game engine and completely reproducible. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "core/radio.h"

static void put32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

static void put16(unsigned char *p, uint16_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static bool write_wav(const char *path, RadioEngine *r, int total_frames)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "ost_export: could not open %s\n", path);
        return false;
    }
    uint32_t data_bytes = (uint32_t)total_frames * RADIO_CHANNELS * 2u;
    unsigned char hdr[44];
    memcpy(hdr, "RIFF", 4);
    put32(hdr + 4, 36u + data_bytes);
    memcpy(hdr + 8, "WAVEfmt ", 8);
    put32(hdr + 16, 16u);
    put16(hdr + 20, 1u);
    put16(hdr + 22, RADIO_CHANNELS);
    put32(hdr + 24, RADIO_RATE);
    put32(hdr + 28, RADIO_RATE * RADIO_CHANNELS * 2u);
    put16(hdr + 32, RADIO_CHANNELS * 2u);
    put16(hdr + 34, 16u);
    memcpy(hdr + 36, "data", 4);
    put32(hdr + 40, data_bytes);
    if (fwrite(hdr, 1, 44, f) != 44) {
        fclose(f);
        return false;
    }

    int16_t buf[2048 * RADIO_CHANNELS];
    int done = 0;
    int peak = 0;
    int clips = 0;
    double sum_sq = 0.0;
    clock_t t0 = clock();

    while (done < total_frames) {
        int chunk = total_frames - done;
        if (chunk > 2048) chunk = 2048;
        radio_render(r, buf, chunk);
        for (int i = 0; i < chunk * RADIO_CHANNELS; i++) {
            int v = buf[i] < 0 ? -buf[i] : buf[i];
            if (v > peak) peak = v;
            if (v >= 32767) clips++;
            double fn = (double)buf[i] / 32768.0;
            sum_sq += fn * fn;
        }
        if (fwrite(buf, sizeof(int16_t), (size_t)(chunk * RADIO_CHANNELS), f) !=
            (size_t)(chunk * RADIO_CHANNELS)) {
            fclose(f);
            return false;
        }
        done += chunk;
    }

    fclose(f);
    double elapsed = (double)(clock() - t0) / (double)CLOCKS_PER_SEC;
    double dur = (double)total_frames / (double)RADIO_RATE;
    double rms_db = 20.0 * log10(sqrt(sum_sq / ((double)total_frames * RADIO_CHANNELS)) + 1e-12);
    double peak_db = 20.0 * log10((double)peak / 32768.0 + 1e-12);
    printf("wrote %s (%.1fs, peak=%.2f dBFS, rms=%.2f dBFS, clips=%d, transitions=%d, speed=%.1fx realtime)\n",
           path, dur, peak_db, rms_db, clips, radio_transitions_done(r),
           elapsed > 0.001 ? dur / elapsed : 999.0);
    return true;
}

static void usage(const char *exe)
{
    fprintf(stderr,
            "usage: %s --track ID --seconds S --out FILE [--mode adaptive|focus|ambient|jungle] [--seed N]\n"
            "       %s --session NAME --seconds S --out FILE [--mode ...] [--seed N]\n"
            "       %s --list\n",
            exe, exe, exe);
}

int main(int argc, char **argv)
{
    int track = -1;
    const char *session = NULL;
    const char *out = NULL;
    int seconds = 180;
    RadioMode mode = RADIO_MODE_ADAPTIVE;
    uint32_t seed = 0x52415437u;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        const char *next = (i + 1 < argc) ? argv[i + 1] : NULL;
        if (strcmp(a, "--list") == 0) {
            for (int t = 0; t < RADIO_TRACK_COUNT; t++) {
                const RadioTrackInfo *info = radio_track_info(t);
                printf("%2d  %-24s  %3d BPM  %-7s  %3d bars\n",
                       info->id, info->title, info->bpm, info->key_name, info->bars_total);
            }
            return 0;
        } else if (strcmp(a, "--track") == 0 && next != NULL) {
            track = atoi(next);
            i++;
        } else if (strcmp(a, "--session") == 0 && next != NULL) {
            session = next;
            i++;
        } else if (strcmp(a, "--seconds") == 0 && next != NULL) {
            seconds = atoi(next);
            i++;
        } else if (strcmp(a, "--out") == 0 && next != NULL) {
            out = next;
            i++;
        } else if (strcmp(a, "--seed") == 0 && next != NULL) {
            seed = (uint32_t)strtoul(next, NULL, 0);
            i++;
        } else if (strcmp(a, "--mode") == 0 && next != NULL) {
            if (strcmp(next, "focus") == 0) mode = RADIO_MODE_FOCUS;
            else if (strcmp(next, "ambient") == 0) mode = RADIO_MODE_AMBIENT;
            else if (strcmp(next, "jungle") == 0) mode = RADIO_MODE_JUNGLE;
            else mode = RADIO_MODE_ADAPTIVE;
            i++;
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    if (out == NULL || seconds <= 0 || (track < 0 && session == NULL)) {
        usage(argv[0]);
        return 2;
    }

    RadioEngine *r = radio_create(RADIO_RATE, seed);
    if (r == NULL) {
        fprintf(stderr, "ost_export: out of memory\n");
        return 1;
    }
    radio_set_mode(r, mode);

    if (track >= 0 && track < RADIO_TRACK_COUNT) {
        radio_play_track(r, track, true);
        /* Flush the brief crossfade from boot track 0 so export starts clean */
        if (track != 0) {
            int16_t skip[1024 * RADIO_CHANNELS];
            for (int k = 0; k < 120; k++) radio_render(r, skip, 1024);
        }
    } else if (session != NULL) {
        if (strcmp(session, "focus") == 0) {
            radio_set_mode(r, RADIO_MODE_FOCUS);
            radio_set_context(r, RADIO_CTX_STUDIO);
        } else if (strcmp(session, "ambient") == 0) {
            radio_set_mode(r, RADIO_MODE_AMBIENT);
            radio_set_context(r, RADIO_CTX_DESK);
        } else if (strcmp(session, "jungle") == 0) {
            radio_set_mode(r, RADIO_MODE_JUNGLE);
            radio_set_context(r, RADIO_CTX_BATTLE);
        } else {
            radio_set_mode(r, RADIO_MODE_ADAPTIVE);
            radio_set_context(r, RADIO_CTX_DESK);
        }
    }

    bool ok = write_wav(out, r, seconds * RADIO_RATE);
    radio_destroy(r);
    return ok ? 0 : 1;
}
