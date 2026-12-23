/* The drum voices of the RAT-FM. */
#include <math.h>

#include "core/radio_parts.h"

void radio_drum_trigger(DrumVoice *v, int sr, DrumKind kind, float vel, float pitch_mul, float pan, float bright)
{
    v->active = true;
    v->age = 0;
    v->phase = 0.0;
    v->phase2 = 0.0;
    v->gain = vel;
    v->pitch = pitch_mul;
    v->pan = pan;
    v->bright = bright;
    v->filt = (Svf){0};
    v->lp = (OnePole){0};
    switch (kind) {
    case DRUM_KICK:   v->length = (int)((float)sr * 0.24f); break;
    case DRUM_SNARE:  v->length = (int)((float)sr * 0.19f); break;
    case DRUM_GHOST:  v->length = (int)((float)sr * 0.11f); break;
    case DRUM_HAT_C:  v->length = (int)((float)sr * 0.055f); break;
    case DRUM_HAT_O:  v->length = (int)((float)sr * 0.22f); break;
    case DRUM_RIDE:   v->length = (int)((float)sr * 0.28f); break;
    case DRUM_SHAKER: v->length = (int)((float)sr * 0.065f); break;
    default:          v->length = (int)((float)sr * 0.075f); break;
    }
}

void radio_drum_tick(DrumVoice *v, DrumKind kind, int sr, uint32_t *rng, float *out_l, float *out_r, float *rev_send)
{
    if (!v->active) {
        return;
    }
    float t = (float)v->age / (float)sr;
    float s = 0.0f;
    float send = 0.0f;
    float sr_f = (float)sr;

    switch (kind) {
    case DRUM_KICK: {
        /* Warm punchy jungle kick: fast pitch drop + crisp transient click */
        double freq = (46.0 + 118.0 * exp(-(double)t * 36.0)) * (double)v->pitch;
        v->phase += TAU * freq / (double)sr;
        float body = sinf((float)v->phase) * expf(-t * 10.5f);
        float click = sinf((float)(v->phase * 3.1)) * expf(-t * 95.0f) * 0.28f;
        float att = t < 0.002f ? t / 0.002f : 1.0f;
        s = (body + click) * att * v->gain * 0.78f;
        break;
    }
    case DRUM_SNARE:
    case DRUM_GHOST: {
        /* Layered vintage break snare: woody shell pitch + snappy bandpass wire */
        bool ghost = (kind == DRUM_GHOST);
        double f_shell = (ghost ? 235.0 : 198.0) * (double)v->pitch * (1.0 + 0.38 * exp(-(double)t * 55.0));
        v->phase += TAU * f_shell / (double)sr;
        float body = sinf((float)v->phase) * expf(-t * (ghost ? 36.0f : 24.0f)) * (ghost ? 0.55f : 0.78f);
        float n = rng_unit(rng);
        float bp = 0.0f, hp = 0.0f;
        svf_tick(&v->filt, n, (ghost ? 2900.0f : 2300.0f) * v->bright, 1.15f, sr_f, NULL, &bp, &hp);
        float wire = (bp * 1.15f + hp * 0.45f) * expf(-t * (ghost ? 30.0f : 16.5f));
        float att = t < 0.0012f ? t / 0.0012f : 1.0f;
        s = (body + wire * 1.05f) * att * v->gain * (ghost ? 0.58f : 0.88f);
        send = s * (ghost ? 0.16f : 0.24f);
        break;
    }
    case DRUM_HAT_C:
    case DRUM_HAT_O: {
        /* Anti-fatigue metallic hi-hat: crisp 6kHz shimmer, gently rolled off above 10kHz */
        bool open = (kind == DRUM_HAT_O);
        float n = rng_unit(rng);
        v->phase += TAU * 3180.0 * (double)v->pitch / (double)sr;
        v->phase2 += TAU * 4730.0 * (double)v->pitch / (double)sr;
        float metal = (sinf((float)v->phase) * sinf((float)v->phase2)) * 0.36f + n * 0.64f;
        float bp = 0.0f;
        svf_tick(&v->filt, metal, (open ? 5800.0f : 6600.0f) * v->bright, 1.25f, sr_f, NULL, &bp, NULL);
        float smooth = onepole_lp(&v->lp, bp, 0.72f);
        float env = expf(-t * (open ? 11.5f : 44.0f));
        s = smooth * env * v->gain * (open ? 0.58f : 0.52f);
        send = s * (open ? 0.30f : 0.14f);
        break;
    }
    case DRUM_RIDE: {
        /* Lush Good Looking Records brushed ride cymbal */
        v->phase += TAU * 2410.0 * (double)v->pitch / (double)sr;
        v->phase2 += TAU * 3890.0 * (double)v->pitch / (double)sr;
        float bell = (sinf((float)v->phase) + sinf((float)v->phase2) * 0.7f) * 0.42f;
        float n = rng_unit(rng);
        float bp = 0.0f;
        svf_tick(&v->filt, bell + n * 0.58f, 4800.0f * v->bright, 1.35f, sr_f, NULL, &bp, NULL);
        float env = expf(-t * 8.5f);
        s = bp * env * v->gain * 0.58f;
        send = s * 0.34f;
        break;
    }
    case DRUM_SHAKER: {
        /* Soft organic shaker with gentle swell */
        float n = rng_unit(rng);
        float bp = 0.0f;
        svf_tick(&v->filt, n, 4600.0f * v->bright, 1.30f, sr_f, NULL, &bp, NULL);
        float att = t < 0.010f ? t / 0.010f : 1.0f;
        float env = att * expf(-t * 34.0f);
        s = bp * env * v->gain * 0.42f;
        send = s * 0.16f;
        break;
    }
    case DRUM_RIM: {
        /* Woody Photek-style rimclick / dub perc */
        v->phase += TAU * 840.0 * (double)v->pitch / (double)sr;
        v->phase2 += TAU * 1690.0 * (double)v->pitch / (double)sr;
        float wood = (sinf((float)v->phase) * 0.68f + sinf((float)v->phase2) * 0.32f) * expf(-t * 40.0f);
        s = wood * v->gain * 0.55f;
        send = s * 0.48f;
        break;
    }
    default: break;
    }

    float pan_l = cosf((v->pan + 1.0f) * 0.25f * PI_F);
    float pan_r = sinf((v->pan + 1.0f) * 0.25f * PI_F);
    *out_l += s * pan_l;
    *out_r += s * pan_r;
    *rev_send += send;

    v->age++;
    if (v->age >= v->length) {
        v->active = false;
    }
}
