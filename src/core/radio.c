#include "core/radio.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TAU 6.28318530717958647692
#define PI_F 3.14159265358979323846f
#define STEPS_PER_BAR 16
#define MAX_VOICES 5
#define DELAY_MAX 32768 /* power of 2: > 0.68s at 48 kHz */
#define DELAY_MASK (DELAY_MAX - 1)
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

typedef struct {
    RadioTrackInfo info;
    BreakStyle break_style;
    BassStyle bass_style;
    TextureStyle tex_style;
    float swing;        /* 0.0 .. 0.35 microtiming delay on odd 16ths */
    float pad_bright;   /* base cutoff Hz for pads */
    float rhodes_gain;  /* electric piano presence */
    float arp_gain;     /* sparse chime / telemetry motif presence */
    int chord_count;    /* 4 or 8 chords, 2 bars per chord */
    Chord chords[8];
    int8_t motif[8];    /* RatOS leitmotif notes (MIDI, 0 = rest) */
    int8_t bass_off[4]; /* subtle root/fifth/octave offsets across 16 steps */
} TrackSpec;

/* Ten original RatOS compositions inspired by Logical Progression,
 * Good Looking Records, atmospheric liquid DnB and 90s/Y2K console audio. */
static const TrackSpec tracks[RADIO_TRACK_COUNT] = {
    /* 0: Cold Boot (Sector 0) — D Dorian, 160 BPM, spacious ambient jungle */
    {
        .info = {0, "Cold Boot (Sector 0)",
                 {"RAT-FM · Inicialização · D Dórico", "RAT-FM · Cold Boot · D Dorian"},
                 "Dm9", 160, 144,
                 CTX_BIT(RADIO_CTX_BOOT) | CTX_BIT(RADIO_CTX_TITLE) | CTX_BIT(RADIO_CTX_DESK), 0.35f},
        .break_style = BREAK_HALFTIME_DUB,
        .bass_style = BASS_PURE_SUB,
        .tex_style = TEX_RADIO_DRIFT,
        .swing = 0.14f, .pad_bright = 1050.0f, .rhodes_gain = 0.36f, .arp_gain = 0.24f,
        .chord_count = 4,
        .chords = {
            {38, {57, 60, 64, 69}}, /* Dm9: A C E A */
            {36, {55, 60, 62, 67}}, /* Csus2/add9 */
            {34, {53, 57, 60, 64}}, /* Bbmaj7#11 feel */
            {33, {55, 57, 60, 64}}, /* Am7 */
        },
        .motif = {74, 0, 76, 0, 81, 79, 0, 72}, /* RatOS boot interval */
        .bass_off = {0, 0, 7, 0},
    },
    /* 1: Phosphor Midnight — C minor 9, 164 BPM, warm nocturnal liquid */
    {
        .info = {1, "Phosphor Midnight",
                 {"RAT-FM · Terminal Noturno · Cm9", "RAT-FM · Midnight Terminal · Cm9"},
                 "Cm9", 164, 160,
                 CTX_BIT(RADIO_CTX_TITLE) | CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_STUDIO), 0.48f},
        .break_style = BREAK_LIQUID_ROLL,
        .bass_style = BASS_UPRIGHT_SUB,
        .tex_style = TEX_RAIN_CRT,
        .swing = 0.18f, .pad_bright = 1200.0f, .rhodes_gain = 0.44f, .arp_gain = 0.16f,
        .chord_count = 4,
        .chords = {
            {36, {55, 58, 62, 63}}, /* Cm9 */
            {32, {55, 58, 60, 63}}, /* Abmaj9 */
            {34, {53, 57, 60, 62}}, /* Bbadd9 */
            {31, {53, 55, 58, 62}}, /* Gm7 */
        },
        .motif = {72, 74, 0, 79, 0, 75, 74, 0},
        .bass_off = {0, 0, 7, 12},
    },
    /* 2: R-07's Corridor — F# Dorian, 168 BPM, curious jazzstep */
    {
        .info = {2, "R-07's Corridor",
                 {"RAT-FM · Corredor de Dados · F#m9", "RAT-FM · Data Corridor · F#m9"},
                 "F#m9", 168, 160,
                 CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_STORY) | CTX_BIT(RADIO_CTX_STUDIO), 0.56f},
        .break_style = BREAK_THINK_SHUFFLE,
        .bass_style = BASS_UPRIGHT_SUB,
        .tex_style = TEX_TAPE_HUM,
        .swing = 0.20f, .pad_bright = 1350.0f, .rhodes_gain = 0.46f, .arp_gain = 0.22f,
        .chord_count = 4,
        .chords = {
            {42, {57, 61, 64, 68}}, /* F#m9 */
            {40, {56, 59, 63, 66}}, /* Emaj9 */
            {38, {54, 57, 61, 64}}, /* Dmaj9 */
            {37, {56, 59, 61, 64}}, /* C#m7 */
        },
        .motif = {66, 71, 73, 0, 78, 0, 76, 73}, /* R-07 curious ascending 4th-5th */
        .bass_off = {0, 7, 0, 10},
    },
    /* 3: Stack Frame Drift — A minor 11, 166 BPM, deep coding flow */
    {
        .info = {3, "Stack Frame Drift",
                 {"RAT-FM · Foco Profundo · Am11", "RAT-FM · Deep Focus · Am11"},
                 "Am11", 166, 176,
                 CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_DESK), 0.46f},
        .break_style = BREAK_LIQUID_ROLL,
        .bass_style = BASS_PURE_SUB,
        .tex_style = TEX_RAIN_CRT,
        .swing = 0.16f, .pad_bright = 1100.0f, .rhodes_gain = 0.42f, .arp_gain = 0.14f,
        .chord_count = 4,
        .chords = {
            {33, {55, 59, 60, 62}}, /* Am11 */
            {29, {53, 57, 60, 64}}, /* Fmaj7 */
            {31, {55, 59, 62, 64}}, /* G6/9 */
            {36, {55, 59, 62, 64}}, /* Cmaj9 */
        },
        .motif = {69, 0, 72, 74, 0, 76, 0, 71},
        .bass_off = {0, 0, 7, 5},
    },
    /* 4: Pointers in the Rain — Eb major 9, 170 BPM, melancholic liquid */
    {
        .info = {4, "Pointers in the Rain",
                 {"RAT-FM · Chuva no CRT · Ebmaj9", "RAT-FM · Rain on CRT · Ebmaj9"},
                 "Ebmaj9", 170, 176,
                 CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_DEFEAT), 0.54f},
        .break_style = BREAK_LIQUID_ROLL,
        .bass_style = BASS_ANALOG_WARM,
        .tex_style = TEX_RAIN_CRT,
        .swing = 0.19f, .pad_bright = 1280.0f, .rhodes_gain = 0.48f, .arp_gain = 0.18f,
        .chord_count = 4,
        .chords = {
            {39, {55, 58, 62, 65}}, /* Ebmaj9 */
            {36, {55, 58, 62, 63}}, /* Cm9 */
            {32, {55, 58, 60, 63}}, /* Abmaj9 */
            {34, {53, 56, 60, 63}}, /* Bb9sus4 */
        },
        .motif = {75, 74, 0, 70, 0, 72, 74, 0},
        .bass_off = {0, 7, 0, 12},
    },
    /* 5: Keith's Archive — G minor 9, 162 BPM, nostalgic tape ambient jungle */
    {
        .info = {5, "Keith's Archive",
                 {"RAT-FM · Arquivos de Keith · Gm9", "RAT-FM · Keith's Archive · Gm9"},
                 "Gm9", 162, 160,
                 CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_STORY) | CTX_BIT(RADIO_CTX_DEFEAT), 0.44f},
        .break_style = BREAK_PHOTEK_STEP,
        .bass_style = BASS_PURE_SUB,
        .tex_style = TEX_TAPE_HUM,
        .swing = 0.15f, .pad_bright = 1020.0f, .rhodes_gain = 0.40f, .arp_gain = 0.25f,
        .chord_count = 4,
        .chords = {
            {31, {53, 57, 58, 62}}, /* Gm9 */
            {39, {55, 58, 62, 65}}, /* Ebmaj9 */
            {36, {55, 58, 60, 62}}, /* Cm9 */
            {38, {54, 57, 60, 62}}, /* D7sus / D9 */
        },
        .motif = {77, 74, 0, 70, 69, 0, 67, 0}, /* Keith descending nostalgia */
        .bass_off = {0, 0, 5, 7},
    },
    /* 6: Scrapyard Telemetry — B minor 9, 172 BPM, kinetic arena prep */
    {
        .info = {6, "Scrapyard Telemetry",
                 {"RAT-FM · Telemetria da Arena · Bm9", "RAT-FM · Arena Telemetry · Bm9"},
                 "Bm9", 172, 160,
                 CTX_BIT(RADIO_CTX_ARENA_PREP) | CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_STORY), 0.68f},
        .break_style = BREAK_THINK_SHUFFLE,
        .bass_style = BASS_ANALOG_WARM,
        .tex_style = TEX_RADIO_DRIFT,
        .swing = 0.17f, .pad_bright = 1480.0f, .rhodes_gain = 0.38f, .arp_gain = 0.26f,
        .chord_count = 4,
        .chords = {
            {35, {57, 61, 62, 66}}, /* Bm9 */
            {31, {54, 59, 62, 66}}, /* Gmaj7 */
            {33, {55, 59, 61, 64}}, /* A13 */
            {30, {54, 57, 61, 64}}, /* F#m7 */
        },
        .motif = {71, 0, 74, 78, 0, 76, 73, 0},
        .bass_off = {0, 7, 10, 0},
    },
    /* 7: Colony Transmission — E Dorian, 174 BPM, lush atmospheric jungle */
    {
        .info = {7, "Colony Transmission",
                 {"RAT-FM · Transmissão da Colônia · Em9", "RAT-FM · Colony Transmission · Em9"},
                 "Em9", 174, 176,
                 CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_BATTLE) | CTX_BIT(RADIO_CTX_STORY), 0.78f},
        .break_style = BREAK_AMEN_CHOP,
        .bass_style = BASS_SMOOTH_REESE,
        .tex_style = TEX_RADIO_DRIFT,
        .swing = 0.16f, .pad_bright = 1580.0f, .rhodes_gain = 0.34f, .arp_gain = 0.22f,
        .chord_count = 4,
        .chords = {
            {40, {55, 59, 62, 66}}, /* Em9 */
            {36, {55, 59, 62, 64}}, /* Cmaj9 */
            {38, {54, 57, 62, 64}}, /* Dadd9 */
            {35, {54, 57, 59, 62}}, /* Bm7 */
        },
        .motif = {76, 79, 0, 83, 81, 0, 78, 76}, /* Arena driving Dorian cell */
        .bass_off = {0, 0, 7, 12},
    },
    /* 8: Sector 7 Siege — F minor 9, 176 BPM, intelligent battle jungle */
    {
        .info = {8, "Sector 7 Siege",
                 {"RAT-FM · Cerco ao Setor 7 · Fm9", "RAT-FM · Sector 7 Siege · Fm9"},
                 "Fm9", 176, 160,
                 CTX_BIT(RADIO_CTX_BATTLE) | CTX_BIT(RADIO_CTX_CRITICAL) | CTX_BIT(RADIO_CTX_ARENA), 0.88f},
        .break_style = BREAK_AMEN_CHOP,
        .bass_style = BASS_SMOOTH_REESE,
        .tex_style = TEX_TAPE_HUM,
        .swing = 0.14f, .pad_bright = 1650.0f, .rhodes_gain = 0.30f, .arp_gain = 0.24f,
        .chord_count = 4,
        .chords = {
            {29, {56, 60, 63, 67}}, /* Fm9 */
            {37, {56, 60, 63, 65}}, /* Dbmaj9 */
            {39, {55, 58, 63, 65}}, /* Ebadd9 */
            {36, {55, 58, 60, 63}}, /* Cm7 */
        },
        .motif = {77, 0, 80, 79, 0, 75, 72, 0},
        .bass_off = {0, 7, 0, 10},
    },
    /* 9: Dawn Over the Heap — Ab major 9, 162 BPM, luminous hope & resolution */
    {
        .info = {9, "Dawn Over the Heap",
                 {"RAT-FM · Amanhecer na Heap · Abmaj9", "RAT-FM · Dawn Over the Heap · Abmaj9"},
                 "Abmaj9", 162, 160,
                 CTX_BIT(RADIO_CTX_VICTORY) | CTX_BIT(RADIO_CTX_TITLE) | CTX_BIT(RADIO_CTX_DESK), 0.50f},
        .break_style = BREAK_LIQUID_ROLL,
        .bass_style = BASS_UPRIGHT_SUB,
        .tex_style = TEX_CLEAN_AIR,
        .swing = 0.20f, .pad_bright = 1420.0f, .rhodes_gain = 0.50f, .arp_gain = 0.24f,
        .chord_count = 4,
        .chords = {
            {32, {55, 58, 60, 63}}, /* Abmaj9 */
            {37, {56, 60, 63, 65}}, /* Dbmaj9 */
            {34, {53, 56, 60, 63}}, /* Bbm9 */
            {39, {55, 58, 60, 63}}, /* Eb13sus */
        },
        .motif = {75, 79, 80, 0, 84, 0, 82, 79}, /* Hope Lydian-major shimmer */
        .bass_off = {0, 0, 7, 12},
    },
};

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

