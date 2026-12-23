/* A deck of the RAT-FM: the sound of one sample. */
#include <math.h>

#include "core/radio.h"
#include "core/radio_parts.h"

typedef struct {
    float l;
    float r;
} Stereo;

/* The step clock, with a subtle swing on odd 16th notes. */
static void advance_clock(Deck *d, const TrackSpec *t, int sr, float energy, RadioMode mode)
{
    if (d->step < 0) {
        d->step = 0;
        radio_deck_step(d, sr, energy, mode);
    } else {
        double swing_mul = (d->step % 2 == 0) ? (1.0 + (double)t->swing) : (1.0 - (double)t->swing);
        double cur_len = d->step_len * swing_mul;
        d->sample_pos += 1.0;
        if (d->sample_pos >= cur_len) {
            d->sample_pos -= cur_len;
            d->step++;
            if (d->step >= STEPS_PER_BAR) {
                d->step = 0;
                d->bar++;
            }
            radio_deck_step(d, sr, energy, mode);
        }
    }
}

/* Slow organic LFOs. */
static void advance_lfos(Deck *d, const TrackSpec *t, int sr)
{
    d->lfo_pad += TAU * (double)nz(t->pad_lfo, 0.085f) / (double)sr;
    if (d->lfo_pad > TAU) d->lfo_pad -= TAU;
    d->lfo_trem += TAU * (double)nz(t->trem_hz, 2.65f) / (double)sr;
    if (d->lfo_trem > TAU) d->lfo_trem -= TAU;
    d->lfo_tex += TAU * 0.04 / (double)sr;
    if (d->lfo_tex > TAU) d->lfo_tex -= TAU;
}

/* The drums, under a gentle low-pass sweep during Immersion, Rest and
 * Dissolution. */
static Stereo drums_sample(Deck *d, const TrackSpec *t, int sr, RadioMode mode, float *reverb)
{
    float sr_f = (float)sr;
    Stereo out = {0.0f, 0.0f};
    *reverb = 0.0f;
    for (int i = 0; i < DRUM_VOICE_COUNT; i++) {
        radio_drum_tick(&d->drums[i], (DrumKind)i, sr, &d->rng, &out.l, &out.r, reverb);
    }
    /* Gentle LPF sweep on drums during Immersion / Rest / Dissolution */
    float break_cut = 14500.0f;
    if (d->phase == RADIO_PHASE_IMMERSION) break_cut = 1800.0f + 12700.0f * (float)d->bar / (float)(t->intro_bars > 0 ? t->intro_bars : 16);
    else if (d->phase == RADIO_PHASE_REST) break_cut = 2200.0f;
    else if (d->phase == RADIO_PHASE_DISSOLUTION) break_cut = 3600.0f;
    if (mode == RADIO_MODE_FOCUS && break_cut > 9200.0f) break_cut = 9200.0f;
    if (break_cut < 12000.0f) {
        svf_tick(&d->break_filt_l, out.l, break_cut, 0.85f, sr_f, &out.l, NULL, NULL);
        svf_tick(&d->break_filt_r, out.r, break_cut, 0.85f, sr_f, &out.r, NULL, NULL);
    }
    return out;
}

/* What sounds above the sine of the bass: an upright pluck or a smooth reese. */
static float bass_upper(Deck *d, const TrackSpec *t, int sr, float *side)
{
    float sr_f = (float)sr;
    BassVoice *b = &d->bass;
    float upper = 0.0f;
    if (t->bass_style == BASS_UPRIGHT_SUB) {
        /* Warm woody 2nd/3rd harmonic pluck on top of pure sine sub */
        b->p_a += TAU * (double)b->cur_freq * 2.0 / (double)sr;
        if (b->p_a > TAU) b->p_a -= TAU;
        float woody = sinf((float)b->p_a) * 0.24f + sinf((float)(b->p_sub * 3.0)) * 0.09f;
        upper = woody * (0.45f + 0.55f * b->env);
    } else if (t->bass_style == BASS_SMOOTH_REESE || t->bass_style == BASS_ANALOG_WARM) {
        double det = (t->bass_style == BASS_SMOOTH_REESE) ? 1.0065 : 1.0030;
        b->p_a += TAU * (double)b->cur_freq * 2.0 / (double)sr;
        b->p_b += TAU * (double)b->cur_freq * 2.0 * det / (double)sr;
        if (b->p_a > TAU) b->p_a -= TAU;
        if (b->p_b > TAU) b->p_b -= TAU;
        float saw1 = (float)(b->p_a / TAU) * 2.0f - 1.0f;
        float saw2 = (float)(b->p_b / TAU) * 2.0f - 1.0f;
        float reese_cut = (t->bass_style == BASS_SMOOTH_REESE ? 360.0f : 280.0f) + 140.0f * sinf((float)d->lfo_pad);
        float lp = 0.0f;
        svf_tick(&b->filt, (saw1 + saw2) * 0.5f, reese_cut, 1.15f, sr_f, &lp, NULL, NULL);
        upper = lp * (t->bass_style == BASS_SMOOTH_REESE ? 0.32f : 0.22f);
        *side = (saw1 - saw2) * 0.03f * b->env; /* subtle stereo shimmer above sub */
    }
    return upper;
}

