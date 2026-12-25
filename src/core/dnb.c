#include "core/dnb.h"

#include <math.h>
#include <stdlib.h>

/* Drum and bass loops, one per situation: a breakbeat, a sub bass that
 * follows the chord roots, a pad and a reese layer. Everything is
 * synthesized into one float mix and normalized at the end, so no audio
 * file is shipped and nothing has to be licensed. The seed only changes
 * the noise of the drums: the notes are the same.
 *
 * The songs differ in tempo and in how much of each layer they carry:
 * the title is slow and liquid, the studio is nearly bare, and a battle
 * is the fastest and the hardest. */

#define STEPS_PER_BAR 16 /* 16th notes */
#define TAU 6.283185307179586

typedef struct {
    int bpm;
    float drums;   /* gain of the break */
    float bass;
    float pad;
    float reese;
    int ghosts;    /* 0: no ghost snares, 1: some, 2: busy */
    int hats;      /* 0: quarters, 1: eighths, 2: sixteenths */
    int halftime;  /* the snare on the third beat, for a slower feel */
} Song;

static const Song songs[DNB_COUNT] = {
    [DNB_TITLE] = {160, 0.65f, 0.70f, 0.55f, 0.00f, 1, 0, 1},
    [DNB_DESK] = {168, 0.80f, 0.80f, 0.35f, 0.10f, 1, 1, 0},
    [DNB_STUDIO] = {172, 0.50f, 0.85f, 0.18f, 0.00f, 0, 1, 0},
    [DNB_ARENA] = {174, 1.00f, 1.00f, 0.20f, 0.50f, 2, 2, 0},
    [DNB_BATTLE] = {178, 1.15f, 1.10f, 0.10f, 0.80f, 2, 2, 0},
};

int dnb_bpm(DnbSong song)
{
    return song >= 0 && song < DNB_COUNT ? songs[song].bpm : 0;
}

static int step_frames(int rate, DnbSong song)
{
    return (int)((double)rate * 60.0 / (double)dnb_bpm(song) / 4.0 + 0.5); /* one 16th */
}

int dnb_frames(int rate, DnbSong song)
{
    if (rate <= 0 || song < 0 || song >= DNB_COUNT) {
        return 0;
    }
    return step_frames(rate, song) * DNB_BARS * STEPS_PER_BAR;
}

/* Adds one sample, wrapping past the end: the tail of the last hit is
 * the start of the loop, and the loop has no seam. */
static void put(float *buf, int frames, int at, float value)
{
    buf[at % frames] += value;
}

/* xorshift: the same seed gives the same drums on every run. */
static float noise(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (float)(x >> 8) / 8388608.0f - 1.0f; /* -1..1 */
}

static void kick(float *buf, int frames, int at, int rate, float gain)
{
    int n = rate / 4; /* 250 ms */
    double phase = 0.0;
    for (int k = 0; k < n; k++) {
        double t = (double)k / (double)rate;
        double freq = 46.0 + 120.0 * exp(-t * 32.0); /* the pitch falls fast */
        phase += TAU * freq / (double)rate;
        float env = (float)exp(-t * 8.5);
        put(buf, frames, at + k, (float)sin(phase) * env * gain);
    }
}

static void snare(float *buf, int frames, int at, int rate, float gain, uint32_t *state)
{
    int n = rate / 6;
    float low = 0.0f;
    for (int k = 0; k < n; k++) {
        float t = (float)k / (float)rate;
        float white = noise(state);
        low += 0.35f * (white - low);      /* the dull part of the noise... */
        float high = white - low;          /* ...what is left is bright */
        float env = (float)exp(-(double)t * 24.0);
        float body = (float)sin(TAU * 185.0 * (double)t) * (float)exp(-(double)t * 32.0) * 0.5f;
        put(buf, frames, at + k, (high * 0.55f + body) * env * gain);
    }
}