static void drum_trigger(DrumVoice *v, int sr, DrumKind kind, float vel, float pitch_mul, float pan, float bright)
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

static void drum_tick(DrumVoice *v, DrumKind kind, int sr, uint32_t *rng, float *out_l, float *out_r, float *rev_send)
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

/* --- Metadata accessors ------------------------------------------------------ */

const RadioTrackInfo *radio_track_info(int track_id)
{
    if (track_id < 0 || track_id >= RADIO_TRACK_COUNT) {
        return &tracks[0].info;
    }
    return &tracks[track_id].info;
}

const char *radio_mode_name(RadioMode mode, Lang lang)
{
    static const char *const names[RADIO_MODE_COUNT][LANG_COUNT] = {
        [RADIO_MODE_ADAPTIVE] = {"Adaptativo", "Adaptive"},
        [RADIO_MODE_FOCUS]    = {"Concentração", "Focus"},
        [RADIO_MODE_AMBIENT]  = {"Ambient", "Ambient"},
        [RADIO_MODE_JUNGLE]   = {"Jungle contínuo", "Continuous Jungle"},
    };
    int m = (int)mode;
    if (m < 0 || m >= RADIO_MODE_COUNT) m = 0;
    return names[m][lang == LANG_EN ? LANG_EN : LANG_PT];
}

