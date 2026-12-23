/* The delay and the reverb of the RAT-FM. */
#include <math.h>
#include <string.h>

#include "core/radio_parts.h"

#define DELAY_MASK (DELAY_MAX - 1)

/* --- Reverb & Delay init ----------------------------------------------------- */

void radio_reverb_init(StereoReverb *rv, int sr)
{
    static const int base_comb[REV_COMBS] = {1557, 1617, 1491, 1422};
    static const int base_ap[REV_APS] = {556, 441};
    memset(rv, 0, sizeof *rv);
    float scale = (float)sr / 44100.0f;
    for (int i = 0; i < REV_COMBS; i++) {
        int l = (int)((float)base_comb[i] * scale);
        int r = (int)((float)(base_comb[i] + 23) * scale);
        rv->c_len_l[i] = l < REV_COMB_MAX ? l : REV_COMB_MAX - 1;
        rv->c_len_r[i] = r < REV_COMB_MAX ? r : REV_COMB_MAX - 1;
    }
    for (int i = 0; i < REV_APS; i++) {
        int l = (int)((float)base_ap[i] * scale);
        int r = (int)((float)(base_ap[i] + 23) * scale);
        rv->a_len_l[i] = l < REV_AP_MAX ? l : REV_AP_MAX - 1;
        rv->a_len_r[i] = r < REV_AP_MAX ? r : REV_AP_MAX - 1;
    }
}

void radio_reverb_process(StereoReverb *rv, float in_l, float in_r, float *out_l, float *out_r)
{
    const float feedback = 0.84f;
    const float damp = 0.34f; /* warm dark 90s reverb damping */
    float acc_l = 0.0f;
    float acc_r = 0.0f;

    for (int i = 0; i < REV_COMBS; i++) {
        int il = rv->c_idx_l[i];
        float yl = rv->comb_l[i][il];
        rv->c_filt_l[i] = yl * (1.0f - damp) + rv->c_filt_l[i] * damp;
        rv->comb_l[i][il] = in_l + rv->c_filt_l[i] * feedback;
        if (++il >= rv->c_len_l[i]) il = 0;
        rv->c_idx_l[i] = il;
        acc_l += yl;

        int ir = rv->c_idx_r[i];
        float yr = rv->comb_r[i][ir];
        rv->c_filt_r[i] = yr * (1.0f - damp) + rv->c_filt_r[i] * damp;
        rv->comb_r[i][ir] = in_r + rv->c_filt_r[i] * feedback;
        if (++ir >= rv->c_len_r[i]) ir = 0;
        rv->c_idx_r[i] = ir;
        acc_r += yr;
    }

    acc_l *= 0.25f;
    acc_r *= 0.25f;

    for (int i = 0; i < REV_APS; i++) {
        int il = rv->a_idx_l[i];
        float bl = rv->ap_l[i][il];
        float vl = -acc_l + bl;
        rv->ap_l[i][il] = acc_l + bl * 0.5f;
        if (++il >= rv->a_len_l[i]) il = 0;
        rv->a_idx_l[i] = il;
        acc_l = vl;

        int ir = rv->a_idx_r[i];
        float br = rv->ap_r[i][ir];
        float vr = -acc_r + br;
        rv->ap_r[i][ir] = acc_r + br * 0.5f;
        if (++ir >= rv->a_len_r[i]) ir = 0;
        rv->a_idx_r[i] = ir;
        acc_r = vr;
    }

    *out_l = acc_l;
    *out_r = acc_r;
}

void radio_delay_process(StereoDelay *d, float in_l, float in_r, int tap_l, int tap_r,
                   float *out_l, float *out_r)
{
    int rl = (d->write - tap_l) & DELAY_MASK;
    int rr = (d->write - tap_r) & DELAY_MASK;
    float dl = d->buf_l[rl];
    float dr = d->buf_r[rr];

    /* Warm tape low-pass inside ping-pong feedback */
    float fl = onepole_lp(&d->damp_l, dl, 0.26f);
    float fr = onepole_lp(&d->damp_r, dr, 0.26f);

    d->buf_l[d->write] = tanhf(in_l + fr * 0.44f);
    d->buf_r[d->write] = tanhf(in_r + fl * 0.44f);
    d->write = (d->write + 1) & DELAY_MASK;

    *out_l = dl;
    *out_r = dr;
}
