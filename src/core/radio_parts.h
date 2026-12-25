#ifndef RATOS_RADIO_PARTS_H
#define RATOS_RADIO_PARTS_H

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "core/radio.h"

/* What the pieces of the RAT-FM synthesizer share. The game sees radio.h. */

#define TAU 6.28318530717958647692
#define PI_F 3.14159265358979323846f
#define STEPS_PER_BAR 16
#define MAX_VOICES 5
#define DELAY_MAX 32768 /* power of 2: > 0.68s at 48 kHz */
#define REV_COMBS 4
#define REV_APS 2
#define REV_COMB_MAX 2048
#define REV_AP_MAX 768
#define CTX_BIT(c) (1u << (unsigned)(c))

typedef enum {
    BREAK_HALFTIME_DUB = 0,
    BREAK_LIQUID_ROLL,
    BREAK_THINK_SHUFFLE,
    BREAK_AMEN_CHOP,
    BREAK_PHOTEK_STEP
} BreakStyle;

typedef enum {
    BASS_PURE_SUB = 0,
    BASS_UPRIGHT_SUB,
    BASS_ANALOG_WARM,
    BASS_SMOOTH_REESE
} BassStyle;

typedef enum {
    TEX_RAIN_CRT = 0,
    TEX_TAPE_HUM,
    TEX_RADIO_DRIFT,
    TEX_CLEAN_AIR
} TextureStyle;

/* One chord in a progression: bass MIDI note + 4 upper voicing MIDI notes. */
typedef struct {
    int8_t root;
    int8_t notes[4];
} Chord;

/* Step patterns: 32 chars = two bars of 16ths (16 chars repeat every bar).
 * Levels: X strong, x normal, o soft, g ghost, '.' silent.
 * perc: r rim, t high rim, s shaker, R ride, O open hat.
 * bass: digit k plays root + bass_off[k]; held until the next hit.
 * [0] is the main groove, [1] the variation used on bars 5-8 of each 8. */
typedef struct {
    const char *kick[2];
    const char *snare[2];
    const char *ghost[2];
    const char *hat[2];
    const char *perc[2];
    const char *bass[2];
    const char *rhodes[2];
    const char *fill;   /* 16 chars, bar 4 of each 4: k s g r h c */
} Groove;

typedef struct {
    RadioTrackInfo info;
    BreakStyle break_style;
    BassStyle bass_style;
    TextureStyle tex_style;
    float swing;        /* 0.0 .. 0.35 microtiming delay on odd 16ths */
    float pad_bright;   /* base cutoff Hz for pads */
    float rhodes_gain;  /* electric piano presence */
    float arp_gain;     /* sparse chime / telemetry motif presence */
    int chord_count;    /* chords in progression A */
    int chord_bars;     /* bars per chord (0 = 2) */
    Chord chords[8];
    int chord_b_count;  /* progression B (breakdown / return); 0 = none */
    Chord chords_b[4];
    int8_t phrase[32];  /* two bars of sixteenths, MIDI note or zero for no attack */
    int8_t motif[8];    /* RatOS leitmotif notes (MIDI, 0 = rest) */
    int motif_every;    /* steps between motif notes (0 = 4) */
    int motif_prob;     /* percent (0 = 78) */
    int motif_mode;     /* 0 forward, 1 reversed on bars 9-16, 2 octave leaps */
    int8_t bass_off[4]; /* semitone offsets selected by bass digits */
    Groove g;
    bool rhodes_arp;    /* Rhodes plays single arpeggiated tones */
    bool ride_return;   /* ride cymbal returns in the groove phases */
    /* form (bars) */
    int intro_bars, ascent_bars, rest_at, rest_len, diss_bars, drum_enter, bass_enter;
    float rest_drum;    /* drum level in the breakdown (0 = default .32) */
    /* timbre (0 = engine default) */
    float kick_pitch, snare_pitch, hat_bright;
    float pad_sin, pad_saw, pad_tri, pad_detune, pad_attack, pad_lfo, trem_hz;
    float tine_ratio, tine_amt, rhodes_decay;
    float lead_ratio, lead_decay, lead_fm;
    float bass_glide, bass_decay, bass_harm, tex_gain;
} TrackSpec;