static void hat(float *buf, int frames, int at, int rate, float decay, float gain, uint32_t *state)
{
    int n = (int)((float)rate * (decay > 30.0f ? 0.05f : 0.18f));
    float low = 0.0f;
    for (int k = 0; k < n; k++) {
        float t = (float)k / (float)rate;
        float white = noise(state);
        low += 0.5f * (white - low);
        float high = white - low;
        put(buf, frames, at + k, high * (float)exp(-(double)t * (double)decay) * gain);
    }
}

/* A sub sine with a filtered saw on top, for the weight and the edge. */
static void bass(float *buf, int frames, int at, int length, int rate, float freq, float gain)
{
    double phase = 0.0;
    double phase2 = 0.0;
    float low = 0.0f;
    for (int k = 0; k < length; k++) {
        float t = (float)k / (float)rate;
        phase += TAU * (double)freq / (double)rate;
        phase2 += TAU * (double)freq * 2.0 / (double)rate;
        float saw = (float)(phase2 / TAU - floor(phase2 / TAU + 0.5)) * 2.0f;
        low += 0.06f * (saw - low);
        float attack = t < 0.006f ? t / 0.006f : 1.0f;
        float release = 1.0f - (float)k / (float)length;
        put(buf, frames, at + k, ((float)sin(phase) * 0.7f + low * 0.35f) * attack * release * gain);
    }
}

/* Two detuned saws through a heavy low-pass: the growl of the second half. */
static void reese(float *buf, int frames, int at, int length, int rate, float freq, float gain)
{
    double phase = 0.0;
    double phase2 = 0.0;
    float low = 0.0f;
    for (int k = 0; k < length; k++) {
        float t = (float)k / (float)rate;
        phase += TAU * (double)freq / (double)rate;
        phase2 += TAU * (double)freq * 1.007 / (double)rate;
        float saw = (float)(phase / TAU - floor(phase / TAU + 0.5));
        float saw2 = (float)(phase2 / TAU - floor(phase2 / TAU + 0.5));
        low += 0.02f * ((saw + saw2) * 0.5f - low);
        float env = t < 0.05f ? t / 0.05f : 1.0f - t * (float)rate / (float)length * 0.5f;
        put(buf, frames, at + k, low * env * gain);
    }
}

/* A minor chord, slow and quiet, under the first bar of each half. */
static void pad(float *buf, int frames, int at, int length, int rate, float freq, float gain)
{
    static const float intervals[3] = {1.0f, 1.1892f, 1.4983f}; /* root, minor third, fifth */
    double phase[3] = {0.0, 0.0, 0.0};
    float seconds = (float)length / (float)rate;
    for (int k = 0; k < length; k++) {
        float t = (float)k / (float)rate;
        float env = t < 0.4f ? t / 0.4f : 1.0f - (t - 0.4f) / (seconds - 0.4f);
        float sum = 0.0f;
        for (int i = 0; i < 3; i++) {
            phase[i] += TAU * (double)freq * (double)intervals[i] / (double)rate;
            sum += (float)sin(phase[i]);
        }
        put(buf, frames, at + k, sum * env * gain / 3.0f);
    }
}

/* The bar being written. */
typedef struct {
    float *mix;
    int frames, rate;
    int step;           /* frames in a sixteenth */
    int number, base;   /* the bar, and the frame where it starts */
    float root;
    uint32_t noise;
} Bar;

/* The break: a kick, a snare on 2 and 4 (or on 3), ghosts between. */
static void add_break(Bar *b, const Song *s)
{
    kick(b->mix, b->frames, b->base + 0 * b->step, b->rate, s->drums);
    kick(b->mix, b->frames, b->base + 10 * b->step, b->rate, s->drums);
    if (s->ghosts == 2 && b->number % 4 == 1) {
        kick(b->mix, b->frames, b->base + 14 * b->step, b->rate, s->drums);
    }
    if (s->halftime) {
        snare(b->mix, b->frames, b->base + 8 * b->step, b->rate, 0.8f * s->drums, &b->noise);
    } else {
        snare(b->mix, b->frames, b->base + 4 * b->step, b->rate, 0.8f * s->drums, &b->noise);
        snare(b->mix, b->frames, b->base + 12 * b->step, b->rate, 0.8f * s->drums, &b->noise);
    }
    if (s->ghosts > 0) {
        snare(b->mix, b->frames, b->base + 7 * b->step, b->rate, 0.22f * s->drums, &b->noise);
    }
    if (s->ghosts > 1 && b->number % 2 == 1) {
        snare(b->mix, b->frames, b->base + 15 * b->step, b->rate, 0.18f * s->drums, &b->noise);
    }
}