const char *radio_phase_name(RadioPhase phase)
{
    static const char *const names[RADIO_PHASE_COUNT] = {
        "Immersion", "Ascent", "Trance", "Rest", "Return", "Dissolution"
    };
    int p = (int)phase;
    return (p >= 0 && p < RADIO_PHASE_COUNT) ? names[p] : "Trance";
}

/* --- Reverb & Delay init ----------------------------------------------------- */

static void reverb_init(StereoReverb *rv, int sr)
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

static void reverb_process(StereoReverb *rv, float in_l, float in_r, float *out_l, float *out_r)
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

static void delay_process(StereoDelay *d, float in_l, float in_r, int tap_l, int tap_r,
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

/* --- Deck initialization & musical evolution --------------------------------- */

static RadioPhase phase_for_bar(int bar, int total_bars)
{
    if (bar < 16) return RADIO_PHASE_IMMERSION;
    if (bar < 32) return RADIO_PHASE_ASCENT;
    if (bar < total_bars / 2) return RADIO_PHASE_TRANCE;
    if (bar < total_bars / 2 + 16) return RADIO_PHASE_REST;
    if (bar < total_bars - 16) return RADIO_PHASE_RETURN;
    return RADIO_PHASE_DISSOLUTION;
}

static void deck_start(Deck *d, int track_id, int sample_rate, uint32_t seed, int start_bar)
{
    memset(d, 0, sizeof *d);
    d->active = true;
    d->track_id = (track_id >= 0 && track_id < RADIO_TRACK_COUNT) ? track_id : 0;
    const TrackSpec *t = &tracks[d->track_id];
    d->bar = start_bar;
    d->step = -1; /* triggers bar 0 step 0 immediately on first sample */
    d->sample_pos = 0.0;
    d->step_len = (double)sample_rate * 60.0 / (double)t->info.bpm / 4.0;
    d->rng = seed | 1u;
    d->phase = phase_for_bar(d->bar, t->info.bars_total);
    d->bass.cur_freq = midi_hz(t->chords[0].root);
    d->bass.target_freq = d->bass.cur_freq;
}

/* Triggers Rhodes & Pad chords on chord changes / syncopated stabs. */
static void trigger_pad_chord(Deck *d, const TrackSpec *t, const Chord *c, float energy)
{
    static const float pans[MAX_VOICES] = {-0.55f, -0.22f, 0.22f, 0.55f, 0.0f};
    /* 4 upper jazz notes + 1 octave-up shimmer root */
    int notes[MAX_VOICES] = {c->notes[0], c->notes[1], c->notes[2], c->notes[3], c->root + 24};
    for (int i = 0; i < MAX_VOICES; i++) {
        ToneVoice *v = &d->pad[i];
        v->active = true;
        v->freq = midi_hz(notes[i]);
        v->target = (i == 4 ? 0.14f : 0.24f) * (0.75f + 0.25f * energy);
        v->attack = 0.000045f; /* gentle 0.5s swell */
        v->release = 0.000018f;
        v->pan = pans[i];
    }
    (void)t;
}

static void trigger_rhodes_chord(Deck *d, const TrackSpec *t, const Chord *c, float vel, bool invert)
{
    static const float pans[4] = {-0.40f, -0.14f, 0.14f, 0.40f};
    for (int i = 0; i < 4; i++) {
        ToneVoice *v = &d->rhodes[i];
        int midi = c->notes[i] + (invert && i == 0 ? 12 : 0);
        v->active = true;
        v->freq = midi_hz(midi);
        v->env = 1.0f;
        v->vel = vel * t->rhodes_gain;
        v->pan = pans[i];
        v->age = 0;
        v->p1 = 0.0;
        v->p2 = 0.0;
    }
}

static void trigger_lead_note(Deck *d, int midi, float vel, float pan)
{
    ToneVoice *v = &d->lead;
    v->active = true;
    v->freq = midi_hz(midi);
    v->env = 1.0f;
    v->vel = vel;
    v->pan = pan;
    v->age = 0;
    v->p1 = 0.0;
    v->p2 = 0.0;
}

static void trigger_bass_note(Deck *d, int midi, float vel, int hold_samples)
{
    d->bass.target_freq = midi_hz(midi);
    d->bass.vel = vel;
    d->bass.hold = hold_samples;
    if (d->bass.env < 0.05f) {
        d->bass.cur_freq = d->bass.target_freq;
    }
}

/* Multi-timescale breakbeat + harmony + motif sequencer triggered each 16th. */
static void deck_step(Deck *d, int sr, float energy, RadioMode mode)
{
    const TrackSpec *t = &tracks[d->track_id];
    int bar = d->bar;
    int step = d->step;
    d->phase = phase_for_bar(bar, t->info.bars_total);

    int chord_idx = (bar / 2) % t->chord_count;
    const Chord *ch = &t->chords[chord_idx];
    bool chord_start = (bar % 2 == 0) && (step == 0);
    bool bar4_fill = ((bar % 4) == 3);
    bool bar8_var = ((bar % 8) >= 4);
    bool bar16_var = ((bar % 16) >= 8);

    /* Phase energy shaping: natural waves without jarring drops */
    float phase_drum = 1.0f;
    float phase_bass = 1.0f;
    float phase_rhodes = 1.0f;
    switch (d->phase) {
    case RADIO_PHASE_IMMERSION:
        phase_drum = (bar < 8) ? 0.0f : 0.45f * (float)(bar - 7) / 8.0f;
        phase_bass = (bar < 12) ? 0.0f : 0.65f;
        phase_rhodes = 0.85f;
        break;
    case RADIO_PHASE_ASCENT:
        phase_drum = 0.72f + 0.28f * (float)(bar - 16) / 16.0f;
        phase_bass = 0.90f;
        phase_rhodes = 0.95f;
        break;
    case RADIO_PHASE_TRANCE:
        phase_drum = 1.0f;
        phase_bass = 1.0f;
        phase_rhodes = 0.90f;
        break;
    case RADIO_PHASE_REST:
        /* Lush breakdown: drop kick & sub softly, let Rhodes & pads breathe */
        phase_drum = 0.32f;
        phase_bass = (bar % 16 < 12) ? 0.25f : 0.65f;
        phase_rhodes = 1.15f;
        break;
    case RADIO_PHASE_RETURN:
        phase_drum = 1.05f;
        phase_bass = 1.05f;
        phase_rhodes = 1.00f;
        break;
    case RADIO_PHASE_DISSOLUTION:
        phase_drum = clampf(1.0f - (float)(bar - (t->info.bars_total - 16)) / 16.0f, 0.15f, 1.0f);
        phase_bass = 0.65f;
        phase_rhodes = 0.90f;
        break;
    default: break;
    }

    if (mode == RADIO_MODE_JUNGLE && phase_drum < 0.75f) {
        phase_drum = 0.78f; /* keep the break rolling in Continuous Jungle mode */
        phase_bass = phase_bass < 0.8f ? 0.85f : phase_bass;
    } else if (mode == RADIO_MODE_AMBIENT) {
        phase_drum *= 0.28f;
        phase_rhodes *= 1.12f;
    }

    /* 1. Lush Pad chord on every 2-bar change */
    if (chord_start) {
        trigger_pad_chord(d, t, ch, energy);
    }

    /* 2. Suitcase Rhodes: lazy jazz-inflected syncopations */
    bool rhodes_hit = false;
    float rhodes_vel = 0.0f;
    if (step == 0 && (bar % 2 == 0)) {
        rhodes_hit = true;
        rhodes_vel = 0.82f;
    } else if (step == 6 && (bar % 2 == 0)) {
        rhodes_hit = true;
        rhodes_vel = 0.48f;
    } else if (step == 10 && (bar % 2 == 1) && bar8_var) {
        rhodes_hit = true;
        rhodes_vel = 0.56f;
    } else if (step == 14 && (bar % 4 == 1) && d->phase != RADIO_PHASE_IMMERSION) {
        rhodes_hit = true;
        rhodes_vel = 0.42f;
    }
    if (rhodes_hit) {
        trigger_rhodes_chord(d, t, ch, rhodes_vel * phase_rhodes, bar16_var);
    }

    /* 3. Sparse RatOS Leitmotif / Telemetry Chimes (delayed & reverberated) */
    if (t->arp_gain > 0.0f && (d->phase == RADIO_PHASE_IMMERSION || d->phase == RADIO_PHASE_REST ||
                               d->phase == RADIO_PHASE_RETURN || (d->phase == RADIO_PHASE_TRANCE && bar16_var))) {
        if ((step % 4 == 0) && ((bar % 2) == 0 || d->phase == RADIO_PHASE_RETURN)) {
            int m_idx = ((bar % 2) * 4 + (step / 4)) & 7;
            int note = t->motif[m_idx];
            if (note > 0 && ((rng_next(&d->rng) % 100u) < 78u)) {
                int shift = (bar % 16 == 12) ? 12 : 0;
                float pan = ((step / 4) % 2 == 0) ? -0.38f : 0.38f;
                trigger_lead_note(d, note + shift, t->arp_gain * 0.55f, pan);
            }
        }
    }

    /* 4. Deep Sub-Bass + Upright/Reese movement */
    if (phase_bass > 0.05f) {
        int sub_note = ch->root;
        bool bass_hit = false;
        float bvel = 0.0f;
        int hold = (int)(d->step_len * 5.5);

        if (step == 0) {
            bass_hit = true;
            bvel = 0.92f;
            hold = (int)(d->step_len * 6.5);
        } else if (step == 6 && bar8_var) {
            bass_hit = true;
            sub_note += t->bass_off[1];
            bvel = 0.68f;
            hold = (int)(d->step_len * 3.5);
        } else if (step == 10) {
            bass_hit = true;
            sub_note += t->bass_off[2];
            bvel = 0.78f;
            hold = (int)(d->step_len * 4.2);
        } else if (step == 14 && bar4_fill) {
            bass_hit = true;
            sub_note += t->bass_off[3];
            bvel = 0.62f;
            hold = (int)(d->step_len * 2.2);
        }
        if (bass_hit) {
            trigger_bass_note(d, sub_note, bvel * phase_bass, hold);
        }
    }

    /* 5. Drum Breakbeat Engine with micro-variations & fills */
    if (phase_drum > 0.05f) {
        float dg = phase_drum * (0.78f + 0.28f * energy);
        float vel_jit = 0.90f + 0.18f * (0.5f + 0.5f * rng_unit(&d->rng));
        float br = (mode == RADIO_MODE_FOCUS) ? 0.78f : 0.96f;
        bool breakdown = (d->phase == RADIO_PHASE_REST);

        /* Kick pattern by break style */
        bool do_kick = false;
        float k_vel = 0.0f;
        if (!breakdown) {
            if (t->break_style == BREAK_HALFTIME_DUB) {
                if (step == 0) { do_kick = true; k_vel = 0.92f; }
                else if (step == 10 && bar8_var) { do_kick = true; k_vel = 0.68f; }
            } else if (t->break_style == BREAK_AMEN_CHOP) {
                if (step == 0) { do_kick = true; k_vel = 0.96f; }
                else if (step == 2 && (bar % 2 == 1)) { do_kick = true; k_vel = 0.62f; }
                else if (step == 10) { do_kick = true; k_vel = 0.88f; }
                else if (step == 11 && bar4_fill) { do_kick = true; k_vel = 0.54f; }
            } else if (t->break_style == BREAK_PHOTEK_STEP) {
                if (step == 0) { do_kick = true; k_vel = 0.90f; }
                else if (step == 6 && bar16_var) { do_kick = true; k_vel = 0.60f; }
                else if (step == 10) { do_kick = true; k_vel = 0.82f; }
            } else {
                /* Liquid roll & Think shuffle: classic rolling two-step */
                if (step == 0) { do_kick = true; k_vel = 0.94f; }
                else if (step == 10) { do_kick = true; k_vel = 0.86f; }
                else if (step == 14 && bar4_fill && (bar % 8 == 7)) { do_kick = true; k_vel = 0.55f; }
            }
        }
        if (do_kick) {
            drum_trigger(&d->drums[DRUM_KICK], sr, DRUM_KICK, k_vel * dg * vel_jit, 1.0f, 0.0f, br);
        }

        /* Main snare + ghost snares + 4-bar fills */
        if (t->break_style == BREAK_HALFTIME_DUB) {
            if (step == 8) {
                drum_trigger(&d->drums[DRUM_SNARE], sr, DRUM_SNARE, 0.78f * dg * vel_jit, 0.96f, 0.0f, br);
            } else if (step == 14 && bar4_fill) {
                drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, 0.55f * dg, 1.0f, 0.25f, br);
            }
        } else {
            if (!breakdown && (step == 4 || step == 12)) {
                float pitch = (step == 12 && bar4_fill) ? 1.05f : 1.0f;
                drum_trigger(&d->drums[DRUM_SNARE], sr, DRUM_SNARE, 0.86f * dg * vel_jit, pitch, 0.0f, br);
            }
            /* Iconic jungle ghost-note roll (steps 7, 9, 15 and fills) */
            if (step == 7 || (step == 9 && (t->break_style == BREAK_AMEN_CHOP || bar8_var)) ||
                (step == 15 && (bar % 2 == 1 || t->break_style == BREAK_THINK_SHUFFLE))) {
                float gvel = (step == 7 ? 0.38f : 0.30f) * dg * vel_jit;
                float gpitch = 1.06f + 0.06f * rng_unit(&d->rng);
                drum_trigger(&d->drums[DRUM_GHOST], sr, DRUM_GHOST, gvel, gpitch, step == 7 ? -0.16f : 0.16f, br);
            }
            if (bar4_fill && (step == 13 || step == 14) && t->break_style == BREAK_AMEN_CHOP) {
                drum_trigger(&d->drums[DRUM_GHOST], sr, DRUM_GHOST, 0.42f * dg, 1.12f, -0.10f, br);
            }
        }

        /* Hi-hats, Think shakers & Good Looking brushed rides */
        if (step % 2 == 0) {
            bool accent = (step % 4 == 2);
            float hvel = (accent ? 0.52f : 0.30f) * dg * vel_jit;
            drum_trigger(&d->drums[DRUM_HAT_C], sr, DRUM_HAT_C, hvel, 1.0f, 0.22f, br);
        }
        if ((t->break_style == BREAK_THINK_SHUFFLE || t->break_style == BREAK_LIQUID_ROLL) && (step % 2 == 1)) {
            drum_trigger(&d->drums[DRUM_SHAKER], sr, DRUM_SHAKER, 0.34f * dg * vel_jit, 1.0f, -0.26f, br);
        }
        if ((d->phase == RADIO_PHASE_RETURN || (d->phase == RADIO_PHASE_TRANCE && bar8_var)) && (step % 4 == 2)) {
            drum_trigger(&d->drums[DRUM_RIDE], sr, DRUM_RIDE, 0.44f * dg * vel_jit, 1.0f, -0.32f, br);
        }
        if (step == 14 && bar4_fill && !breakdown) {
            drum_trigger(&d->drums[DRUM_HAT_O], sr, DRUM_HAT_O, 0.38f * dg, 1.0f, 0.28f, br);
        }
        if (t->break_style == BREAK_PHOTEK_STEP && (step == 3 || step == 11)) {
            drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, 0.42f * dg, step == 3 ? 1.0f : 1.18f, -0.30f, br);
        }
    }
}