/* --- DSP building blocks ----------------------------------------------------- */

static inline uint32_t rng_next(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static inline float rng_unit(uint32_t *s)
{
    return (float)(rng_next(s) >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

static inline float midi_hz(int note)
{
    return 440.0f * powf(2.0f, ((float)note - 69.0f) / 12.0f);
}

static inline float nz(float v, float def)
{
    return v > 0.0f ? v : def;
}

static inline float clampf(float x, float lo, float hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}

/* Andrew Simper's Cytomic TPT State-Variable Filter (LP / BP / HP):
 * unconditionally stable across all sample rates, cutoffs and Q values. */
typedef struct {
    float ic1eq;
    float ic2eq;
} Svf;

static inline void svf_tick(Svf *f, float in, float cutoff_hz, float q, float sr,
                            float *lp, float *bp, float *hp)
{
    float fc = clampf(cutoff_hz, 25.0f, sr * 0.42f);
    float g = tanf(PI_F * fc / sr);
    float k = 1.0f / clampf(q, 0.5f, 8.0f);
    float a1 = 1.0f / (1.0f + g * (g + k));
    float a2 = g * a1;
    float a3 = g * a2;
    float v3 = in - f->ic2eq;
    float v1 = a1 * f->ic1eq + a2 * v3;
    float v2 = f->ic2eq + a2 * f->ic1eq + a3 * v3;
    f->ic1eq = 2.0f * v1 - f->ic1eq;
    f->ic2eq = 2.0f * v2 - f->ic2eq;
    if (lp != NULL) *lp = v2;
    if (bp != NULL) *bp = v1;
    if (hp != NULL) *hp = in - k * v1 - v2;
}

/* Simple 1-pole filter for low-cost high-pass sub swaps and pink noise. */
typedef struct {
    float z;
} OnePole;

static inline float onepole_lp(OnePole *p, float in, float coeff)
{
    p->z += coeff * (in - p->z);
    return p->z;
}

/* --- Drum voice bank --------------------------------------------------------- */

typedef enum {
    DRUM_KICK = 0,
    DRUM_SNARE,
    DRUM_GHOST,
    DRUM_HAT_C,
    DRUM_HAT_O,
    DRUM_RIDE,
    DRUM_SHAKER,
    DRUM_RIM,
    DRUM_VOICE_COUNT
} DrumKind;

typedef struct {
    bool active;
    int age;
    int length;
    double phase;
    double phase2;
    float pitch;
    float gain;
    float pan;    /* -1..1 */
    float bright; /* 0.4..1.4 */
    Svf filt;
    OnePole lp;
} DrumVoice;

/* --- Melodic & Harmonic Voices ----------------------------------------------- */

typedef struct {
    bool active;
    double p1, p2, p3;
    float freq;
    float env;
    float target;
    float attack;
    float release;
    float vel;
    float pan;
    int age;
} ToneVoice;

typedef struct {
    double p_sub;
    double p_a;
    double p_b;
    float cur_freq;
    float target_freq;
    float env;
    float vel;
    int hold;
    Svf filt;
} BassVoice;

/* --- Synthesis Deck (Two decks allow seamless DJ crossfades) ----------------- */

typedef struct {
    bool active;
    int track_id;
    int bar;
    int step;          /* 0..15 */
    double sample_pos; /* samples within current 16th step */
    double step_len;   /* nominal samples per 16th note */
    double lfo_pad;
    double lfo_trem;
    double lfo_tex;
    uint32_t rng;
    int arp_i;

    RadioPhase phase;
    int bar_in_phase;

    DrumVoice drums[DRUM_VOICE_COUNT];
    BassVoice bass;
    ToneVoice pad[MAX_VOICES];
    ToneVoice rhodes[MAX_VOICES];
    ToneVoice lead;

    Svf pad_filt_l;
    Svf pad_filt_r;
    Svf break_filt_l;
    Svf break_filt_r;
    OnePole sub_hpf_l; /* DJ sub-bass swap HPF during crossfades */
    OnePole sub_hpf_r;
    OnePole pink_l[3];
    OnePole pink_r[3];
} Deck;

/* --- Master Stereo Effects --------------------------------------------------- */

typedef struct {
    float buf_l[DELAY_MAX];
    float buf_r[DELAY_MAX];
    int write;
    OnePole damp_l;
    OnePole damp_r;
} StereoDelay;

typedef struct {
    float comb_l[REV_COMBS][REV_COMB_MAX];
    float comb_r[REV_COMBS][REV_COMB_MAX];
    int c_idx_l[REV_COMBS];
    int c_idx_r[REV_COMBS];
    int c_len_l[REV_COMBS];
    int c_len_r[REV_COMBS];
    float c_filt_l[REV_COMBS];
    float c_filt_r[REV_COMBS];

    float ap_l[REV_APS][REV_AP_MAX];
    float ap_r[REV_APS][REV_AP_MAX];
    int a_idx_l[REV_APS];
    int a_idx_r[REV_APS];
    int a_len_l[REV_APS];
    int a_len_r[REV_APS];
} StereoReverb;

struct RadioEngine {
    int sample_rate;
    uint32_t rng;
    RadioMode mode;
    RadioContext ctx;
    RadioContext pending_ctx;
    float ctx_hold_sec;       /* hysteresis timer before reacting to context */
    float switch_cooldown;    /* prevents frequent track jumps */
    int intensity;            /* 0 = low, 1 = normal, 2 = vivid */

    /* Smoothly interpolated global performance controls */
    float sm_drum_gain;
    float sm_drum_bright;
    float sm_pad_open;
    float sm_bass_gain;
    float sm_fx_wet;

    Deck decks[2];
    int cur_deck;
    bool transitioning;
    float xfade;              /* 0.0 -> 1.0 */
    float xfade_dur;          /* seconds */

    /* Shuffle bag & playback history */
    int bag[RADIO_TRACK_COUNT];
    int bag_pos;
    int history[RADIO_HISTORY_LEN];
    int history_count;
    uint32_t change_serial;
    int tracks_played;
    int transitions_done;

    /* Master stereo bus */
    StereoDelay delay;
    StereoReverb reverb;
    OnePole dc_l, dc_r;
    OnePole air_l, air_r;
    float lim_gain;
};

extern const TrackSpec radio_tracks[RADIO_TRACK_COUNT];
void radio_drum_trigger(DrumVoice *v, int sr, DrumKind kind, float vel, float pitch_mul, float pan, float bright);
void radio_drum_tick(DrumVoice *v, DrumKind kind, int sr, uint32_t *rng, float *out_l, float *out_r, float *rev_send);
void radio_reverb_init(StereoReverb *rv, int sr);
void radio_reverb_process(StereoReverb *rv, float in_l, float in_r, float *out_l, float *out_r);
void radio_delay_process(StereoDelay *d, float in_l, float in_r, int tap_l, int tap_r,
                   float *out_l, float *out_r);
void radio_deck_start(Deck *d, int track_id, int sample_rate, uint32_t seed, int start_bar);
void radio_deck_step(Deck *d, int sr, float energy, RadioMode mode);
void radio_deck_sample(Deck *d, int sr, float energy, RadioMode mode, float pad_open,
                 float sub_cut_coeff, float *dry_l, float *dry_r,
                 float *del_l, float *del_r, float *rev_l, float *rev_r);
void radio_refill_bag(RadioEngine *r);
void radio_record_history(RadioEngine *r, int track_id);
int radio_pick_next(RadioEngine *r, bool prefer_context);
void radio_start_transition(RadioEngine *r, int next_track, float fade_sec);

#endif