/* Sub-bass and its harmonics. Returns the middle; side opens the stereo. */
static float bass_sample(Deck *d, const TrackSpec *t, int sr, float *side)
{
    float sr_f = (float)sr;
    BassVoice *b = &d->bass;
    float bass_mono = 0.0f;
    b->cur_freq += (b->target_freq - b->cur_freq) * (nz(t->bass_glide, 120.0f) / sr_f); /* smooth glide */
    if (b->hold > 0) {
        b->hold--;
        b->env += (b->vel - b->env) * (95.0f / sr_f); /* soft click-free attack */
    } else {
        b->env *= expf(-nz(t->bass_decay, 11.0f) / sr_f);
    }
    if (b->env > 0.0005f) {
        b->p_sub += TAU * (double)b->cur_freq / (double)sr;
        if (b->p_sub > TAU) b->p_sub -= TAU;
        float sub = sinf((float)b->p_sub);
        float upper = bass_upper(d, t, sr, side);
        bass_mono = (sub * 0.28f + upper * 0.32f * nz(t->bass_harm, 1.0f)) * b->env;
    }
    return bass_mono;
}

/* Atmospheric pads: 3 detuned oscillators per voice and a resonant low-pass. */
static Stereo pad_sample(Deck *d, const TrackSpec *t, int sr, float pad_open)
{
    float sr_f = (float)sr;
    Stereo out = {0.0f, 0.0f};
    for (int i = 0; i < MAX_VOICES; i++) {
        ToneVoice *v = &d->pad[i];
        if (!v->active) continue;
        v->env += (v->target - v->env) * (v->target > v->env ? v->attack : v->release);
        double f = (double)v->freq;
        v->p1 += TAU * f / (double)sr;
        v->p2 += TAU * (f * (1.0 + (double)nz(t->pad_detune, 0.0042f))) / (double)sr;
        v->p3 += TAU * (f * (1.0 - 0.93 * (double)nz(t->pad_detune, 0.0042f))) / (double)sr;
        if (v->p1 > TAU) v->p1 -= TAU;
        if (v->p2 > TAU) v->p2 -= TAU;
        if (v->p3 > TAU) v->p3 -= TAU;
        /* Warm analog-digital ROMpler blend (sine + soft saw + glassy 2nd harmonic) */
        float saw = (float)(v->p2 / TAU) * 2.0f - 1.0f;
        float tri = 1.0f - fabsf((float)(v->p3 / TAU) * 4.0f - 2.0f);
        float w = (sinf((float)v->p1) * nz(t->pad_sin, 0.44f) + saw * nz(t->pad_saw, 0.34f) + tri * nz(t->pad_tri, 0.22f)) * v->env * 0.36f;
        float pl = cosf((v->pan + 1.0f) * 0.25f * PI_F);
        float pr = sinf((v->pan + 1.0f) * 0.25f * PI_F);
        out.l += w * pl;
        out.r += w * pr;
    }
    float pad_cut = t->pad_bright * 1.55f * pad_open * (0.76f + 0.28f * sinf((float)d->lfo_pad));
    svf_tick(&d->pad_filt_l, out.l, pad_cut, 1.20f, sr_f, &out.l, NULL, NULL);
    svf_tick(&d->pad_filt_r, out.r, pad_cut * 1.04f, 1.20f, sr_f, &out.r, NULL, NULL);
    return out;
}

/* Suitcase Rhodes: FM tine, warm body and stereo autopan. */
static Stereo rhodes_sample(Deck *d, const TrackSpec *t, int sr)
{
    float sr_f = (float)sr;
    Stereo out = {0.0f, 0.0f};
    float trem = sinf((float)d->lfo_trem);
    for (int i = 0; i < 4; i++) {
        ToneVoice *v = &d->rhodes[i];
        if (!v->active) continue;
        float age_s = (float)v->age / sr_f;
        float att = age_s < 0.004f ? age_s / 0.004f : 1.0f;
        float decay = expf(-age_s * nz(t->rhodes_decay, 1.45f));
        float tine_env = expf(-age_s * 9.5f);
        v->p1 += TAU * (double)v->freq / (double)sr;
        v->p2 += TAU * (double)v->freq * (double)nz(t->tine_ratio, 4.0f) / (double)sr; /* Rhodes bell tine */
        if (v->p1 > TAU) v->p1 -= TAU;
        if (v->p2 > TAU) v->p2 -= TAU;
        float fm = sinf((float)v->p1 + sinf((float)v->p2) * tine_env * nz(t->tine_amt, 0.65f));
        float body = fm + sinf((float)(v->p1 * 2.0)) * 0.28f * decay;
        float s = body * att * decay * v->vel * 0.42f;
        float pan = clampf(v->pan + trem * 0.22f, -0.85f, 0.85f);
        out.l += s * cosf((pan + 1.0f) * 0.25f * PI_F);
        out.r += s * sinf((pan + 1.0f) * 0.25f * PI_F);
        v->age++;
        if (decay < 0.0015f) v->active = false;
    }
    return out;
}