/* Renders one stereo sample from a Deck, returning wet sends for shared FX. */
static void deck_sample(Deck *d, int sr, float energy, RadioMode mode, float pad_open,
                        float sub_cut_coeff, float *dry_l, float *dry_r,
                        float *del_l, float *del_r, float *rev_l, float *rev_r)
{
    if (!d->active) {
        *dry_l = *dry_r = *del_l = *del_r = *rev_l = *rev_r = 0.0f;
        return;
    }

    const TrackSpec *t = &tracks[d->track_id];
    float sr_f = (float)sr;

    /* Advance musical step clock with subtle swing on odd 16th notes */
    if (d->step < 0) {
        d->step = 0;
        deck_step(d, sr, energy, mode);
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
            deck_step(d, sr, energy, mode);
        }
    }

    /* Slow organic LFOs */
    d->lfo_pad += TAU * 0.085 / (double)sr;
    if (d->lfo_pad > TAU) d->lfo_pad -= TAU;
    d->lfo_trem += TAU * 2.65 / (double)sr;
    if (d->lfo_trem > TAU) d->lfo_trem -= TAU;
    d->lfo_tex += TAU * 0.04 / (double)sr;
    if (d->lfo_tex > TAU) d->lfo_tex -= TAU;

    /* 1. Drums */
    float dr_l = 0.0f, dr_r = 0.0f, dr_rev = 0.0f;
    for (int i = 0; i < DRUM_VOICE_COUNT; i++) {
        drum_tick(&d->drums[i], (DrumKind)i, sr, &d->rng, &dr_l, &dr_r, &dr_rev);
    }
    /* Gentle LPF sweep on drums during Immersion / Rest / Dissolution */
    float break_cut = 14500.0f;
    if (d->phase == RADIO_PHASE_IMMERSION) break_cut = 1800.0f + (float)d->bar * 520.0f;
    else if (d->phase == RADIO_PHASE_REST) break_cut = 2200.0f;
    else if (d->phase == RADIO_PHASE_DISSOLUTION) break_cut = 3600.0f;
    if (mode == RADIO_MODE_FOCUS && break_cut > 9200.0f) break_cut = 9200.0f;
    if (break_cut < 12000.0f) {
        svf_tick(&d->break_filt_l, dr_l, break_cut, 0.85f, sr_f, &dr_l, NULL, NULL);
        svf_tick(&d->break_filt_r, dr_r, break_cut, 0.85f, sr_f, &dr_r, NULL, NULL);
    }

    /* 2. Sub-Bass + Upright / Smooth Reese */
    BassVoice *b = &d->bass;
    float bass_mono = 0.0f;
    float bass_side = 0.0f;
    b->cur_freq += (b->target_freq - b->cur_freq) * (120.0f / sr_f); /* smooth glide */
    if (b->hold > 0) {
        b->hold--;
        b->env += (b->vel - b->env) * (95.0f / sr_f); /* soft click-free attack */
    } else {
        b->env *= expf(-11.0f / sr_f);
    }
    if (b->env > 0.0005f) {
        b->p_sub += TAU * (double)b->cur_freq / (double)sr;
        if (b->p_sub > TAU) b->p_sub -= TAU;
        float sub = sinf((float)b->p_sub);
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
            bass_side = (saw1 - saw2) * 0.03f * b->env; /* subtle stereo shimmer above sub */
        }
        bass_mono = (sub * 0.28f + upper * 0.32f) * b->env;
    }

    /* 3. Atmospheric Pads (3 detuned oscillators per voice + resonant LPF) */
    float pd_l = 0.0f, pd_r = 0.0f;
    for (int i = 0; i < MAX_VOICES; i++) {
        ToneVoice *v = &d->pad[i];
        if (!v->active) continue;
        v->env += (v->target - v->env) * (v->target > v->env ? v->attack : v->release);
        double f = (double)v->freq;
        v->p1 += TAU * f / (double)sr;
        v->p2 += TAU * (f * 1.0042) / (double)sr;
        v->p3 += TAU * (f * 0.9961) / (double)sr;
        if (v->p1 > TAU) v->p1 -= TAU;
        if (v->p2 > TAU) v->p2 -= TAU;
        if (v->p3 > TAU) v->p3 -= TAU;
        /* Warm analog-digital ROMpler blend (sine + soft saw + glassy 2nd harmonic) */
        float saw = (float)(v->p2 / TAU) * 2.0f - 1.0f;
        float tri = 1.0f - fabsf((float)(v->p3 / TAU) * 4.0f - 2.0f);
        float w = (sinf((float)v->p1) * 0.44f + saw * 0.34f + tri * 0.22f) * v->env * 0.36f;
        float pl = cosf((v->pan + 1.0f) * 0.25f * PI_F);
        float pr = sinf((v->pan + 1.0f) * 0.25f * PI_F);
        pd_l += w * pl;
        pd_r += w * pr;
    }
    float pad_cut = t->pad_bright * 1.55f * pad_open * (0.76f + 0.28f * sinf((float)d->lfo_pad));
    svf_tick(&d->pad_filt_l, pd_l, pad_cut, 1.20f, sr_f, &pd_l, NULL, NULL);
    svf_tick(&d->pad_filt_r, pd_r, pad_cut * 1.04f, 1.20f, sr_f, &pd_r, NULL, NULL);

    /* 4. Suitcase Rhodes Electric Piano (FM tine + warm body + stereo autopan) */
    float rh_l = 0.0f, rh_r = 0.0f;
    float trem = sinf((float)d->lfo_trem);
    for (int i = 0; i < 4; i++) {
        ToneVoice *v = &d->rhodes[i];
        if (!v->active) continue;
        float age_s = (float)v->age / sr_f;
        float att = age_s < 0.004f ? age_s / 0.004f : 1.0f;
        float decay = expf(-age_s * 1.45f);
        float tine_env = expf(-age_s * 9.5f);
        v->p1 += TAU * (double)v->freq / (double)sr;
        v->p2 += TAU * (double)v->freq * 4.0 / (double)sr; /* Rhodes bell tine */
        if (v->p1 > TAU) v->p1 -= TAU;
        if (v->p2 > TAU) v->p2 -= TAU;
        float fm = sinf((float)v->p1 + sinf((float)v->p2) * tine_env * 0.65f);
        float body = fm + sinf((float)(v->p1 * 2.0)) * 0.28f * decay;
        float s = body * att * decay * v->vel * 0.42f;
        float pan = clampf(v->pan + trem * 0.22f, -0.85f, 0.85f);
        rh_l += s * cosf((pan + 1.0f) * 0.25f * PI_F);
        rh_r += s * sinf((pan + 1.0f) * 0.25f * PI_F);
        v->age++;
        if (decay < 0.0015f) v->active = false;
    }

    /* 5. Sparse Leitmotif / Telemetry Bell Voice */
    float ld_l = 0.0f, ld_r = 0.0f;
    if (d->lead.active) {
        ToneVoice *v = &d->lead;
        float age_s = (float)v->age / sr_f;
        float att = age_s < 0.006f ? age_s / 0.006f : 1.0f;
        float dec = expf(-age_s * 2.2f);
        v->p1 += TAU * (double)v->freq / (double)sr;
        v->p2 += TAU * (double)v->freq * 3.0 / (double)sr;
        if (v->p1 > TAU) v->p1 -= TAU;
        if (v->p2 > TAU) v->p2 -= TAU;
        float s = sinf((float)v->p1 + sinf((float)v->p2) * expf(-age_s * 8.0f) * 0.55f) * att * dec * v->vel * 0.48f;
        ld_l = s * cosf((v->pan + 1.0f) * 0.25f * PI_F);
        ld_r = s * sinf((v->pan + 1.0f) * 0.25f * PI_F);
        v->age++;
        if (dec < 0.001f) v->active = false;
    }

    /* 6. Cozy RatOS World Texture (subtle pink rain / CRT air bed) */
    float wn_l = rng_unit(&d->rng);
    float wn_r = rng_unit(&d->rng);
    float pink_l = (onepole_lp(&d->pink_l[0], wn_l, 0.04f) + onepole_lp(&d->pink_l[1], wn_l, 0.14f) +
                    onepole_lp(&d->pink_l[2], wn_l, 0.32f)) * 0.33f;
    float pink_r = (onepole_lp(&d->pink_r[0], wn_r, 0.04f) + onepole_lp(&d->pink_r[1], wn_r, 0.14f) +
                    onepole_lp(&d->pink_r[2], wn_r, 0.32f)) * 0.33f;
    float tex_lvl = (t->tex_style == TEX_RAIN_CRT ? 0.018f : t->tex_style == TEX_TAPE_HUM ? 0.012f : 0.009f) *
                    (0.75f + 0.25f * sinf((float)d->lfo_tex));
    float tx_l = pink_l * tex_lvl;
    float tx_r = pink_r * tex_lvl;

    /* Combine dry deck output + apply DJ sub-bass swap HPF during crossfade */
    float out_l = dr_l + bass_mono + bass_side + pd_l + rh_l + ld_l * 0.65f + tx_l;
    float out_r = dr_r + bass_mono - bass_side + pd_r + rh_r + ld_r * 0.65f + tx_r;

    if (sub_cut_coeff > 0.0001f) {
        float low_l = onepole_lp(&d->sub_hpf_l, out_l, sub_cut_coeff);
        float low_r = onepole_lp(&d->sub_hpf_r, out_r, sub_cut_coeff);
        out_l -= low_l;
        out_r -= low_r;
    }

    *dry_l = out_l;
    *dry_r = out_r;
    *del_l = rh_l * 0.26f + ld_l * 0.55f + dr_rev * 0.14f;
    *del_r = rh_r * 0.26f + ld_r * 0.55f + dr_rev * 0.14f;
    *rev_l = pd_l * 0.52f + rh_l * 0.38f + ld_l * 0.52f + dr_rev * 0.24f + tx_l * 0.6f;
    *rev_r = pd_r * 0.52f + rh_r * 0.38f + ld_r * 0.52f + dr_rev * 0.24f + tx_r * 0.6f;
}