static void add_hats(Bar *b, const Song *s)
{
    int every = s->hats == 2 ? 1 : s->hats == 1 ? 2 : 4;
    for (int k = 0; k < STEPS_PER_BAR; k += every) {
        int accent = k % 4 == 0;
        hat(b->mix, b->frames, b->base + k * b->step, b->rate, accent ? 55.0f : 30.0f,
            (accent ? 0.10f : 0.05f) * (s->hats == 2 ? 0.8f : 1.0f), &b->noise);
    }
    if (s->hats == 2 && b->number % 2 == 1) {
        hat(b->mix, b->frames, b->base + 14 * b->step, b->rate, 9.0f, 0.06f, &b->noise);
    }
}

static void add_tune(Bar *b, const Song *s)
{
    /* the sub, around the root and its fifth */
    bass(b->mix, b->frames, b->base + 0 * b->step, 6 * b->step, b->rate, b->root, 0.9f * s->bass);
    bass(b->mix, b->frames, b->base + 7 * b->step, 3 * b->step, b->rate, b->root, 0.7f * s->bass);
    bass(b->mix, b->frames, b->base + 10 * b->step, 2 * b->step, b->rate, b->root * 1.5f, 0.6f * s->bass);
    bass(b->mix, b->frames, b->base + 13 * b->step, 3 * b->step, b->rate, b->root, 0.7f * s->bass);
    /* color: a pad in each half, the reese in the second */
    if (s->pad > 0.0f && b->number % 4 == 0) {
        pad(b->mix, b->frames, b->base, 4 * STEPS_PER_BAR * b->step, b->rate, b->root * 4.0f, 0.20f * s->pad);
    }
    if (s->reese > 0.0f && b->number >= 4) {
        reese(b->mix, b->frames, b->base, STEPS_PER_BAR * b->step, b->rate, b->root * 2.0f, 0.5f * s->reese);
    }
}

/* Softens the peaks and brings the loudest one near the limit. */
static void master(float *mix, int frames, int16_t *out)
{
    float peak = 0.0f;
    for (int i = 0; i < frames; i++) {
        float v = mix[i];
        v = v / (1.0f + fabsf(v) * 0.7f); /* soft clip, no hard corners */
        mix[i] = v;
        if (fabsf(v) > peak) {
            peak = fabsf(v);
        }
    }
    float scale = peak > 0.0f ? 0.82f * 32767.0f / peak : 0.0f;
    for (int i = 0; i < frames; i++) {
        float v = mix[i] * scale;
        out[i] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
    }
}

int dnb_render(int16_t *out, int rate, DnbSong song, uint32_t seed)
{
    /* A minor: A, F, G, E, two bars each. */
    static const float roots[DNB_BARS] = {55.0f, 55.0f, 43.65f, 43.65f, 49.0f, 49.0f, 41.2f, 41.2f};
    if (rate <= 0 || song < 0 || song >= DNB_COUNT) {
        return 0;
    }
    const Song *s = &songs[song];
    Bar bar = {.frames = dnb_frames(rate, song), .rate = rate, .step = step_frames(rate, song), .noise = seed | 1u};
    bar.mix = calloc((size_t)bar.frames, sizeof *bar.mix);
    if (bar.mix == NULL) {
        return 0;
    }
    for (int i = 0; i < DNB_BARS; i++) {
        bar.number = i;
        bar.base = i * STEPS_PER_BAR * bar.step;
        bar.root = roots[i];
        add_break(&bar, s);
        add_hats(&bar, s);
        add_tune(&bar, s);
    }
    master(bar.mix, bar.frames, out);
    free(bar.mix);
    return bar.frames;
}
