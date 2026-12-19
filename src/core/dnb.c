#include "core/dnb.h"

#include <math.h>
#include <stdlib.h>

/* A drum and bass loop at 174 BPM: a breakbeat, a sub bass that follows
 * the chord roots, a pad and a reese layer. Everything is synthesized
 * into one float mix and normalized at the end, so no audio file is
 * shipped and nothing has to be licensed. The seed only changes the
 * noise of the drums: the notes are the same. */

#define STEPS_PER_BAR 16 /* 16th notes */
#define TAU 6.283185307179586

static int step_frames(int rate)
{
    return (int)((double)rate * 60.0 / DNB_BPM / 4.0 + 0.5); /* one 16th */
}

int dnb_frames(int rate)
{
    return step_frames(rate) * DNB_BARS * STEPS_PER_BAR;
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

static void kick(float *buf, int frames, int at, int rate)
{
    int n = rate / 4; /* 250 ms */
    double phase = 0.0;
    for (int k = 0; k < n; k++) {
        double t = (double)k / rate;
        double freq = 46.0 + 120.0 * exp(-t * 32.0); /* the pitch falls fast */
        phase += TAU * freq / rate;
        float env = (float)exp(-t * 8.5);
        put(buf, frames, at + k, (float)sin(phase) * env);
    }
}

static void snare(float *buf, int frames, int at, int rate, float gain, uint32_t *state)
{
    int n = rate / 6;
    float low = 0.0f;
    for (int k = 0; k < n; k++) {
        float t = (float)k / rate;
        float white = noise(state);
        low += 0.35f * (white - low);      /* the dull part of the noise... */
        float high = white - low;          /* ...what is left is bright */
        float env = (float)exp(-t * 24.0);
        float body = (float)sin(TAU * 185.0 * t) * (float)exp(-t * 32.0) * 0.5f;
        put(buf, frames, at + k, (high * 0.55f + body) * env * gain);
    }
}

static void hat(float *buf, int frames, int at, int rate, float decay, float gain, uint32_t *state)
{
    int n = (int)((float)rate * (decay > 30.0f ? 0.05f : 0.18f));
    float low = 0.0f;
    for (int k = 0; k < n; k++) {
        float t = (float)k / rate;
        float white = noise(state);
        low += 0.5f * (white - low);
        float high = white - low;
        put(buf, frames, at + k, high * (float)exp(-t * decay) * gain);
    }
}

/* A sub sine with a filtered saw on top, for the weight and the edge. */
static void bass(float *buf, int frames, int at, int length, int rate, float freq, float gain)
{
    double phase = 0.0;
    double phase2 = 0.0;
    float low = 0.0f;
    for (int k = 0; k < length; k++) {
        float t = (float)k / rate;
        phase += TAU * freq / rate;
        phase2 += TAU * freq * 2.0 / rate;
        float saw = (float)(phase2 / TAU - floor(phase2 / TAU + 0.5)) * 2.0f;
        low += 0.06f * (saw - low);
        float attack = t < 0.006f ? t / 0.006f : 1.0f;
        float release = 1.0f - (float)k / length;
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
        float t = (float)k / rate;
        phase += TAU * freq / rate;
        phase2 += TAU * freq * 1.007 / rate;
        float saw = (float)(phase / TAU - floor(phase / TAU + 0.5));
        float saw2 = (float)(phase2 / TAU - floor(phase2 / TAU + 0.5));
        low += 0.02f * ((saw + saw2) * 0.5f - low);
        float env = t < 0.05f ? t / 0.05f : 1.0f - t * rate / length * 0.5f;
        put(buf, frames, at + k, low * env * gain);
    }
}

/* A minor chord, slow and quiet, under the first bar of each half. */
static void pad(float *buf, int frames, int at, int length, int rate, float freq, float gain)
{
    static const float intervals[3] = {1.0f, 1.1892f, 1.4983f}; /* root, minor third, fifth */
    double phase[3] = {0.0, 0.0, 0.0};
    float seconds = (float)length / rate;
    for (int k = 0; k < length; k++) {
        float t = (float)k / rate;
        float env = t < 0.4f ? t / 0.4f : 1.0f - (t - 0.4f) / (seconds - 0.4f);
        float sum = 0.0f;
        for (int i = 0; i < 3; i++) {
            phase[i] += TAU * freq * intervals[i] / rate;
            sum += (float)sin(phase[i]);
        }
        put(buf, frames, at + k, sum * env * gain / 3.0f);
    }
}

int dnb_render(int16_t *out, int rate, uint32_t seed)
{
    int frames = dnb_frames(rate);
    int step = step_frames(rate);
    float *mix = calloc((size_t)frames, sizeof *mix);
    if (mix == NULL) {
        return 0;
    }
    uint32_t state = seed | 1u;
    /* A minor: A, F, G, E, two bars each. */
    static const float roots[DNB_BARS] = {55.0f, 55.0f, 43.65f, 43.65f, 49.0f, 49.0f, 41.2f, 41.2f};
    for (int bar = 0; bar < DNB_BARS; bar++) {
        int base = bar * STEPS_PER_BAR * step;
        float root = roots[bar];
        /* the break: a kick, a snare on 2 and 4, ghosts between */
        kick(mix, frames, base + 0 * step, rate);
        kick(mix, frames, base + 10 * step, rate);
        if (bar % 4 == 1) {
            kick(mix, frames, base + 14 * step, rate);
        }
        snare(mix, frames, base + 4 * step, rate, 0.8f, &state);
        snare(mix, frames, base + 12 * step, rate, 0.8f, &state);
        snare(mix, frames, base + 7 * step, rate, 0.22f, &state);
        if (bar % 2 == 1) {
            snare(mix, frames, base + 15 * step, rate, 0.18f, &state);
        }
        for (int s = 0; s < STEPS_PER_BAR; s += 2) {
            hat(mix, frames, base + s * step, rate, s % 4 == 0 ? 55.0f : 30.0f, s % 4 == 0 ? 0.10f : 0.05f, &state);
        }
        if (bar % 2 == 1) {
            hat(mix, frames, base + 14 * step, rate, 9.0f, 0.06f, &state);
        }
        /* the sub, around the root and its fifth */
        bass(mix, frames, base + 0 * step, 6 * step, rate, root, 0.9f);
        bass(mix, frames, base + 7 * step, 3 * step, rate, root, 0.7f);
        bass(mix, frames, base + 10 * step, 2 * step, rate, root * 1.5f, 0.6f);
        bass(mix, frames, base + 13 * step, 3 * step, rate, root, 0.7f);
        /* color: a pad in each half, the reese in the second */
        if (bar % 4 == 0) {
            pad(mix, frames, base, 4 * STEPS_PER_BAR * step, rate, root * 4.0f, 0.20f);
        }
        if (bar >= 4) {
            reese(mix, frames, base, STEPS_PER_BAR * step, rate, root * 2.0f, 0.5f);
        }
    }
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
    free(mix);
    return frames;
}