/* --- Shuffle bag & contextual track selection -------------------------------- */

static void refill_bag(RadioEngine *r)
{
    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        r->bag[i] = i;
    }
    for (int i = RADIO_TRACK_COUNT - 1; i > 0; i--) {
        int j = (int)(rng_next(&r->rng) % (uint32_t)(i + 1));
        int tmp = r->bag[i];
        r->bag[i] = r->bag[j];
        r->bag[j] = tmp;
    }
    r->bag_pos = 0;
}

static bool in_recent_history(const RadioEngine *r, int track_id, int window)
{
    int lim = r->history_count < window ? r->history_count : window;
    for (int i = 0; i < lim; i++) {
        if (r->history[i] == track_id) return true;
    }
    return false;
}

static void record_history(RadioEngine *r, int track_id)
{
    for (int i = RADIO_HISTORY_LEN - 1; i > 0; i--) {
        r->history[i] = r->history[i - 1];
    }
    r->history[0] = track_id;
    if (r->history_count < RADIO_HISTORY_LEN) {
        r->history_count++;
    }
}

static int pick_next_track(RadioEngine *r, bool prefer_context)
{
    int current = r->decks[r->cur_deck].track_id;
    unsigned ctx_bit = CTX_BIT(r->ctx);

    /* Score all tracks: strongly avoid recent history, gently favor current context */
    int best_id = -1;
    float best_score = -1e9f;

    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        int id = r->bag[(r->bag_pos + i) % RADIO_TRACK_COUNT];
        if (id == current) continue;
        float score = (float)(rng_next(&r->rng) % 1000u) * 0.001f; /* 0..1 */
        if (in_recent_history(r, id, 4)) score -= 3.0f;
        else if (in_recent_history(r, id, 6)) score -= 1.2f;

        const TrackSpec *t = &tracks[id];
        if (prefer_context && r->mode == RADIO_MODE_ADAPTIVE) {
            if ((t->info.ctx_mask & ctx_bit) != 0u) score += 2.2f;
        } else if (r->mode == RADIO_MODE_FOCUS) {
            if (t->info.energy <= 0.60f) score += 1.6f;
        } else if (r->mode == RADIO_MODE_AMBIENT) {
            if (t->info.energy <= 0.55f) score += 1.8f;
        } else if (r->mode == RADIO_MODE_JUNGLE) {
            if (t->info.energy >= 0.55f) score += 1.5f;
        }

        if (score > best_score) {
            best_score = score;
            best_id = id;
        }
    }

    r->bag_pos++;
    if (r->bag_pos >= RADIO_TRACK_COUNT) {
        refill_bag(r);
    }
    return best_id >= 0 ? best_id : (current + 1) % RADIO_TRACK_COUNT;
}