/* The sparse leitmotif, a telemetry bell. */
static Stereo lead_sample(Deck *d, const TrackSpec *t, int sr)
{
    float sr_f = (float)sr;
    Stereo out = {0.0f, 0.0f};
    if (d->lead.active) {
        ToneVoice *v = &d->lead;
        float age_s = (float)v->age / sr_f;
        float att = age_s < 0.006f ? age_s / 0.006f : 1.0f;
        float dec = expf(-age_s * nz(t->lead_decay, 2.2f));
        v->p1 += TAU * (double)v->freq / (double)sr;
        v->p2 += TAU * (double)v->freq * (double)nz(t->lead_ratio, 3.0f) / (double)sr;
        if (v->p1 > TAU) v->p1 -= TAU;
        if (v->p2 > TAU) v->p2 -= TAU;
        float s = sinf((float)v->p1 + sinf((float)v->p2) * expf(-age_s * 8.0f) * nz(t->lead_fm, 0.55f)) * att * dec * v->vel * 0.48f;
        out.l = s * cosf((v->pan + 1.0f) * 0.25f * PI_F);
        out.r = s * sinf((v->pan + 1.0f) * 0.25f * PI_F);
        v->age++;
        if (dec < 0.001f) v->active = false;
    }
    return out;
}

/* The room's texture: subtle pink rain, the air of a CRT. */
static Stereo texture_sample(Deck *d, const TrackSpec *t)
{
    float wn_l = rng_unit(&d->rng);
    float wn_r = rng_unit(&d->rng);
    float pink_l = (onepole_lp(&d->pink_l[0], wn_l, 0.04f) + onepole_lp(&d->pink_l[1], wn_l, 0.14f) +
                    onepole_lp(&d->pink_l[2], wn_l, 0.32f)) * 0.33f;
    float pink_r = (onepole_lp(&d->pink_r[0], wn_r, 0.04f) + onepole_lp(&d->pink_r[1], wn_r, 0.14f) +
                    onepole_lp(&d->pink_r[2], wn_r, 0.32f)) * 0.33f;
    float tex_lvl = (t->tex_style == TEX_RAIN_CRT ? 0.018f : t->tex_style == TEX_TAPE_HUM ? 0.012f : 0.009f) *
                    nz(t->tex_gain, 1.0f) * (0.75f + 0.25f * sinf((float)d->lfo_tex));
    return (Stereo){pink_l * tex_lvl, pink_r * tex_lvl};
}

/* Renders one stereo sample from a Deck, returning wet sends for shared FX. */
void radio_deck_sample(Deck *d, int sr, float energy, RadioMode mode, float pad_open,
                 float sub_cut_coeff, float *dry_l, float *dry_r,
                 float *del_l, float *del_r, float *rev_l, float *rev_r)
{
    if (!d->active) {
        *dry_l = *dry_r = *del_l = *del_r = *rev_l = *rev_r = 0.0f;
        return;
    }

    const TrackSpec *t = &radio_tracks[d->track_id];
    advance_clock(d, t, sr, energy, mode);
    advance_lfos(d, t, sr);
    float drum_reverb;
    float bass_side = 0.0f;
    Stereo drums = drums_sample(d, t, sr, mode, &drum_reverb);
    float bass_mono = bass_sample(d, t, sr, &bass_side);
    Stereo pad = pad_sample(d, t, sr, pad_open);
    Stereo rhodes = rhodes_sample(d, t, sr);
    Stereo lead = lead_sample(d, t, sr);
    Stereo air = texture_sample(d, t);

    /* Combine dry deck output + apply DJ sub-bass swap HPF during crossfade */
    float out_l = drums.l + bass_mono + bass_side + pad.l + rhodes.l + lead.l * 0.65f + air.l;
    float out_r = drums.r + bass_mono - bass_side + pad.r + rhodes.r + lead.r * 0.65f + air.r;

    if (sub_cut_coeff > 0.0001f) {
        float low_l = onepole_lp(&d->sub_hpf_l, out_l, sub_cut_coeff);
        float low_r = onepole_lp(&d->sub_hpf_r, out_r, sub_cut_coeff);
        out_l -= low_l;
        out_r -= low_r;
    }

    *dry_l = out_l;
    *dry_r = out_r;
    *del_l = rhodes.l * 0.26f + lead.l * 0.55f + drum_reverb * 0.14f;
    *del_r = rhodes.r * 0.26f + lead.r * 0.55f + drum_reverb * 0.14f;
    *rev_l = pad.l * 0.52f + rhodes.l * 0.38f + lead.l * 0.52f + drum_reverb * 0.24f + air.l * 0.6f;
    *rev_r = pad.r * 0.52f + rhodes.r * 0.38f + lead.r * 0.52f + drum_reverb * 0.24f + air.r * 0.6f;
}