static void start_transition(RadioEngine *r, int next_track, float fade_sec)
{
    if (next_track < 0 || next_track >= RADIO_TRACK_COUNT) {
        return;
    }
    int other = 1 - r->cur_deck;
    /* Start incoming track gently at bar 0 (or bar 16 on manual fast skip for instant groove) */
    int start_bar = (fade_sec < 4.0f && r->mode != RADIO_MODE_AMBIENT) ? 16 : 0;
    deck_start(&r->decks[other], next_track, r->sample_rate, rng_next(&r->rng), start_bar);
    r->transitioning = true;
    r->xfade = 0.0f;
    r->xfade_dur = fade_sec > 0.5f ? fade_sec : 0.5f;
    r->change_serial++;
    r->tracks_played++;
    r->switch_cooldown = 18.0f; /* hysteresis cooldown against thrashing */
    record_history(r, next_track);
}

/* --- Public API -------------------------------------------------------------- */

RadioEngine *radio_create(int sample_rate, uint32_t seed)
{
    RadioEngine *r = calloc(1, sizeof *r);
    if (r == NULL) {
        return NULL;
    }
    r->sample_rate = sample_rate > 0 ? sample_rate : RADIO_RATE;
    radio_reset(r, seed);
    return r;
}

void radio_destroy(RadioEngine *r)
{
    free(r);
}

void radio_reset(RadioEngine *r, uint32_t seed)
{
    if (r == NULL) return;
    int sr = r->sample_rate;
    memset(r, 0, sizeof *r);
    r->sample_rate = sr;
    r->rng = seed | 1u;
    r->mode = RADIO_MODE_ADAPTIVE;
    r->ctx = RADIO_CTX_TITLE;
    r->pending_ctx = RADIO_CTX_TITLE;
    r->intensity = 1;
    r->sm_drum_gain = 1.0f;
    r->sm_drum_bright = 1.0f;
    r->sm_pad_open = 1.0f;
    r->sm_bass_gain = 1.0f;
    r->sm_fx_wet = 1.0f;
    r->lim_gain = 1.0f;
    reverb_init(&r->reverb, sr);
    refill_bag(r);

    deck_start(&r->decks[0], 0, sr, rng_next(&r->rng), 0);
    r->cur_deck = 0;
    r->change_serial = 1;
    r->tracks_played = 1;
    record_history(r, 0);
}

void radio_set_mode(RadioEngine *r, RadioMode mode)
{
    if (r == NULL) return;
    if ((int)mode < 0 || (int)mode >= RADIO_MODE_COUNT) return;
    r->mode = mode;
}

RadioMode radio_get_mode(const RadioEngine *r)
{
    return r != NULL ? r->mode : RADIO_MODE_ADAPTIVE;
}

void radio_set_context(RadioEngine *r, RadioContext ctx)
{
    if (r == NULL || (int)ctx < 0 || (int)ctx >= RADIO_CTX_COUNT) return;
    if (ctx != r->pending_ctx) {
        r->pending_ctx = ctx;
        r->ctx_hold_sec = 0.0f;
    }
}

RadioContext radio_get_context(const RadioEngine *r)
{
    return r != NULL ? r->ctx : RADIO_CTX_TITLE;
}

void radio_set_intensity(RadioEngine *r, int intensity)
{
    if (r == NULL) return;
    r->intensity = intensity < 0 ? 0 : intensity > 2 ? 2 : intensity;
}

int radio_get_intensity(const RadioEngine *r)
{
    return r != NULL ? r->intensity : 1;
}

void radio_next_track(RadioEngine *r)
{
    if (r == NULL) return;
    int next = pick_next_track(r, false);
    start_transition(r, next, 2.4f);
}

void radio_prev_track(RadioEngine *r)
{
    if (r == NULL) return;
    int cur = radio_current_track(r);
    int prev = (r->history_count > 1 && r->history[1] != cur)
                   ? r->history[1]
                   : (cur - 1 + RADIO_TRACK_COUNT) % RADIO_TRACK_COUNT;
    start_transition(r, prev, 2.4f);
}

void radio_play_track(RadioEngine *r, int track_id, bool fast_fade)
{
    if (r == NULL || track_id < 0 || track_id >= RADIO_TRACK_COUNT) return;
    if (!r->transitioning && r->decks[r->cur_deck].track_id == track_id) return;
    start_transition(r, track_id, fast_fade ? 2.2f : 8.5f);
}

int radio_current_track(const RadioEngine *r)
{
    if (r == NULL) return 0;
    int idx = r->transitioning ? (1 - r->cur_deck) : r->cur_deck;
    return r->decks[idx].track_id;
}

RadioPhase radio_current_phase(const RadioEngine *r)
{
    if (r == NULL) return RADIO_PHASE_IMMERSION;
    int idx = r->transitioning ? (1 - r->cur_deck) : r->cur_deck;
    return r->decks[idx].phase;
}

int radio_current_bar(const RadioEngine *r)
{
    if (r == NULL) return 0;
    int idx = r->transitioning ? (1 - r->cur_deck) : r->cur_deck;
    return r->decks[idx].bar;
}

bool radio_is_transitioning(const RadioEngine *r)
{
    return r != NULL && r->transitioning;
}

uint32_t radio_change_serial(const RadioEngine *r)
{
    return r != NULL ? r->change_serial : 0;
}

int radio_tracks_played(const RadioEngine *r)
{
    return r != NULL ? r->tracks_played : 0;
}

int radio_transitions_done(const RadioEngine *r)
{
    return r != NULL ? r->transitions_done : 0;
}

/* Target energy level for the active context & mode. */
static float target_energy(const RadioEngine *r)
{
    float e = 0.58f;
    switch (r->ctx) {
    case RADIO_CTX_BOOT:       e = 0.30f; break;
    case RADIO_CTX_TITLE:      e = 0.45f; break;
    case RADIO_CTX_DESK:       e = 0.50f; break;
    case RADIO_CTX_STUDIO:     e = 0.48f; break;
    case RADIO_CTX_STORY:      e = 0.62f; break;
    case RADIO_CTX_ARENA_PREP: e = 0.66f; break;
    case RADIO_CTX_ARENA:      e = 0.76f; break;
    case RADIO_CTX_BATTLE:     e = 0.86f; break;
    case RADIO_CTX_CRITICAL:   e = 0.94f; break;
    case RADIO_CTX_VICTORY:    e = 0.55f; break;
    case RADIO_CTX_DEFEAT:     e = 0.38f; break;
    default: break;
    }
    if (r->mode == RADIO_MODE_FOCUS) e = 0.48f;
    else if (r->mode == RADIO_MODE_AMBIENT) e = 0.30f;
    else if (r->mode == RADIO_MODE_JUNGLE) e = 0.82f;

    if (r->intensity == 0) e *= 0.72f;
    else if (r->intensity == 2) e = clampf(e * 1.15f, 0.25f, 1.0f);
    return e;
}

void radio_render_float(RadioEngine *r, float *out_stereo, int frames)
{
    if (r == NULL || out_stereo == NULL || frames <= 0) return;

    float sr_f = (float)r->sample_rate;
    float block_sec = (float)frames / sr_f;

    /* 1. Context hysteresis: wait 1.5s before accepting a new gameplay context,
     *    and respect switch_cooldown so music never thrashingly jumps. */
    if (r->switch_cooldown > 0.0f) {
        r->switch_cooldown -= block_sec;
        if (r->switch_cooldown < 0.0f) r->switch_cooldown = 0.0f;
    }
    if (r->pending_ctx != r->ctx) {
        r->ctx_hold_sec += block_sec;
        float needed = (r->pending_ctx == RADIO_CTX_BOOT || r->pending_ctx == RADIO_CTX_VICTORY) ? 0.4f : 1.6f;
        if (r->ctx_hold_sec >= needed) {
            r->ctx = r->pending_ctx;
            /* Only auto-switch track on major context mismatch in Adaptive mode */
            if (r->mode == RADIO_MODE_ADAPTIVE && !r->transitioning && r->switch_cooldown <= 0.0f) {
                int cur_id = r->decks[r->cur_deck].track_id;
                bool matches = (tracks[cur_id].info.ctx_mask & CTX_BIT(r->ctx)) != 0u;
                bool major = (r->ctx == RADIO_CTX_BATTLE || r->ctx == RADIO_CTX_VICTORY ||
                              r->ctx == RADIO_CTX_STUDIO || r->ctx == RADIO_CTX_BOOT);
                if (!matches && major) {
                    int next = pick_next_track(r, true);
                    start_transition(r, next, 6.5f);
                }
            }
        }
    }

    /* 2. Automatic Radio Cycling when active track enters final 8 bars */
    if (!r->transitioning) {
        const Deck *ad = &r->decks[r->cur_deck];
        const TrackSpec *t = &tracks[ad->track_id];
        if (ad->bar >= t->info.bars_total - 8 && (ad->bar % 4 == 0) && ad->step == 0) {
            int next = pick_next_track(r, true);
            /* 8-bar DJ crossfade at track BPM */
            float bar_sec = 60.0f / (float)t->info.bpm * 4.0f;
            start_transition(r, next, bar_sec * 8.0f);
        }
    }

    /* Tempo-synced stereo ping-pong delay taps (dotted 8th L, quarter R) */
    int main_id = radio_current_track(r);
    float beat_sec = 60.0f / (float)tracks[main_id].info.bpm;
    int tap_l = (int)(beat_sec * 0.75f * sr_f);
    int tap_r = (int)(beat_sec * 1.00f * sr_f);
    if (tap_l >= DELAY_MAX - 8) tap_l = DELAY_MAX - 8;
    if (tap_r >= DELAY_MAX - 8) tap_r = DELAY_MAX - 8;

    float goal_e = target_energy(r);
    float goal_pad = 0.80f + 0.45f * goal_e;
    if (r->mode == RADIO_MODE_FOCUS) goal_pad = 0.88f;
    else if (r->mode == RADIO_MODE_AMBIENT) goal_pad = 1.08f;

    float sub_hpf_coeff = 2.0f * PI_F * 135.0f / sr_f; /* ~135 Hz sub-bass swap */
    float dc_coeff = 2.0f * PI_F * 24.0f / sr_f;
    float air_coeff = clampf(2.0f * PI_F * 12800.0f / sr_f, 0.1f, 0.92f);

    for (int i = 0; i < frames; i++) {
        /* Smooth parameter ramps */
        r->sm_pad_open += (goal_pad - r->sm_pad_open) * (1.2f / sr_f);
        r->sm_drum_gain += (goal_e - r->sm_drum_gain) * (0.9f / sr_f);

        float g_out = 1.0f;
        float g_in = 0.0f;
        float hpf_out = 0.0f;
        float hpf_in = 0.0f;

        if (r->transitioning) {
            r->xfade += 1.0f / (r->xfade_dur * sr_f);
            if (r->xfade >= 1.0f) {
                r->xfade = 1.0f;
                r->decks[r->cur_deck].active = false;
                r->cur_deck = 1 - r->cur_deck;
                r->transitioning = false;
                r->transitions_done++;
            } else {
                /* Equal-power DJ crossfade curve */
                g_out = cosf(r->xfade * 0.5f * PI_F);
                g_in = sinf(r->xfade * 0.5f * PI_F);
                /* Sub-bass handoff at midpoint: prevents low-end mud/phase cancel */
                if (r->xfade < 0.5f) {
                    hpf_in = sub_hpf_coeff;
                    hpf_out = 0.0f;
                } else {
                    hpf_in = 0.0f;
                    hpf_out = sub_hpf_coeff;
                }
            }
        }

        float dry_l = 0.0f, dry_r = 0.0f;
        float del_in_l = 0.0f, del_in_r = 0.0f;
        float rev_in_l = 0.0f, rev_in_r = 0.0f;

        float d0_l, d0_r, dl0_l, dl0_r, rv0_l, rv0_r;
        deck_sample(&r->decks[r->cur_deck], r->sample_rate, r->sm_drum_gain, r->mode, r->sm_pad_open,
                    hpf_out, &d0_l, &d0_r, &dl0_l, &dl0_r, &rv0_l, &rv0_r);
        dry_l += d0_l * g_out;
        dry_r += d0_r * g_out;
        del_in_l += dl0_l * g_out;
        del_in_r += dl0_r * g_out;
        rev_in_l += rv0_l * g_out;
        rev_in_r += rv0_r * g_out;

        if (r->transitioning) {
            int other = 1 - r->cur_deck;
            float d1_l, d1_r, dl1_l, dl1_r, rv1_l, rv1_r;
            deck_sample(&r->decks[other], r->sample_rate, r->sm_drum_gain, r->mode, r->sm_pad_open,
                        hpf_in, &d1_l, &d1_r, &dl1_l, &dl1_r, &rv1_l, &rv1_r);
            dry_l += d1_l * g_in;
            dry_r += d1_r * g_in;
            del_in_l += dl1_l * g_in;
            del_in_r += dl1_r * g_in;
            rev_in_l += rv1_l * g_in;
            rev_in_r += rv1_r * g_in;
        }

        /* Shared Master Stereo Delay & Reverb (preserves tails across transitions!) */
        float dl_out_l, dl_out_r, rv_out_l, rv_out_r;
        delay_process(&r->delay, del_in_l, del_in_r, tap_l, tap_r, &dl_out_l, &dl_out_r);
        reverb_process(&r->reverb, rev_in_l + dl_out_l * 0.25f, rev_in_r + dl_out_r * 0.25f,
                       &rv_out_l, &rv_out_r);

        float wet_scale = (r->mode == RADIO_MODE_AMBIENT) ? 0.56f : 0.42f;
        float ml = dry_l + dl_out_l * 0.30f + rv_out_l * wet_scale;
        float mr = dry_r + dl_out_r * 0.30f + rv_out_r * wet_scale;

        /* Master conditioning: DC blocker + gentle high-frequency smoothing */
        ml -= onepole_lp(&r->dc_l, ml, dc_coeff);
        mr -= onepole_lp(&r->dc_r, mr, dc_coeff);
        ml = onepole_lp(&r->air_l, ml, air_coeff);
        mr = onepole_lp(&r->air_r, mr, air_coeff);

        /* Warm analog tape saturation & calibrated headroom (~ -16 LUFS, < -1.5 dBTP) */
        ml = tanhf(ml * 1.18f) * 0.68f;
        mr = tanhf(mr * 1.18f) * 0.68f;

        /* Smooth stereo-linked peak limiter at 0.78 (-2.1 dBFS -> safely < -1.2 dBTP) */
        float pk = fmaxf(fabsf(ml), fabsf(mr));
        const float ceiling = 0.78f;
        float need = pk > ceiling ? (ceiling / pk) : 1.0f;
        if (need < r->lim_gain) {
            r->lim_gain += (need - r->lim_gain) * 0.35f; /* fast attack */
        } else {
            r->lim_gain += (1.0f - r->lim_gain) * (18.0f / sr_f); /* smooth release */
        }
        ml = clampf(ml * r->lim_gain, -ceiling, ceiling);
        mr = clampf(mr * r->lim_gain, -ceiling, ceiling);

        out_stereo[i * 2] = ml;
        out_stereo[i * 2 + 1] = mr;
    }
}

void radio_render(RadioEngine *r, int16_t *out_stereo, int frames)
{
    if (r == NULL || out_stereo == NULL || frames <= 0) return;
    float tmp[512 * 2];
    int done = 0;
    while (done < frames) {
        int chunk = frames - done;
        if (chunk > 512) chunk = 512;
        radio_render_float(r, tmp, chunk);
        for (int i = 0; i < chunk * 2; i++) {
            float v = tmp[i] * 32767.0f;
            out_stereo[(done * 2) + i] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
        }
        done += chunk;
    }
}
