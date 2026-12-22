#include "core/radio.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TAU 6.28318530717958647692
#define PI_F 3.14159265358979323846f
#define MAX_VOICES 5
#define DELAY_MAX 65536 /* power of 2: ~1.48s at 44.1 kHz (supports 68+ BPM) */
#define DELAY_MASK (DELAY_MAX - 1)
#define REV_COMBS 4
#define REV_APS 2
#define REV_COMB_MAX 2048
#define REV_AP_MAX 768

#define CTX_BIT(c) (1u << (unsigned)(c))

/* --- Multi-engine synthesis palettes ----------------------------------------- */

typedef enum {
    KIT_VINTAGE_BREAK = 0, /* 90s Amen / Think acoustic breakbeat kit */
    KIT_UMBRAL_DARK,       /* cavernous doom sub-tom, metallic anvil clangs, dark dust */
    KIT_JAZZ_BRUSH,        /* tight bop kick, crisp brush snare, sizzling jazz ride */
    KIT_GLITCH_IDM,        /* experimental micro-clicks, sine-chirp kicks, FM woodblocks */
    KIT_DUB_ANALOG,        /* deep 808 dub kick, spring rimshots, organic hand-conga */
} KitEngine;

typedef enum {
    PAD_ROMPLER = 0,       /* lush 90s Good Looking detuned string/choir blend */
    PAD_UMBRAL_DRONE,      /* dark subterranean bowed sub-drone + beating fifths + formant */
    PAD_GLASS_SHIMMER,     /* crystalline ethereal octave-fifth ambient liquid shimmer */
    PAD_JAZZ_ORGAN,        /* warm Hammond B3 additive drawbar organ with rotary Leslie */
    PAD_TAPE_GRANULAR,     /* warbling cassette-tape flutter + spectral ring-mod cloud */
} PadEngine;

typedef enum {
    KEYS_RHODES = 0,       /* warm Suitcase Rhodes FM tine */
    KEYS_JAZZ_PIANO,       /* bright percussive acoustic/electric jazz comping piano */
    KEYS_SONAR_BELLS,      /* cold inharmonic submarine / cathedral dark bells */
    KEYS_ACID_PLUCK,       /* resonant squelchy filter-envelope experimental pluck */
    KEYS_AMBIENT_GUITAR,   /* warm plucked harmonic ambient electric guitar in mist */
} KeysEngine;

typedef enum {
    LEAD_CHIME = 0,        /* delicate telemetry crystal chime */
    LEAD_JAZZ_HORN,        /* expressive muted jazz trumpet / vibraphone solo voice */
    LEAD_UMBRAL_WHISPER,   /* haunting slow-swell dark bowed-glass / ghost choir */
    LEAD_GLITCH_FM,        /* experimental sharp FM micro-bleeps & data bursts */
} LeadEngine;

typedef enum {
    BASS_PURE_SUB = 0,     /* clean sinusoidal sub-pressure */
    BASS_UPRIGHT_SUB,      /* acoustic upright jazz double-bass with woody finger pluck */
    BASS_ANALOG_WARM,      /* warm rounded analog lowpass bass */
    BASS_SMOOTH_REESE,     /* detuned liquid / dark techstep Reese bass */
    BASS_ABYSSAL_DRONE,    /* continuous dark bowed sub-octave rumble + slow growl */
} BassStyle;

typedef enum {
    TEX_RAIN_CRT = 0,      /* soft pink rain & CRT glow */
    TEX_TAPE_HUM,          /* warm analog cassette hiss & motor hum */
    TEX_RADIO_DRIFT,       /* distant shortwave carrier drift */
    TEX_CLEAN_AIR,         /* minimal open air */
    TEX_UMBRAL_WIND,       /* deep subterranean wind & metallic cavern resonance */
} TextureStyle;

/* One chord in a progression: bass MIDI note + 4 upper voicing MIDI notes. */
typedef struct {
    int8_t root;
    int8_t notes[4];
} Chord;

/* Step patterns: 32 chars (or 28 for 7/8, 24 for 12/8) = 2 bars of steps.
 * Levels: X strong, x normal, o soft, g ghost, '.' silent.
 * perc: r rim, t high rim/metal, s shaker, R ride, O open hat.
 * bass: digit 0..7 plays root + bass_off[k], held until the next hit. */
typedef struct {
    const char *kick[2];
    const char *snare[2];
    const char *ghost[2];
    const char *hat[2];
    const char *perc[2];
    const char *bass[2];
    const char *keys[2];
    const char *fill; /* 1-bar fill on bar 4 of each 4: k s g r h c */
} Groove;

typedef struct {
    RadioTrackInfo info;
    KitEngine kit;
    PadEngine pad_engine;
    KeysEngine keys_engine;
    LeadEngine lead_engine;
    BassStyle bass_style;
    TextureStyle tex_style;
    int steps_per_bar;   /* 16 (4/4), 14 (7/8 experimental), 12 (12/8 triplet jazz) */
    float swing;         /* 0.0 .. 0.34 microtiming delay on odd steps */
    float pad_bright;    /* base cutoff Hz for pads */
    float pad_gain;      /* harmonic bed presence (default 1.0) */
    float keys_gain;     /* keys/guitar/bells presence */
    float lead_gain;     /* melody / solo presence */
    float drum_mix;      /* per-track drum mix multiplier (0.28 for drone .. 1.05 jungle) */
    float rev_scale;     /* per-track reverb send multiplier (0.65 tight jazz .. 1.85 dark cavern) */
    float del_scale;     /* per-track delay send multiplier */
    int chord_count;     /* chords in progression A */
    int chord_bars;      /* bars per chord (0 = 2) */
    Chord chords[8];
    int chord_b_count;   /* progression B (breakdown / return); 0 = none */
    Chord chords_b[4];
    int8_t motif[16];    /* 16-step melodic/solo phrase (MIDI, 0 = rest) */
    int motif_every;     /* steps between motif notes (0 = 4) */
    int motif_prob;      /* percent (0 = 78) */
    int motif_mode;      /* 0 forward, 1 reversed on bars 9-16, 2 octave leaps, 3 always-on solo */
    int8_t bass_off[8];  /* semitone offsets selected by bass digits '0'..'7' */
    Groove g;
    bool keys_arp;       /* keys plays single arpeggiated tones instead of full chords */
    bool ride_return;    /* ride cymbal reserved for Trance/Return */
    /* Arrangement form (in bars) */
    int intro_bars, ascent_bars, rest_at, rest_len, diss_bars, drum_enter, bass_enter;
    float rest_drum;
    /* Fine timbre sculpting (0 = engine default) */
    float kick_pitch, snare_pitch, hat_bright;
    float pad_detune, pad_attack, pad_lfo, trem_hz;
    float keys_decay, lead_decay;
    float bass_glide, bass_decay, bass_harm, tex_gain;
} TrackSpec;

/* 14 radically distinct RatOS compositions spanning:
 *  - Dark umbral low-BPM drone & gloomy halftime (74, 92 BPM)
 *  - Ultra-ambient liquid & dub jungle (142..164 BPM)
 *  - Experimental odd-meter 7/8 glitch & acid DnB (172, 178 BPM)
 *  - Classic atmospheric & dark techstep jungle (168..172 BPM)
 *  - Hyper-speed 264 & 288 BPM bebop / jazzstep breakbeat! */
static const TrackSpec tracks[RADIO_TRACK_COUNT] = {
    /* 0: Cold Boot (Sector 0) — 152 BPM Ambient Dub Jungle, D Dorian */
    {
        .info = {0, "Cold Boot (Sector 0)",
                 {"RAT-FM · Inicialização · Dub Ambient · Dm9", "RAT-FM · Cold Boot · Ambient Dub · Dm9"},
                 "Dm9", 152, 144,
                 CTX_BIT(RADIO_CTX_BOOT) | CTX_BIT(RADIO_CTX_TITLE) | CTX_BIT(RADIO_CTX_DESK), 0.36f},
        .kit = KIT_DUB_ANALOG, .pad_engine = PAD_ROMPLER, .keys_engine = KEYS_RHODES,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_PURE_SUB, .tex_style = TEX_RADIO_DRIFT,
        .steps_per_bar = 16, .swing = 0.14f, .pad_bright = 1080.0f, .pad_gain = 1.05f,
        .keys_gain = 0.38f, .lead_gain = 0.28f, .drum_mix = 0.85f, .rev_scale = 1.25f, .del_scale = 1.35f,
        .chord_count = 4, .chord_bars = 4,
        .chords = {
            {38, {57, 60, 64, 69}}, {36, {55, 60, 62, 67}},
            {34, {53, 57, 60, 64}}, {33, {55, 57, 60, 64}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {34, {53, 57, 60, 62}}, {36, {55, 60, 64, 66}},
            {38, {57, 60, 65, 69}}, {33, {55, 60, 64, 67}},
        },
        .motif = {74, 0, 76, 0, 81, 79, 0, 72, 74, 0, 77, 76, 0, 72, 69, 0},
        .motif_every = 8, .motif_prob = 68, .motif_mode = 0,
        .bass_off = {0, 0, 7, 12, 5, 0, 7, 10},
        .g = {
            .kick  = {"X.........x.....X...............", "X..x......x.....X.........o..x.."},
            .snare = {"........X...............X.......", "........X.......o.......X......."},
            .ghost = {"...............g......g.........", "......g.......g....g......g....."},
            .hat   = {"..o...o...o...o...o...o...o...o.", "o.o.o.o.o.o.o.o.o.o.o.o.o.o.o.o."},
            .perc  = {"..........r.............r.......", "...t......r.........s...s...s..."},
            .bass  = {"0...............0.......2.......", "0.....1...2.....0.........3....."},
            .keys  = {"x.....o..................o......", "x.....o.......o.x..............."},
            .fill  = "...........g.r.s",
        },
        .intro_bars = 16, .ascent_bars = 16, .rest_at = 64, .rest_len = 16, .diss_bars = 16,
        .drum_enter = 8, .bass_enter = 4, .rest_drum = 0.25f,
        .kick_pitch = 0.86f, .snare_pitch = 0.88f, .hat_bright = 0.82f,
        .pad_detune = 0.0055f, .pad_attack = 0.000022f, .pad_lfo = 0.060f, .trem_hz = 1.9f,
        .keys_decay = 1.15f, .lead_decay = 1.45f, .bass_glide = 90.0f, .bass_decay = 7.5f, .tex_gain = 1.3f,
    },

    /* 1: Phosphor Midnight — 164 BPM Classic Liquid DnB, C minor 9 */
    {
        .info = {1, "Phosphor Midnight",
                 {"RAT-FM · Liquid DnB Noturno · Cm9", "RAT-FM · Nocturnal Liquid DnB · Cm9"},
                 "Cm9", 164, 160,
                 CTX_BIT(RADIO_CTX_TITLE) | CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_STUDIO), 0.50f},
        .kit = KIT_VINTAGE_BREAK, .pad_engine = PAD_ROMPLER, .keys_engine = KEYS_RHODES,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_UPRIGHT_SUB, .tex_style = TEX_RAIN_CRT,
        .steps_per_bar = 16, .swing = 0.18f, .pad_bright = 1220.0f, .pad_gain = 0.95f,
        .keys_gain = 0.48f, .lead_gain = 0.20f, .drum_mix = 0.96f, .rev_scale = 1.0f, .del_scale = 1.0f,
        .chord_count = 4, .chord_bars = 2,
        .chords = {
            {36, {55, 58, 62, 63}}, {32, {55, 58, 60, 63}},
            {34, {53, 57, 60, 62}}, {31, {53, 55, 58, 62}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {39, {55, 58, 62, 65}}, {37, {55, 58, 60, 65}},
            {34, {53, 58, 62, 65}}, {31, {53, 58, 62, 63}},
        },
        .motif = {72, 74, 0, 79, 0, 75, 74, 0, 70, 72, 0, 75, 74, 0, 67, 0},
        .motif_every = 4, .motif_prob = 78, .motif_mode = 0,
        .bass_off = {0, 3, 7, 12, 5, 10, 7, 0},
        .g = {
            .kick  = {"X.........x.....X.........x.....", "X.........x...o.X..o......X....."},
            .snare = {"....X.......X.......X.......X...", "....X.......X.......X.....o.X..."},
            .ghost = {"......g.......g...g.....g.....g.", "..g...g..g....g...g...g.g.....g."},
            .hat   = {"x.o.x.o.x.o.x.o.x.o.x.o.x.o.x.o.", "x.o.x.o.x.o.x.o.x.o.x.o.x.o.xxo."},
            .perc  = {".s.s.s.s.s.s.s.s.s.s.s.s.s.s.s.s", ".s.s.s.s.s.s.s.s.s.s.s.s.s.s.sss"},
            .bass  = {"0.....1...2.....0.........3.....", "0.....1...2.....0...1.....2..3.."},
            .keys  = {"x.....o......o....x.....o.......", "..o...x.....o...x.......o...o..."},
            .fill  = "........g.g.sgsg",
        },
        .intro_bars = 16, .ascent_bars = 16, .rest_at = 80, .rest_len = 16, .diss_bars = 16,
        .drum_enter = 8, .bass_enter = 12, .ride_return = true,
    },

    /* 2: Subterranean Umbra — 74 BPM Dark Gloomy Umbral Drone (C# Phrygian) */
    {
        .info = {2, "Subterranean Umbra",
                 {"RAT-FM · Drone Umbral Sombrio · C# Frígio", "RAT-FM · Dark Umbral Drone · C# Phrygian"},
                 "C#phryg", 74, 80,
                 CTX_BIT(RADIO_CTX_BOOT) | CTX_BIT(RADIO_CTX_DEFEAT) | CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_STORY), 0.24f},
        .kit = KIT_UMBRAL_DARK, .pad_engine = PAD_UMBRAL_DRONE, .keys_engine = KEYS_SONAR_BELLS,
        .lead_engine = LEAD_UMBRAL_WHISPER, .bass_style = BASS_ABYSSAL_DRONE, .tex_style = TEX_UMBRAL_WIND,
        .steps_per_bar = 16, .swing = 0.06f, .pad_bright = 420.0f, .pad_gain = 1.42f,
        .keys_gain = 0.42f, .lead_gain = 0.36f, .drum_mix = 0.56f, .rev_scale = 1.90f, .del_scale = 1.55f,
        .chord_count = 4, .chord_bars = 4,
        .chords = {
            {37, {49, 50, 56, 61}}, /* C# Phrygian dark b2 cluster: C# D G# C# */
            {38, {50, 56, 57, 62}}, /* D Lydian-dark over umbral pedal */
            {33, {49, 52, 56, 57}}, /* A maj7 dark hollow */
            {36, {48, 50, 55, 61}}, /* C dim/tritone tension */
        },
        .chord_b_count = 4,
        .chords_b = {
            {37, {49, 55, 56, 60}}, /* C# tritone + b9 abyss */
            {35, {47, 50, 56, 59}}, /* B dim umbral */
            {38, {50, 53, 57, 61}}, /* Dm(maj7) gloomy */
            {37, {49, 50, 56, 59}}, /* C# Phrygian b7 */
        },
        .motif = {61, 0, 0, 62, 0, 0, 56, 0, 61, 0, 60, 0, 56, 0, 49, 0},
        .motif_every = 8, .motif_prob = 74, .motif_mode = 3,
        .bass_off = {0, 1, 7, 6, 0, -2, 1, 0}, /* root, b2 (Phrygian), 5th, tritone */
        .keys_arp = true,
        .g = {
            .kick  = {"X...............................", "X.......................o......."},
            .snare = {"................x...............", "................x...........o..."},
            .ghost = {"................................", "..........g....................."},
            .hat   = {"................................", "....o.......o.......o.......o..."},
            .perc  = {"........t...............r.......", "........t...........r.......t..."},
            .bass  = {"0...............1...............", "0...............3.......1......."},
            .keys  = {"x...............o...............", "x...........o...........x......."},
            .fill  = "............r..t",
        },
        .intro_bars = 4, .ascent_bars = 8, .rest_at = 36, .rest_len = 12, .diss_bars = 12,
        .drum_enter = 2, .bass_enter = 0, .rest_drum = 0.18f,
        .kick_pitch = 0.62f, .snare_pitch = 0.68f, .hat_bright = 0.42f,
        .pad_detune = 0.0110f, .pad_attack = 0.000014f, .pad_lfo = 0.032f, .trem_hz = 0.45f,
        .keys_decay = 0.48f, .lead_decay = 0.55f, .bass_glide = 28.0f, .bass_decay = 2.6f,
        .bass_harm = 1.35f, .tex_gain = 2.4f,
    },

    /* 3: Black Circuit Abyss — 92 BPM Gloomy Dark Halftime / Ritual Dub (Eb minor/Locrian) */
    {
        .info = {3, "Black Circuit Abyss",
                 {"RAT-FM · Halftime Sombrio · Eb Menor", "RAT-FM · Gloomy Dark Halftime · Ebm"},
                 "Ebm", 92, 96,
                 CTX_BIT(RADIO_CTX_DEFEAT) | CTX_BIT(RADIO_CTX_STORY) | CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_CRITICAL), 0.34f},
        .kit = KIT_UMBRAL_DARK, .pad_engine = PAD_UMBRAL_DRONE, .keys_engine = KEYS_SONAR_BELLS,
        .lead_engine = LEAD_UMBRAL_WHISPER, .bass_style = BASS_SMOOTH_REESE, .tex_style = TEX_UMBRAL_WIND,
        .steps_per_bar = 16, .swing = 0.11f, .pad_bright = 560.0f, .pad_gain = 1.32f,
        .keys_gain = 0.38f, .lead_gain = 0.34f, .drum_mix = 0.82f, .rev_scale = 1.75f, .del_scale = 1.60f,
        .chord_count = 4, .chord_bars = 4,
        .chords = {
            {39, {51, 54, 57, 63}}, /* Eb dim/minor dark */
            {35, {51, 54, 58, 61}}, /* Bmaj7#11 gloomy */
            {37, {52, 56, 58, 61}}, /* C#m6 cold */
            {34, {51, 53, 57, 61}}, /* Bb7b9 umbral tension */
        },
        .chord_b_count = 4,
        .chords_b = {
            {39, {51, 54, 58, 62}}, {36, {51, 54, 57, 60}},
            {35, {50, 54, 58, 61}}, {34, {50, 53, 57, 60}},
        },
        .motif = {63, 0, 62, 0, 58, 0, 57, 0, 63, 0, 66, 0, 61, 0, 58, 0},
        .motif_every = 6, .motif_prob = 76, .motif_mode = 1,
        .bass_off = {0, 6, 3, 7, 1, 0, 6, 10},
        .g = {
            .kick  = {"X...........o...X.....o.........", "X.....o.....x...X.........o....."},
            .snare = {"........X...............X.......", "........X...........o...X......."},
            .ghost = {"..............g...............g.", "....g.........g.....g.........g."},
            .hat   = {"..o...o...o...o...o...o...o...o.", "o...o.o...o...o.o...o.o...o.o..."},
            .perc  = {"....r.......t.......r.......t...", "....r...s...t.......r...s...t..."},
            .bass  = {"0.......1.......0.......2.......", "0.....3.1.......0.....2.4......."},
            .keys  = {"x.......................o.......", "x...........o..................."},
            .fill  = "........r..g.t.s",
        },
        .intro_bars = 8, .ascent_bars = 8, .rest_at = 44, .rest_len = 12, .diss_bars = 12,
        .drum_enter = 4, .bass_enter = 2, .rest_drum = 0.22f,
        .kick_pitch = 0.72f, .snare_pitch = 0.74f, .hat_bright = 0.50f,
        .pad_detune = 0.0095f, .pad_attack = 0.000018f, .pad_lfo = 0.045f, .trem_hz = 0.75f,
        .keys_decay = 0.60f, .lead_decay = 0.65f, .bass_glide = 45.0f, .bass_decay = 4.2f,
        .bass_harm = 1.30f, .tex_gain = 2.0f,
    },

    /* 4: Glass Rain Over Sector 4 — 162 BPM Ultra-Ambient Liquid Jungle (F#maj9) */
    {
        .info = {4, "Glass Rain Over Sector 4",
                 {"RAT-FM · Ambient Liquid · F#maj9", "RAT-FM · Ethereal Ambient Liquid · F#maj9"},
                 "F#maj9", 162, 176,
                 CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_DESK) | CTX_BIT(RADIO_CTX_TITLE), 0.38f},
        .kit = KIT_VINTAGE_BREAK, .pad_engine = PAD_GLASS_SHIMMER, .keys_engine = KEYS_AMBIENT_GUITAR,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_PURE_SUB, .tex_style = TEX_RAIN_CRT,
        .steps_per_bar = 16, .swing = 0.16f, .pad_bright = 2100.0f, .pad_gain = 1.28f,
        .keys_gain = 0.52f, .lead_gain = 0.24f, .drum_mix = 0.62f, .rev_scale = 1.70f, .del_scale = 1.50f,
        .chord_count = 4, .chord_bars = 4,
        .chords = {
            {42, {58, 61, 65, 68}}, /* F#maj9 */
            {39, {56, 61, 63, 66}}, /* D#m9 */
            {35, {58, 61, 63, 66}}, /* Bmaj9 */
            {37, {56, 61, 63, 68}}, /* C#9sus4 */
        },
        .chord_b_count = 4,
        .chords_b = {
            {44, {59, 63, 66, 70}}, /* G#m9 */
            {42, {58, 61, 65, 68}}, /* F#maj9 */
            {35, {56, 61, 65, 68}}, /* Bmaj13 */
            {37, {56, 61, 65, 66}}, /* C#add11 */
        },
        .motif = {78, 0, 80, 0, 85, 0, 82, 80, 78, 0, 75, 0, 73, 0, 78, 0},
        .motif_every = 6, .motif_prob = 70, .motif_mode = 0,
        .bass_off = {0, 7, 12, 5, 0, 7, 4, 12},
        .keys_arp = true,
        .g = {
            .kick  = {"X.........o.....X...............", "X.........o.....X.........o....."},
            .snare = {"....o.......o.......o.......o...", "....o.......x.......o.......x..."},
            .ghost = {"......g.......g.......g.......g.", "..g...g.......g...g...g.......g."},
            .hat   = {"o.o.o.o.o.o.o.o.o.o.o.o.o.o.o.o.", "o.o.x.o.o.o.x.o.o.o.x.o.o.o.x.o."},
            .perc  = {"..R...R...R...R...R...R...R...R.", ".sR.s.R.s.R.s.R.s.R.s.R.s.R.s.R."},
            .bass  = {"0...............0.......1.......", "0.......1.......0.......2......."},
            .keys  = {"x..o..x..o..x...x..o..x..o..x...", "x..o..x..o..x.o.x..o..x..o..x.o."},
            .fill  = "..........g.s.cs",
        },
        .intro_bars = 16, .ascent_bars = 16, .rest_at = 72, .rest_len = 24, .diss_bars = 24,
        .drum_enter = 12, .bass_enter = 8, .rest_drum = 0.22f,
        .kick_pitch = 0.94f, .snare_pitch = 1.06f, .hat_bright = 0.78f,
        .pad_detune = 0.0040f, .pad_attack = 0.000018f, .pad_lfo = 0.045f, .trem_hz = 2.1f,
        .keys_decay = 0.85f, .lead_decay = 1.6f, .bass_glide = 75.0f, .bass_decay = 5.5f, .tex_gain = 1.8f,
    },

    /* 5: Stack Frame Drift — 158 BPM Minimal Deep Focus DnB (A minor 11) */
    {
        .info = {5, "Stack Frame Drift",
                 {"RAT-FM · Foco Profundo Minimal · Am11", "RAT-FM · Minimal Deep Focus · Am11"},
                 "Am11", 158, 192,
                 CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_DESK), 0.44f},
        .kit = KIT_VINTAGE_BREAK, .pad_engine = PAD_ROMPLER, .keys_engine = KEYS_RHODES,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_PURE_SUB, .tex_style = TEX_CLEAN_AIR,
        .steps_per_bar = 16, .swing = 0.08f, .pad_bright = 980.0f, .pad_gain = 0.90f,
        .keys_gain = 0.34f, .lead_gain = 0.14f, .drum_mix = 0.82f, .rev_scale = 1.10f, .del_scale = 0.95f,
        .chord_count = 8, .chord_bars = 4,
        .chords = {
            {33, {55, 59, 60, 62}}, {29, {53, 57, 60, 64}}, {31, {55, 59, 62, 64}}, {36, {55, 59, 62, 64}},
            {38, {57, 60, 64, 65}}, {34, {53, 57, 60, 62}}, {40, {56, 59, 62, 64}}, {33, {55, 59, 60, 64}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {36, {55, 59, 62, 67}}, {33, {55, 60, 64, 67}},
            {29, {57, 60, 64, 67}}, {31, {55, 59, 62, 66}},
        },
        .motif = {69, 0, 72, 74, 0, 76, 0, 71, 69, 0, 0, 72, 0, 74, 0, 67},
        .motif_every = 4, .motif_prob = 52, .motif_mode = 0,
        .bass_off = {0, 7, 5, 12, 0, 3, 7, 10},
        .g = {
            .kick  = {"X.........o.....X...............", "X.........o.....X.........o....."},
            .snare = {"....x.......x.......x.......x...", "....x.......x.......x.......X..."},
            .ghost = {"................................", "..............g...............g."},
            .hat   = {"gogogogogogogogogogogogogogogogo", "gogogogogogogoxggogogogogogogoxg"},
            .perc  = {"................................", "..............O................."},
            .bass  = {"0...............0.......1.......", "0.......0.......1.......2......."},
            .keys  = {"x...............................", "x.......o.......o..............."},
            .fill  = "............gsgs",
        },
        .intro_bars = 16, .ascent_bars = 24, .rest_at = 96, .rest_len = 16, .diss_bars = 24,
        .drum_enter = 8, .bass_enter = 8, .rest_drum = 0.65f,
        .kick_pitch = 0.95f, .hat_bright = 0.68f,
        .pad_detune = 0.0028f, .pad_attack = 0.000030f, .pad_lfo = 0.050f,
        .lead_decay = 1.8f, .bass_decay = 6.0f, .tex_gain = 0.7f,
    },

    /* 6: Null Pointer Anomaly — 172 BPM Experimental 7/8 Polyrhythmic Glitch IDM DnB! */
    {
        .info = {6, "Null Pointer Anomaly",
                 {"RAT-FM · Glitch Experimental 7/8 · Gm", "RAT-FM · Experimental 7/8 Glitch DnB · Gm"},
                 "G7/8", 172, 160,
                 CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_STORY), 0.72f},
        .kit = KIT_GLITCH_IDM, .pad_engine = PAD_TAPE_GRANULAR, .keys_engine = KEYS_ACID_PLUCK,
        .lead_engine = LEAD_GLITCH_FM, .bass_style = BASS_ANALOG_WARM, .tex_style = TEX_RADIO_DRIFT,
        .steps_per_bar = 14, /* TRUE 7/8 ODD-METER EXPERIMENTAL GROOVE! */
        .swing = 0.05f, .pad_bright = 1420.0f, .pad_gain = 0.82f,
        .keys_gain = 0.56f, .lead_gain = 0.42f, .drum_mix = 1.00f, .rev_scale = 0.92f, .del_scale = 1.45f,
        .chord_count = 4, .chord_bars = 2,
        .chords = {
            {31, {55, 58, 62, 66}}, /* Gm(maj7) / Dorian tension */
            {33, {57, 60, 64, 66}}, /* Am6 */
            {34, {53, 58, 62, 65}}, /* Bbmaj7 */
            {30, {54, 57, 60, 64}}, /* F#dim7 */
        },
        .chord_b_count = 4,
        .chords_b = {
            {36, {55, 60, 63, 66}}, /* Cm(b5) */
            {34, {56, 60, 62, 65}}, /* Bb9sus */
            {33, {55, 59, 62, 66}}, /* A13 */
            {31, {53, 58, 62, 65}}, /* Gm11 */
        },
        .motif = {79, 82, 0, 78, 86, 0, 74, 75, 0, 81, 79, 0, 84, 78, 70, 0},
        .motif_every = 2, .motif_prob = 84, .motif_mode = 2,
        .bass_off = {0, 3, 6, 7, 10, 12, 1, 5},
        .keys_arp = true,
        .g = {
            /* 28 chars = 2 bars of 14 steps (7/8!) */
            .kick  = {"X...x..X..x...X.....x.X..o..", "X..o..xX..x.o.X..x..o.X.x..."},
            .snare = {"....X.....X.......X.....X...", "....X...o.X.......X..o..X.o."},
            .ghost = {"..g...g..g..g...g...g..g..gg", "g.g..gg.g..gg.g.g..gg.g.g.gg"},
            .hat   = {"x.o.x.x.o.x.x.x.o.x.x.o.x.o.", "xxx.o.x.xxo.x.x.xxo.x.xxx.o."},
            .perc  = {".r...t..r...t...r.t..r..t.r.", "t.r.t..r.t..rt.r.t..rt.r.t.r"},
            .bass  = {"0..1..20...3..0..4..2.5..6..", "0.1.0.2.3..4.0.5..2.0.6.3.7."},
            .keys  = {"x.o..x.o.x..o.x..o.x.o..x.o.", "x.ox.o.x.o.xx.x.o.xx.o.x.ox."},
            .fill  = "k.g.sgrtk.gsks",
        },
        .intro_bars = 8, .ascent_bars = 12, .rest_at = 64, .rest_len = 12, .diss_bars = 16,
        .drum_enter = 2, .bass_enter = 4, .rest_drum = 0.45f,
        .kick_pitch = 1.18f, .snare_pitch = 1.24f, .hat_bright = 1.22f,
        .pad_detune = 0.0120f, .pad_attack = 0.000040f, .pad_lfo = 0.220f, .trem_hz = 4.8f,
        .keys_decay = 3.2f, .lead_decay = 4.8f, .bass_glide = 210.0f, .bass_decay = 14.0f, .tex_gain = 1.1f,
    },

    /* 7: Neon Bebop Overdrive — 264 BPM HYPER-JAZZY DRILL-BEBOP! (Bb13 / Gm9) */
    {
        .info = {7, "Neon Bebop Overdrive",
                 {"RAT-FM · Hyper-Jazz Bebop · 264 BPM · Bb13", "RAT-FM · Hyper-Jazz Bebop · 264 BPM · Bb13"},
                 "Bb13", 264, 224,
                 CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_BATTLE) | CTX_BIT(RADIO_CTX_STORY) | CTX_BIT(RADIO_CTX_STUDIO), 0.84f},
        .kit = KIT_JAZZ_BRUSH, .pad_engine = PAD_JAZZ_ORGAN, .keys_engine = KEYS_JAZZ_PIANO,
        .lead_engine = LEAD_JAZZ_HORN, .bass_style = BASS_UPRIGHT_SUB, .tex_style = TEX_CLEAN_AIR,
        .steps_per_bar = 16, .swing = 0.28f, .pad_bright = 1750.0f, .pad_gain = 0.86f,
        .keys_gain = 0.54f, .lead_gain = 0.48f, .drum_mix = 0.96f, .rev_scale = 0.72f, .del_scale = 0.55f,
        .chord_count = 8, .chord_bars = 2,
        /* Authentic ii-V-I-VI-ii-V-iii-VI jazz turnaround in Bb! */
        .chords = {
            {36, {55, 58, 62, 65}}, /* Cm9 */
            {41, {57, 60, 63, 67}}, /* F13 */
            {34, {57, 60, 62, 67}}, /* Bbmaj13 */
            {31, {57, 60, 62, 65}}, /* Gm11 */
            {36, {58, 62, 63, 67}}, /* Cm9 (inv) */
            {41, {57, 61, 63, 68}}, /* F7alt */
            {38, {57, 60, 64, 67}}, /* Dm11 */
            {31, {59, 62, 65, 68}}, /* G7b9 */
        },
        .chord_b_count = 4,
        .chords_b = {
            {39, {58, 62, 65, 69}}, /* Ebmaj7#11 */
            {38, {57, 60, 64, 67}}, /* Dm11 */
            {36, {55, 58, 62, 67}}, /* Cm11 */
            {41, {57, 60, 63, 69}}, /* F13b9 */
        },
        /* Blistering 16-note bebop horn/vibraphone solo line in Bb Dorian/Mixolydian */
        .motif = {74, 77, 79, 80, 82, 0, 79, 77, 75, 74, 72, 0, 70, 74, 77, 81},
        .motif_every = 2, .motif_prob = 88, .motif_mode = 3,
        /* Walking acoustic double bass offsets (quarter notes -> chromatic approaches) */
        .bass_off = {0, 2, 3, 5, 7, 9, 10, 11},
        .g = {
            .kick  = {"X.......o.......X.......o...o...", "X.....o...x.....X.....o...x....."},
            .snare = {"....o.......X.......o.......X...", "....x.....o.X.....o.x.....o.X.o."},
            .ghost = {"..g...g..g....g...g...g..g....g.", "g.g.g.g..gg.g.g.g.g.g.g..gg.g.g."},
            .hat   = {"....x.......x.......x.......x...", "....x.......x.......x.....o.x..."},
            /* Iconic jazz ride: ding - ding-a - ding - ding-a */
            .perc  = {"R...R..RR...R..RR...R..RR...R..R", "R...R..RR..rR..RR...R..RR..rR..R"},
            /* Walking jazz upright bass every beat + chromatic turnarounds */
            .bass  = {"0...2...4...5...0...4...6...7...", "0...1...2...4...6...4...3...7..."},
            /* Syncopated jazz piano comping stabs */
            .keys  = {"x.....x...o.....x.....o...x.....", "..x.....x...o.....x...x.....o..."},
            .fill  = "s.g.sgsgksgsr.ks",
        },
        .intro_bars = 8, .ascent_bars = 16, .rest_at = 104, .rest_len = 24, .diss_bars = 16,
        .drum_enter = 0, .bass_enter = 0, .rest_drum = 0.55f,
        .kick_pitch = 1.24f, .snare_pitch = 1.28f, .hat_bright = 1.18f,
        .pad_detune = 0.0030f, .pad_attack = 0.00018f, .pad_lfo = 0.160f, .trem_hz = 5.6f,
        .keys_decay = 3.0f, .lead_decay = 2.6f, .bass_glide = 260.0f, .bass_decay = 9.5f,
        .bass_harm = 1.55f, .tex_gain = 0.45f,
    },

    /* 8: Midnight Cafe at 288 — 288 BPM FRANTIC JAZZ-JUNGLE IN 12/8 SWING! (Fmaj9) */
    {
        .info = {8, "Midnight Cafe at 288",
                 {"RAT-FM · Jazz-Jungle 288 BPM · Fmaj9", "RAT-FM · 288 BPM Jazz-Jungle · Fmaj9"},
                 "Fmaj9", 288, 256,
                 CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_BATTLE) | CTX_BIT(RADIO_CTX_VICTORY) | CTX_BIT(RADIO_CTX_STORY), 0.90f},
        .kit = KIT_JAZZ_BRUSH, .pad_engine = PAD_JAZZ_ORGAN, .keys_engine = KEYS_JAZZ_PIANO,
        .lead_engine = LEAD_JAZZ_HORN, .bass_style = BASS_UPRIGHT_SUB, .tex_style = TEX_TAPE_HUM,
        .steps_per_bar = 12, /* 12/8 HYPER-SWING JAZZ TRIPLET FEEL AT 288 BPM! */
        .swing = 0.14f, .pad_bright = 1880.0f, .pad_gain = 0.78f,
        .keys_gain = 0.58f, .lead_gain = 0.52f, .drum_mix = 1.00f, .rev_scale = 0.68f, .del_scale = 0.60f,
        .chord_count = 8, .chord_bars = 2,
        /* Coltrane/bop-inspired Fmaj9 -> Dm11 -> Gm9 -> C13 -> Am11 -> D7b9 -> Gm9 -> C7alt */
        .chords = {
            {41, {57, 60, 64, 67}}, /* Fmaj9 */
            {38, {57, 60, 64, 65}}, /* Dm9 */
            {31, {57, 58, 62, 65}}, /* Gm9 */
            {36, {57, 58, 62, 64}}, /* C13 */
            {33, {55, 59, 60, 64}}, /* Am11 */
            {38, {57, 60, 63, 66}}, /* D7b9 */
            {31, {53, 57, 58, 62}}, /* Gm9 */
            {36, {56, 58, 61, 64}}, /* C7alt */
        },
        .chord_b_count = 4,
        .chords_b = {
            {34, {57, 60, 62, 65}}, /* Bbmaj9 */
            {33, {55, 57, 60, 64}}, /* Am7 */
            {31, {53, 57, 58, 62}}, /* Gm9 */
            {36, {55, 58, 62, 64}}, /* C9 */
        },
        .motif = {77, 81, 84, 83, 81, 0, 79, 77, 74, 76, 79, 0, 81, 77, 74, 72},
        .motif_every = 3, .motif_prob = 90, .motif_mode = 3,
        .bass_off = {0, 2, 4, 5, 7, 9, 10, 11},
        .g = {
            /* 24 chars = 2 bars of 12 steps (swinging triplets!) */
            .kick  = {"X.....o..X..X....o...o..", "X..o..x..X..X..o.x..o..."},
            .snare = {"...x.....X.....x.....X..", "...x..o..X..o..x..o..X.o"},
            .ghost = {".g..g.g...g..g..g.g...g.", "gg.gg.gg.gg.gg.gg.gg.gg."},
            .hat   = {"...x.....x.....x.....x..", "...x.....x.....x..o..x.."},
            .perc  = {"R..R.RR..R.RR..R.RR..R.R", "R..R.RR.rR.RR..R.RR.rR.R"},
            .bass  = {"0..2..4..5..0..4..6..7..", "0..1..2..4..6..5..4..7.."},
            .keys  = {"x....ox..o..x..o....x...", "..x..o..x..o..x..o..x..o"},
            .fill  = "s.gksgksrksg",
        },
        .intro_bars = 8, .ascent_bars = 16, .rest_at = 112, .rest_len = 24, .diss_bars = 24,
        .drum_enter = 0, .bass_enter = 0, .rest_drum = 0.58f,
        .kick_pitch = 1.28f, .snare_pitch = 1.32f, .hat_bright = 1.22f,
        .pad_detune = 0.0028f, .pad_attack = 0.00020f, .pad_lfo = 0.180f, .trem_hz = 6.2f,
        .keys_decay = 3.4f, .lead_decay = 2.9f, .bass_glide = 300.0f, .bass_decay = 10.5f,
        .bass_harm = 1.60f, .tex_gain = 0.65f,
    },

    /* 9: Keith's Archive — 142 BPM Nostalgic Warbling Tape Ambient Jungle (G minor 9) */
    {
        .info = {9, "Keith's Archive",
                 {"RAT-FM · Arquivos em Fita · Gm9", "RAT-FM · Tape Archive Ambient · Gm9"},
                 "Gm9", 142, 160,
                 CTX_BIT(RADIO_CTX_STUDIO) | CTX_BIT(RADIO_CTX_STORY) | CTX_BIT(RADIO_CTX_DEFEAT), 0.42f},
        .kit = KIT_DUB_ANALOG, .pad_engine = PAD_TAPE_GRANULAR, .keys_engine = KEYS_RHODES,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_PURE_SUB, .tex_style = TEX_TAPE_HUM,
        .steps_per_bar = 16, .swing = 0.26f, .pad_bright = 960.0f, .pad_gain = 1.10f,
        .keys_gain = 0.44f, .lead_gain = 0.28f, .drum_mix = 0.80f, .rev_scale = 1.40f, .del_scale = 1.30f,
        .chord_count = 4, .chord_bars = 2,
        .chords = {
            {31, {53, 57, 58, 62}}, {39, {55, 58, 62, 65}},
            {36, {55, 58, 60, 62}}, {38, {54, 57, 60, 62}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {34, {53, 57, 60, 64}}, {36, {55, 58, 62, 64}},
            {29, {57, 60, 64, 65}}, {38, {57, 60, 64, 66}},
        },
        .motif = {77, 74, 0, 70, 69, 0, 67, 0, 74, 72, 0, 70, 67, 0, 65, 0},
        .motif_every = 6, .motif_prob = 82, .motif_mode = 0,
        .bass_off = {0, 5, 7, 10, 0, 3, 7, 12},
        .g = {
            .kick  = {"X.....o...X.............X.o.....", "X.....o...X.o.....X.....o.X....."},
            .snare = {"....x.....g.x...........x.......", "....x.....g.x.....g.....x.g.x..."},
            .ghost = {"..g.......g.....g.....g.........", "..g...g...g...g...g...g.g.....g."},
            .hat   = {"..o...o...o...o...o...o...o...o.", "..o.o.o...o.o.o...o.o.o...o.o.o."},
            .perc  = {"...r...........s...r............", "...r.....s...r...s...r.......s.."},
            .bass  = {"0.....2.....1...0.........2.....", "0.....2.....1...0.....3.....1..."},
            .keys  = {"x.....o.....o...x.........o.....", "x.....o.....o...x.....o.....o..x"},
            .fill  = "......gs..g.sgrs",
        },
        .intro_bars = 16, .ascent_bars = 16, .rest_at = 72, .rest_len = 16, .diss_bars = 16,
        .drum_enter = 8, .bass_enter = 12, .rest_drum = 0.28f,
        .kick_pitch = 0.88f, .snare_pitch = 0.90f, .hat_bright = 0.60f,
        .pad_detune = 0.0100f, .pad_attack = 0.000030f, .pad_lfo = 0.145f, .trem_hz = 1.6f,
        .keys_decay = 1.00f, .lead_decay = 1.6f, .bass_glide = 70.0f, .tex_gain = 2.0f,
    },

    /* 10: Scrapyard Telemetry — 178 BPM Experimental Acid-Break Jungle (B minor 9) */
    {
        .info = {10, "Scrapyard Telemetry",
                 {"RAT-FM · Acid-Break Experimental · Bm9", "RAT-FM · Experimental Acid-Break · Bm9"},
                 "Bm9", 178, 160,
                 CTX_BIT(RADIO_CTX_ARENA_PREP) | CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_STORY), 0.76f},
        .kit = KIT_GLITCH_IDM, .pad_engine = PAD_ROMPLER, .keys_engine = KEYS_ACID_PLUCK,
        .lead_engine = LEAD_GLITCH_FM, .bass_style = BASS_ANALOG_WARM, .tex_style = TEX_RADIO_DRIFT,
        .steps_per_bar = 16, .swing = 0.07f, .pad_bright = 1520.0f, .pad_gain = 0.80f,
        .keys_gain = 0.56f, .lead_gain = 0.36f, .drum_mix = 1.02f, .rev_scale = 0.88f, .del_scale = 1.35f,
        .chord_count = 4, .chord_bars = 2,
        .chords = {
            {35, {57, 61, 62, 66}}, {31, {54, 59, 62, 66}},
            {33, {55, 59, 61, 64}}, {30, {54, 57, 61, 64}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {38, {57, 62, 66, 69}}, {36, {55, 59, 64, 66}},
            {40, {55, 59, 62, 66}}, {33, {55, 61, 64, 67}},
        },
        .motif = {71, 0, 74, 78, 0, 76, 73, 0, 71, 74, 0, 81, 78, 0, 73, 0},
        .motif_every = 2, .motif_prob = 85, .motif_mode = 2,
        .bass_off = {0, 7, 10, 12, 3, 5, 7, 0},
        .keys_arp = true,
        .g = {
            .kick  = {"X.x...x...x.x...X.x...x...x.....", "X.x...x...x.x.x.X.....x.x.x.x..o"},
            .snare = {"....X.......X.......X.......X...", "....X..o....X.o.....X..o....X..o"},
            .ghost = {".......g.g.....g.......g.g....g.", "..g....g.g..g..g..g....g.g.g..gg"},
            .hat   = {"x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", "x.xgx.xgx.xgx.xgx.xgx.xgx.xgx.xg"},
            .perc  = {"r..r..r..r..r..rr..r..r..r..r..r", "r..r..r..r..rt.tr..r..r..r.tr.tr"},
            .bass  = {"0.0...1.0.2.....0.0...1.0...3...", "0.0.0.1.0.2.0...0.0...1.0.2.3.0."},
            .keys  = {"x..o.x..o..x.o..x..o.x..o..x.o..", "x.o.x.o.x..o.x.ox.o.x.o.x..o.x.o"},
            .fill  = "k.k.sgsgsgkgsksk",
        },
        .intro_bars = 12, .ascent_bars = 16, .rest_at = 72, .rest_len = 8, .diss_bars = 16,
        .drum_enter = 4, .bass_enter = 8, .rest_drum = 0.55f,
        .kick_pitch = 1.10f, .snare_pitch = 1.12f, .hat_bright = 1.14f,
        .pad_detune = 0.0060f, .pad_lfo = 0.115f, .keys_decay = 2.8f, .lead_decay = 4.2f, .tex_gain = 0.9f,
    },

    /* 11: Colony Transmission — 172 BPM Atmospheric Good-Looking Jungle (E Dorian) */
    {
        .info = {11, "Colony Transmission",
                 {"RAT-FM · Jungle Atmosférico · Em9", "RAT-FM · Atmospheric Jungle · Em9"},
                 "Em9", 172, 176,
                 CTX_BIT(RADIO_CTX_ARENA) | CTX_BIT(RADIO_CTX_BATTLE) | CTX_BIT(RADIO_CTX_STORY), 0.78f},
        .kit = KIT_VINTAGE_BREAK, .pad_engine = PAD_GLASS_SHIMMER, .keys_engine = KEYS_RHODES,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_SMOOTH_REESE, .tex_style = TEX_RADIO_DRIFT,
        .steps_per_bar = 16, .swing = 0.16f, .pad_bright = 1640.0f, .pad_gain = 1.12f,
        .keys_gain = 0.34f, .lead_gain = 0.28f, .drum_mix = 1.00f, .rev_scale = 1.35f, .del_scale = 1.15f,
        .chord_count = 8, .chord_bars = 2,
        .chords = {
            {40, {55, 59, 62, 66}}, {36, {55, 59, 62, 64}}, {38, {54, 57, 62, 64}}, {35, {54, 57, 59, 62}},
            {33, {55, 57, 60, 64}}, {36, {55, 60, 64, 66}}, {38, {57, 61, 64, 66}}, {35, {54, 59, 62, 66}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {41, {57, 60, 64, 67}}, {40, {55, 59, 62, 67}},
            {36, {55, 59, 64, 66}}, {35, {54, 59, 61, 66}},
        },
        .motif = {76, 79, 0, 83, 81, 0, 78, 76, 74, 76, 0, 79, 78, 0, 71, 0},
        .motif_every = 8, .motif_prob = 90, .motif_mode = 0,
        .bass_off = {0, 0, 7, 12, 5, 0, 7, 10},
        .g = {
            .kick  = {"X.........x.....X.....x...x.....", "X.....x...x.....X.........x.x..."},
            .snare = {"....X.......X.......X.......X...", "....X.......X.......X.....o.X..o"},
            .ghost = {"..g.....g.g...g.......g.g.....g.", "..g...g.g.g.g.g...g...g.g...g.g."},
            .hat   = {"..o...o...o...o...o...o...o...o.", "..o...o.o.o...o...o...o.o.o...o."},
            .perc  = {"..R...R...R...R...R...R...R...R.", "..R.R.R...R.R.R...R...R.R.R.R.R."},
            .bass  = {"0.......0.......1.......0.......", "0.....2.0.......1.....3.0...2..."},
            .keys  = {"x.......................o.......", "x...........o...........x......."},
            .fill  = "..g.g.sgsgrhsgsg",
        },
        .intro_bars = 24, .ascent_bars = 16, .rest_at = 80, .rest_len = 16, .diss_bars = 16,
        .drum_enter = 12, .bass_enter = 12, .rest_drum = 0.35f,
        .hat_bright = 0.88f, .pad_detune = 0.0075f, .pad_attack = 0.000024f, .pad_lfo = 0.070f,
        .lead_decay = 0.95f, .bass_decay = 8.0f, .tex_gain = 1.2f,
    },

    /* 12: Sector 7 Siege — 170 BPM Dark Techstep Battle Jungle (F minor 9) */
    {
        .info = {12, "Sector 7 Siege",
                 {"RAT-FM · Techstep Sombrio · Fm9", "RAT-FM · Dark Techstep Battle · Fm9"},
                 "Fm9", 170, 160,
                 CTX_BIT(RADIO_CTX_BATTLE) | CTX_BIT(RADIO_CTX_CRITICAL) | CTX_BIT(RADIO_CTX_ARENA), 0.88f},
        .kit = KIT_UMBRAL_DARK, .pad_engine = PAD_UMBRAL_DRONE, .keys_engine = KEYS_SONAR_BELLS,
        .lead_engine = LEAD_GLITCH_FM, .bass_style = BASS_SMOOTH_REESE, .tex_style = TEX_UMBRAL_WIND,
        .steps_per_bar = 16, .swing = 0.04f, .pad_bright = 1150.0f, .pad_gain = 0.95f,
        .keys_gain = 0.28f, .lead_gain = 0.28f, .drum_mix = 1.04f, .rev_scale = 1.15f, .del_scale = 1.10f,
        .chord_count = 4, .chord_bars = 1,
        .chords = {
            {29, {56, 60, 63, 67}}, {37, {56, 60, 63, 65}},
            {39, {55, 58, 63, 65}}, {36, {55, 58, 60, 63}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {34, {53, 56, 60, 65}}, {32, {55, 60, 63, 67}},
            {37, {56, 60, 65, 68}}, {31, {55, 58, 62, 65}},
        },
        .motif = {77, 0, 80, 79, 0, 75, 72, 0, 77, 0, 82, 80, 0, 75, 71, 0},
        .motif_every = 4, .motif_prob = 74, .motif_mode = 2,
        .bass_off = {0, 7, 1, 10, 6, 0, 7, 3},
        .g = {
            .kick  = {"X.....x...X...o.X.....x...X.o...", "X..o..x...X..xo.X..o..x.o.X...o."},
            .snare = {"....X.......X.......X.......X...", "....X..o....X.o.....X..o....X.o."},
            .ghost = {"...g.....g..g...g...g.....g..g..", "..gg....g..g.g.g..g.g..g.g..g.gg"},
            .hat   = {"x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", "x.xxx.x.x.xxx.x.x.xxx.x.x.x.xxx."},
            .perc  = {"..t.....t.......t.....t.......t.", "..t...t.t.......t.t...t.t..t...."},
            .bass  = {"0.0...1..0.2...30.0...1..0..3...", "0.0.0.1..0.2.0.30.0.0.1..0.2.3.1"},
            .keys  = {"o.......o...............o.......", "o.......o.......o.......o......."},
            .fill  = "k.s.sgsgs.sgsksh",
        },
        .intro_bars = 12, .ascent_bars = 12, .rest_at = 72, .rest_len = 8, .diss_bars = 16,
        .drum_enter = 2, .bass_enter = 4, .rest_drum = 0.50f,
        .kick_pitch = 0.96f, .snare_pitch = 0.92f, .hat_bright = 0.96f,
        .pad_detune = 0.0085f, .pad_lfo = 0.130f, .keys_decay = 1.6f, .lead_decay = 3.2f,
        .bass_glide = 180.0f, .bass_decay = 13.0f, .bass_harm = 1.30f, .tex_gain = 1.2f,
    },

    /* 13: Dawn Over the Heap — 160 BPM Luminous Ambient-Liquid Finale (Abmaj9) */
    {
        .info = {13, "Dawn Over the Heap",
                 {"RAT-FM · Amanhecer Liquid · Abmaj9", "RAT-FM · Luminous Liquid Finale · Abmaj9"},
                 "Abmaj9", 160, 160,
                 CTX_BIT(RADIO_CTX_VICTORY) | CTX_BIT(RADIO_CTX_TITLE) | CTX_BIT(RADIO_CTX_DESK), 0.52f},
        .kit = KIT_VINTAGE_BREAK, .pad_engine = PAD_GLASS_SHIMMER, .keys_engine = KEYS_AMBIENT_GUITAR,
        .lead_engine = LEAD_CHIME, .bass_style = BASS_UPRIGHT_SUB, .tex_style = TEX_CLEAN_AIR,
        .steps_per_bar = 16, .swing = 0.22f, .pad_bright = 1520.0f, .pad_gain = 1.08f,
        .keys_gain = 0.54f, .lead_gain = 0.30f, .drum_mix = 0.90f, .rev_scale = 1.35f, .del_scale = 1.15f,
        .chord_count = 4, .chord_bars = 2,
        .chords = {
            {32, {55, 58, 60, 63}}, {37, {56, 60, 63, 65}},
            {34, {53, 56, 60, 63}}, {39, {55, 58, 60, 63}},
        },
        .chord_b_count = 4,
        .chords_b = {
            {37, {56, 60, 63, 67}}, {39, {55, 58, 62, 65}},
            {32, {58, 60, 63, 67}}, {34, {53, 58, 62, 63}},
        },
        .motif = {75, 79, 80, 0, 84, 0, 82, 79, 75, 77, 79, 0, 82, 0, 80, 75},
        .motif_every = 4, .motif_prob = 88, .motif_mode = 0,
        .bass_off = {0, 0, 7, 12, 5, 7, 12, 0},
        .g = {
            .kick  = {"X.....x.x.......X.......x.x.....", "X.....x.x.......X..o..x.x...x..."},
            .snare = {"....X.....x.X.......X.....x.X...", "....X.....x.X.......X.....x.X.o."},
            .ghost = {"..g...g...g...g...g...g...g...g.", "..g...g..gg...g...g...g..gg...g."},
            .hat   = {"..o...o...o...o...o...o...o...o.", "..o...o...o.o.o...o...o...o.o.o."},
            .perc  = {"R.R.R.R.R.R.R.R.R.R.R.R.R.R.R.R.", "R.R.R.RRR.R.R.R.R.R.R.RRR.R.R.RR"},
            .bass  = {"0.....1.......2.0.......1...3...", "0.....1...2.....0.....1.......3."},
            .keys  = {"x..o..x..o..x..ox..o..x..o..x..o", "x..o..x..o..x.ox..o..x..o.ox.o.o"},
            .fill  = ".gsg.gsgsgsgsrhs",
        },
        .intro_bars = 16, .ascent_bars = 16, .rest_at = 64, .rest_len = 16, .diss_bars = 16,
        .drum_enter = 8, .bass_enter = 12, .rest_drum = 0.36f, .ride_return = true,
        .kick_pitch = 1.0f, .snare_pitch = 1.04f, .hat_bright = 1.15f,
        .pad_detune = 0.0045f, .pad_attack = 0.000035f, .keys_decay = 1.25f, .lead_decay = 2.0f, .tex_gain = 0.55f,
    },
};

/* --- DSP building blocks ----------------------------------------------------- */

static inline uint32_t rng_next(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x ? x : 0x9E3779B9u;
    return *s;
}

static inline float rng_unit(uint32_t *s)
{
    return (float)(rng_next(s) & 0xFFFFu) / 32768.0f - 1.0f;
}

static inline float midi_hz(int note)
{
    return 440.0f * powf(2.0f, (float)(note - 69) / 12.0f);
}

static inline float nz(float v, float def)
{
    return v > 0.0f ? v : def;
}

static inline float clampf(float x, float lo, float hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}

/* Zero-delay / TPT state-variable filter (stable across sweeps). */
typedef struct {
    float ic1;
    float ic2;
} Svf;

static inline void svf_tick(Svf *f, float in, float cutoff_hz, float q, float sr,
                            float *lp, float *bp, float *hp)
{
    float fc = clampf(cutoff_hz, 24.0f, sr * 0.42f);
    float g = tanf(PI_F * fc / sr);
    float k = 1.0f / clampf(q, 0.5f, 8.0f);
    float a1 = 1.0f / (1.0f + g * (g + k));
    float a2 = g * a1;
    float a3 = g * a2;
    float v3 = in - f->ic2;
    float v1 = a1 * f->ic1 + a2 * v3;
    float v2 = f->ic2 + a2 * f->ic1 + a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    if (lp) *lp = v2;
    if (bp) *bp = v1;
    if (hp) *hp = in - k * v1 - v2;
}

typedef struct {
    float z;
} OnePole;

static inline float onepole_lp(OnePole *p, float in, float coeff)
{
    p->z += coeff * (in - p->z);
    return p->z;
}

/* --- Multi-Kit Drum Synthesizer ---------------------------------------------- */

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
    float pan;
    float bright;
    float sh_val;
    int sh_cnt;
    Svf filt;
    OnePole lp;
} DrumVoice;

static void drum_trigger(DrumVoice *v, int sr, DrumKind kind, KitEngine kit,
                         float vel, float pitch_mul, float pan, float bright)
{
    v->active = true;
    v->age = 0;
    v->phase = 0.0;
    v->phase2 = 0.0;
    v->gain = vel;
    v->pitch = pitch_mul;
    v->pan = pan;
    v->bright = bright;
    v->sh_val = 0.0f;
    v->sh_cnt = 0;
    v->filt = (Svf){0};
    v->lp = (OnePole){0};

    float len_mul = (kit == KIT_UMBRAL_DARK) ? 2.10f : (kit == KIT_JAZZ_BRUSH) ? 0.72f : (kit == KIT_GLITCH_IDM) ? 0.62f : 1.0f;
    switch (kind) {
    case DRUM_KICK:   v->length = (int)((float)sr * 0.24f * (kit == KIT_DUB_ANALOG ? 1.55f : len_mul)); break;
    case DRUM_SNARE:  v->length = (int)((float)sr * 0.19f * len_mul); break;
    case DRUM_GHOST:  v->length = (int)((float)sr * 0.11f * len_mul); break;
    case DRUM_HAT_C:  v->length = (int)((float)sr * 0.055f * len_mul); break;
    case DRUM_HAT_O:  v->length = (int)((float)sr * 0.22f * len_mul); break;
    case DRUM_RIDE:   v->length = (int)((float)sr * (kit == KIT_JAZZ_BRUSH ? 0.36f : 0.28f)); break;
    case DRUM_SHAKER: v->length = (int)((float)sr * 0.065f); break;
    default:          v->length = (int)((float)sr * (kit == KIT_UMBRAL_DARK ? 0.42f : 0.085f)); break;
    }
}

static void drum_tick(DrumVoice *v, DrumKind kind, KitEngine kit, int sr, uint32_t *rng,
                      float *out_l, float *out_r, float *rev_send)
{
    if (!v->active) return;
    float t = (float)v->age / (float)sr;
    float s = 0.0f;
    float send = 0.0f;
    float sr_f = (float)sr;

    switch (kind) {
    case DRUM_KICK: {
        if (kit == KIT_UMBRAL_DARK) {
            /* Cavernous subterranean doom tom / sub-thud */
            double freq = (32.0 + 72.0 * exp(-(double)t * 14.0)) * (double)v->pitch;
            v->phase += TAU * freq / (double)sr;
            float body = sinf((float)v->phase) * expf(-t * 4.4f);
            float grit = sinf((float)(v->phase * 2.13)) * expf(-t * 18.0f) * 0.24f;
            float att = t < 0.005f ? t / 0.005f : 1.0f;
            s = tanhf((body + grit) * 1.35f) * att * v->gain * 0.85f;
            send = s * 0.45f;
        } else if (kit == KIT_JAZZ_BRUSH) {
            /* Featherweight acoustic jazz bass drum */
            double freq = (58.0 + 88.0 * exp(-(double)t * 48.0)) * (double)v->pitch;
            v->phase += TAU * freq / (double)sr;
            float body = sinf((float)v->phase) * expf(-t * 17.0f);
            float skin = rng_unit(rng) * expf(-t * 60.0f) * 0.12f;
            s = (body + skin) * v->gain * 0.62f;
            send = s * 0.10f;
        } else if (kit == KIT_GLITCH_IDM) {
            /* Fast experimental sine-zap kick */
            double freq = (52.0 + 340.0 * exp(-(double)t * 68.0)) * (double)v->pitch;
            v->phase += TAU * freq / (double)sr;
            float body = tanhf(sinf((float)v->phase) * 1.4f) * expf(-t * 15.0f);
            s = body * v->gain * 0.72f;
            send = s * 0.08f;
        } else if (kit == KIT_DUB_ANALOG) {
            /* Deep 808 dub pressure kick */
            double freq = (39.0 + 96.0 * exp(-(double)t * 28.0)) * (double)v->pitch;
            v->phase += TAU * freq / (double)sr;
            float body = sinf((float)v->phase) * expf(-t * 6.2f);
            float att = t < 0.003f ? t / 0.003f : 1.0f;
            s = body * att * v->gain * 0.80f;
        } else {
            /* Warm punchy vintage jungle break kick */
            double freq = (46.0 + 118.0 * exp(-(double)t * 36.0)) * (double)v->pitch;
            v->phase += TAU * freq / (double)sr;
            float body = sinf((float)v->phase) * expf(-t * 10.5f);
            float click = sinf((float)(v->phase * 3.1)) * expf(-t * 95.0f) * 0.28f;
            float att = t < 0.002f ? t / 0.002f : 1.0f;
            s = (body + click) * att * v->gain * 0.78f;
        }
        break;
    }
    case DRUM_SNARE:
    case DRUM_GHOST: {
        bool ghost = (kind == DRUM_GHOST);
        if (kit == KIT_UMBRAL_DARK) {
            /* Dark metallic pipe / anvil cavern clang + filtered dust */
            double f1 = (ghost ? 210.0 : 162.0) * (double)v->pitch;
            v->phase += TAU * f1 / (double)sr;
            v->phase2 += TAU * f1 * 2.756 / (double)sr;
            float metal = sinf((float)v->phase + sinf((float)v->phase2) * 1.15f * expf(-t * 9.0f));
            float bp = 0.0f;
            svf_tick(&v->filt, rng_unit(rng), 980.0f * v->bright, 1.8f, sr_f, NULL, &bp, NULL);
            float env = expf(-t * (ghost ? 14.0f : 6.8f));
            s = (metal * 0.58f + bp * 0.52f) * env * v->gain * (ghost ? 0.45f : 0.78f);
            send = s * 0.72f;
        } else if (kit == KIT_JAZZ_BRUSH) {
            /* Crisp high-tuned bebop brush snare */
            double f_shell = (ghost ? 295.0 : 258.0) * (double)v->pitch * (1.0 + 0.25 * exp(-(double)t * 70.0));
            v->phase += TAU * f_shell / (double)sr;
            float body = sinf((float)v->phase) * expf(-t * (ghost ? 44.0f : 32.0f)) * 0.48f;
            float bp = 0.0f;
            svf_tick(&v->filt, rng_unit(rng), (ghost ? 3800.0f : 3200.0f) * v->bright, 0.95f, sr_f, NULL, &bp, NULL);
            float brush = bp * expf(-t * (ghost ? 28.0f : 19.0f));
            s = (body + brush * 1.10f) * v->gain * (ghost ? 0.50f : 0.78f);
            send = s * 0.16f;
        } else if (kit == KIT_GLITCH_IDM) {
            /* Sample-and-hold bit-reduced micro-snare */
            if (++v->sh_cnt >= (ghost ? 5 : 4)) {
                v->sh_cnt = 0;
                v->sh_val = rng_unit(rng);
            }
            float bp = 0.0f;
            svf_tick(&v->filt, v->sh_val, (ghost ? 3400.0f : 1950.0f) * v->bright, 2.2f, sr_f, NULL, &bp, NULL);
            float env = expf(-t * (ghost ? 55.0f : 34.0f));
            s = bp * env * v->gain * (ghost ? 0.55f : 0.82f);
            send = s * 0.28f;
        } else {
            double f_shell = (ghost ? 235.0 : 198.0) * (double)v->pitch * (1.0 + 0.38 * exp(-(double)t * 55.0));
            v->phase += TAU * f_shell / (double)sr;
            float body = sinf((float)v->phase) * expf(-t * (ghost ? 36.0f : 24.0f)) * (ghost ? 0.55f : 0.78f);
            float bp = 0.0f, hp = 0.0f;
            svf_tick(&v->filt, rng_unit(rng), (ghost ? 2900.0f : 2300.0f) * v->bright, 1.15f, sr_f, NULL, &bp, &hp);
            float wire = (bp * 1.15f + hp * 0.45f) * expf(-t * (ghost ? 30.0f : 16.5f));
            float att = t < 0.0012f ? t / 0.0012f : 1.0f;
            s = (body + wire * 1.05f) * att * v->gain * (ghost ? 0.58f : 0.88f);
            send = s * (ghost ? 0.16f : 0.26f);
        }
        break;
    }
    case DRUM_HAT_C:
    case DRUM_HAT_O: {
        bool open = (kind == DRUM_HAT_O);
        if (kit == KIT_UMBRAL_DARK) {
            /* Dark low-passed dust swish */
            float bp = 0.0f;
            svf_tick(&v->filt, rng_unit(rng), (open ? 1900.0f : 2400.0f) * v->bright, 1.4f, sr_f, NULL, &bp, NULL);
            float env = expf(-t * (open ? 6.5f : 22.0f));
            s = bp * env * v->gain * 0.44f;
            send = s * 0.55f;
        } else if (kit == KIT_GLITCH_IDM) {
            /* Crisp micro-click / reversed-envelope tick */
            float frac = (float)v->age / (float)(v->length > 0 ? v->length : 1);
            float env = open ? (frac * expf(-(1.0f - frac) * 2.5f)) : expf(-t * 85.0f);
            float hp = 0.0f;
            svf_tick(&v->filt, rng_unit(rng), 7400.0f * v->bright, 1.8f, sr_f, NULL, NULL, &hp);
            s = hp * env * v->gain * 0.46f;
            send = s * 0.22f;
        } else {
            float n = rng_unit(rng);
            v->phase += TAU * 3180.0 * (double)v->pitch / (double)sr;
            v->phase2 += TAU * 4730.0 * (double)v->pitch / (double)sr;
            float metal = (sinf((float)v->phase) * sinf((float)v->phase2)) * 0.36f + n * 0.64f;
            float bp = 0.0f;
            svf_tick(&v->filt, metal, (open ? 5800.0f : 6600.0f) * v->bright, 1.25f, sr_f, NULL, &bp, NULL);
            float smooth = onepole_lp(&v->lp, bp, 0.72f);
            float env = expf(-t * (open ? 11.5f : 44.0f));
            s = smooth * env * v->gain * (open ? 0.58f : 0.50f);
            send = s * (open ? 0.30f : 0.14f);
        }
        break;
    }
    case DRUM_RIDE: {
        if (kit == KIT_JAZZ_BRUSH) {
            /* Authentic sizzling acoustic jazz ride cymbal */
            v->phase += TAU * 1980.0 * (double)v->pitch / (double)sr;
            v->phase2 += TAU * 3120.0 * (double)v->pitch / (double)sr;
            float ping = (sinf((float)v->phase) * 0.55f + sinf((float)v->phase2) * 0.45f) * expf(-t * 14.0f);
            float bp = 0.0f;
            svf_tick(&v->filt, rng_unit(rng), 5400.0f * v->bright, 1.15f, sr_f, NULL, &bp, NULL);
            float sizzle = bp * expf(-t * 6.5f) * 0.75f;
            s = (ping * 0.52f + sizzle * 0.68f) * v->gain * 0.64f;
            send = s * 0.26f;
        } else {
            v->phase += TAU * 2410.0 * (double)v->pitch / (double)sr;
            v->phase2 += TAU * 3890.0 * (double)v->pitch / (double)sr;
            float bell = (sinf((float)v->phase) + sinf((float)v->phase2) * 0.7f) * 0.42f;
            float bp = 0.0f;
            svf_tick(&v->filt, bell + rng_unit(rng) * 0.58f, 4800.0f * v->bright, 1.35f, sr_f, NULL, &bp, NULL);
            float env = expf(-t * 8.5f);
            s = bp * env * v->gain * 0.58f;
            send = s * 0.34f;
        }
        break;
    }
    case DRUM_SHAKER: {
        float bp = 0.0f;
        svf_tick(&v->filt, rng_unit(rng), 4600.0f * v->bright, 1.30f, sr_f, NULL, &bp, NULL);
        float att = t < 0.010f ? t / 0.010f : 1.0f;
        float env = att * expf(-t * 34.0f);
        s = bp * env * v->gain * 0.42f;
        send = s * 0.16f;
        break;
    }
    case DRUM_RIM: {
        if (kit == KIT_UMBRAL_DARK) {
            /* Cavernous echoing metal chime / stone strike */
            v->phase += TAU * 390.0 * (double)v->pitch / (double)sr;
            v->phase2 += TAU * 390.0 * 2.414 * (double)v->pitch / (double)sr;
            float clang = sinf((float)v->phase + sinf((float)v->phase2) * 0.9f * expf(-t * 5.0f)) * expf(-t * 4.8f);
            s = clang * v->gain * 0.62f;
            send = s * 0.85f;
        } else if (kit == KIT_GLITCH_IDM) {
            /* Resonant FM micro-woodblock */
            v->phase += TAU * 1320.0 * (double)v->pitch / (double)sr;
            v->phase2 += TAU * 2980.0 * (double)v->pitch / (double)sr;
            float ping = sinf((float)v->phase + sinf((float)v->phase2) * 0.7f) * expf(-t * 58.0f);
            s = ping * v->gain * 0.58f;
            send = s * 0.44f;
        } else if (kit == KIT_DUB_ANALOG) {
            /* Organic downward-pitch dub conga / spring rim */
            double f = (280.0 + 180.0 * exp(-(double)t * 32.0)) * (double)v->pitch;
            v->phase += TAU * f / (double)sr;
            s = sinf((float)v->phase) * expf(-t * 16.0f) * v->gain * 0.60f;
            send = s * 0.62f;
        } else {
            v->phase += TAU * 840.0 * (double)v->pitch / (double)sr;
            v->phase2 += TAU * 1690.0 * (double)v->pitch / (double)sr;
            float wood = (sinf((float)v->phase) * 0.68f + sinf((float)v->phase2) * 0.32f) * expf(-t * 40.0f);
            s = wood * v->gain * 0.55f;
            send = s * 0.46f;
        }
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
    if (v->age >= v->length) v->active = false;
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
    Svf filt;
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
    int age;
    Svf filt;
} BassVoice;

/* --- Synthesis Deck (Two decks allow seamless DJ crossfades) ----------------- */

typedef struct {
    bool active;
    int track_id;
    int bar;
    int step;
    double sample_pos;
    double step_len;
    double lfo_pad;
    double lfo_trem;
    double lfo_tex;
    uint32_t rng;
    int arp_i;

    RadioPhase phase;

    DrumVoice drums[DRUM_VOICE_COUNT];
    BassVoice bass;
    ToneVoice pad[MAX_VOICES];
    ToneVoice keys[MAX_VOICES];
    ToneVoice lead;

    Svf pad_filt_l;
    Svf pad_filt_r;
    Svf break_filt_l;
    Svf break_filt_r;
    Svf wind_filt_l;
    Svf wind_filt_r;
    OnePole sub_hpf_l;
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
    float ctx_hold_sec;
    float switch_cooldown;
    int intensity;

    float sm_drum_gain;
    float sm_pad_open;

    Deck decks[2];
    int cur_deck;
    bool transitioning;
    float xfade;
    float xfade_dur;

    int bag[RADIO_TRACK_COUNT];
    int bag_pos;
    int history[RADIO_HISTORY_LEN];
    int history_count;
    uint32_t change_serial;
    int tracks_played;
    int transitions_done;

    StereoDelay delay;
    StereoReverb reverb;
    OnePole dc_l, dc_r;
    OnePole air_l, air_r;
    float lim_gain;
};

/* --- Metadata accessors ------------------------------------------------------ */

const RadioTrackInfo *radio_track_info(int track_id)
{
    if (track_id < 0 || track_id >= RADIO_TRACK_COUNT) return &tracks[0].info;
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

/* --- Reverb & Delay ---------------------------------------------------------- */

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
    const float feedback = 0.85f;
    const float damp = 0.34f;
    float acc_l = 0.0f, acc_r = 0.0f;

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

    float fl = onepole_lp(&d->damp_l, dl, 0.26f);
    float fr = onepole_lp(&d->damp_r, dr, 0.26f);

    d->buf_l[d->write] = tanhf(in_l + fr * 0.44f);
    d->buf_r[d->write] = tanhf(in_r + fl * 0.44f);
    d->write = (d->write + 1) & DELAY_MASK;

    *out_l = dl;
    *out_r = dr;
}

/* --- Deck initialization & sequencer ----------------------------------------- */

static RadioPhase phase_for_bar(int bar, const TrackSpec *t)
{
    if (bar < t->intro_bars) return RADIO_PHASE_IMMERSION;
    if (bar < t->intro_bars + t->ascent_bars) return RADIO_PHASE_ASCENT;
    if (t->rest_len > 0 && bar >= t->rest_at && bar < t->rest_at + t->rest_len) return RADIO_PHASE_REST;
    if (bar >= t->info.bars_total - t->diss_bars) return RADIO_PHASE_DISSOLUTION;
    if (t->rest_len > 0 && bar >= t->rest_at + t->rest_len) return RADIO_PHASE_RETURN;
    return RADIO_PHASE_TRANCE;
}

static void deck_start(Deck *d, int track_id, int sample_rate, uint32_t seed, int start_bar)
{
    memset(d, 0, sizeof *d);
    d->active = true;
    d->track_id = (track_id >= 0 && track_id < RADIO_TRACK_COUNT) ? track_id : 0;
    const TrackSpec *t = &tracks[d->track_id];
    d->bar = start_bar;
    d->step = -1;
    d->sample_pos = 0.0;
    /* Step length: 16th notes in 4/4, 8th/16th subdivision in 7/8 (14) and 12/8 (12) */
    double sub = (t->steps_per_bar == 12) ? 3.0 : 4.0;
    d->step_len = (double)sample_rate * 60.0 / (double)t->info.bpm / sub;
    d->rng = seed | 1u;
    d->phase = phase_for_bar(d->bar, t);
    d->bass.cur_freq = midi_hz(t->chords[0].root);
    d->bass.target_freq = d->bass.cur_freq;
}

static void trigger_pad_chord(Deck *d, const TrackSpec *t, const Chord *c, float energy)
{
    static const float pans[MAX_VOICES] = {-0.62f, -0.26f, 0.26f, 0.62f, 0.0f};
    int extra = (t->pad_engine == PAD_UMBRAL_DRONE) ? (c->root + 7) : (c->root + 24);
    int notes[MAX_VOICES] = {c->notes[0], c->notes[1], c->notes[2], c->notes[3], extra};
    float pg = nz(t->pad_gain, 1.0f);
    for (int i = 0; i < MAX_VOICES; i++) {
        ToneVoice *v = &d->pad[i];
        v->active = true;
        v->freq = midi_hz(notes[i]);
        v->target = (i == 4 ? 0.16f : 0.24f) * (0.75f + 0.25f * energy) * pg;
        v->attack = nz(t->pad_attack, 0.000045f);
        v->release = 0.000018f;
        v->pan = pans[i];
    }
}

static void trigger_keys_chord(Deck *d, const TrackSpec *t, const Chord *c, float vel, bool invert)
{
    static const float pans[4] = {-0.44f, -0.15f, 0.15f, 0.44f};
    for (int i = 0; i < 4; i++) {
        ToneVoice *v = &d->keys[i];
        int midi = c->notes[i] + (invert && i == 0 ? 12 : 0);
        v->active = true;
        v->freq = midi_hz(midi);
        v->env = 1.0f;
        v->vel = vel * t->keys_gain;
        v->pan = pans[i];
        v->age = 0;
        v->p1 = 0.0;
        v->p2 = 0.0;
        v->filt = (Svf){0};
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
    v->filt = (Svf){0};
}

static void trigger_bass_note(Deck *d, int midi, float vel, int hold_samples)
{
    d->bass.target_freq = midi_hz(midi);
    d->bass.vel = vel;
    d->bass.hold = hold_samples;
    d->bass.age = 0;
    if (d->bass.env < 0.05f) {
        d->bass.cur_freq = d->bass.target_freq;
    }
}

static inline float lvl_of(char c)
{
    switch (c) {
    case 'X': return 1.00f;
    case 'x': return 0.74f;
    case 'o': return 0.46f;
    case 'g': return 0.30f;
    default: return 0.0f;
    }
}

static inline char pat_at(const char *p, int idx)
{
    int n = p != NULL ? (int)strlen(p) : 0;
    return n > 0 ? p[idx % n] : '.';
}

static void deck_step(Deck *d, int sr, float energy, RadioMode mode)
{
    const TrackSpec *t = &tracks[d->track_id];
    const Groove *g = &t->g;
    int bar = d->bar;
    int step = d->step;
    int spb = t->steps_per_bar > 0 ? t->steps_per_bar : 16;
    d->phase = phase_for_bar(bar, t);

    const int cb = t->chord_bars > 0 ? t->chord_bars : 2;
    const bool use_b = t->chord_b_count > 0 &&
                       (d->phase == RADIO_PHASE_REST ||
                        (d->phase == RADIO_PHASE_RETURN && ((bar - t->rest_at) / (cb * t->chord_b_count)) % 2 == 1));
    const Chord *ch = use_b ? &t->chords_b[(bar / cb) % t->chord_b_count]
                            : &t->chords[(bar / cb) % t->chord_count];
    bool chord_start = (bar % cb == 0) && (step == 0);
    bool bar4_fill = ((bar % 4) == 3);
    bool bar8_var = ((bar % 8) >= 4);
    bool bar16_var = ((bar % 16) >= 8);
    const int v = bar8_var ? 1 : 0;
    const int pi = (bar % 2) * spb + step;
    const int total = t->info.bars_total;

    float phase_drum = 1.0f;
    float phase_bass = 1.0f;
    float phase_keys = 1.0f;
    switch (d->phase) {
    case RADIO_PHASE_IMMERSION: {
        float k = clampf((float)(bar - t->drum_enter + 1) / 8.0f, 0.0f, 1.0f);
        phase_drum = bar < t->drum_enter ? 0.0f : 0.45f * k;
        phase_bass = (bar < t->bass_enter) ? 0.0f : 0.72f;
        phase_keys = 0.88f;
        break;
    }
    case RADIO_PHASE_ASCENT:
        phase_drum = 0.74f + 0.26f * clampf((float)(bar - t->intro_bars) / (float)(t->ascent_bars > 0 ? t->ascent_bars : 1), 0.0f, 1.0f);
        phase_bass = 0.92f;
        phase_keys = 0.96f;
        break;
    case RADIO_PHASE_TRANCE:
        phase_drum = 1.0f;
        phase_bass = 1.0f;
        phase_keys = 0.92f;
        break;
    case RADIO_PHASE_REST:
        phase_drum = nz(t->rest_drum, 0.32f);
        phase_bass = (bar % 16 < 12) ? 0.28f : 0.68f;
        phase_keys = 1.15f;
        break;
    case RADIO_PHASE_RETURN:
        phase_drum = 1.05f;
        phase_bass = 1.05f;
        phase_keys = 1.00f;
        break;
    case RADIO_PHASE_DISSOLUTION:
        phase_drum = clampf(1.0f - (float)(bar - (total - t->diss_bars)) / (float)(t->diss_bars > 0 ? t->diss_bars : 1), 0.15f, 1.0f);
        phase_bass = 0.68f;
        phase_keys = 0.90f;
        break;
    default: break;
    }

    if (mode == RADIO_MODE_JUNGLE && phase_drum < 0.75f && t->drum_mix >= 0.70f) {
        phase_drum = 0.78f;
        phase_bass = phase_bass < 0.8f ? 0.85f : phase_bass;
    } else if (mode == RADIO_MODE_AMBIENT) {
        phase_drum *= 0.32f;
        phase_keys *= 1.12f;
    }

    /* 1. Pad / Drone / Organ chord */
    if (chord_start) {
        trigger_pad_chord(d, t, ch, energy);
    }

    /* 2. Keys / Guitar / Sonar Bells / Acid Pluck */
    {
        float kl = lvl_of(pat_at(g->keys[v], pi));
        if (kl > 0.0f && !(step == spb - 2 && d->phase == RADIO_PHASE_IMMERSION)) {
            if (t->keys_arp) {
                int n = d->arp_i++;
                int note = ch->notes[(n * 3 + bar) & 3] + ((n & 4) ? 12 : 0);
                ToneVoice *kv = &d->keys[n & 3];
                kv->active = true;
                kv->freq = midi_hz(note);
                kv->env = 1.0f;
                kv->vel = kl * 1.08f * phase_keys * t->keys_gain;
                kv->pan = ((n & 1) ? 0.36f : -0.36f);
                kv->age = 0;
                kv->p1 = 0.0;
                kv->p2 = 0.0;
                kv->filt = (Svf){0};
            } else {
                trigger_keys_chord(d, t, ch, kl * 0.95f * phase_keys, bar16_var);
            }
        }
    }

    /* 3. 16-Step Melodic / Jazz Solo / Umbral Whisper Phrase */
    bool allow_lead = (t->motif_mode == 3) ||
                      (d->phase == RADIO_PHASE_IMMERSION || d->phase == RADIO_PHASE_REST ||
                       d->phase == RADIO_PHASE_RETURN || (d->phase == RADIO_PHASE_TRANCE && bar16_var));
    if (t->lead_gain > 0.0f && allow_lead) {
        int every = t->motif_every > 0 ? t->motif_every : 4;
        int gs = bar * spb + step;
        if ((gs % every) == 0 && (t->motif_mode == 3 || (bar % 2) == 0 || d->phase == RADIO_PHASE_RETURN)) {
            int m_idx = (gs / every) & 15;
            if (t->motif_mode == 1 && bar16_var) m_idx = 15 - m_idx;
            int note = t->motif[m_idx];
            int prob = t->motif_prob > 0 ? t->motif_prob : 78;
            if (note > 0 && ((int)(rng_next(&d->rng) % 100u) < prob)) {
                int shift = (bar % 16 == 12) ? 12 : 0;
                if (t->motif_mode == 2 && (m_idx & 3) == 3 && bar8_var) shift += 12;
                if (t->lead_engine == LEAD_JAZZ_HORN && bar8_var && (m_idx % 5 == 0)) shift += 2; /* jazz passing inflection */
                float pan = (m_idx % 2 == 0) ? -0.34f : 0.34f;
                trigger_lead_note(d, note + shift, t->lead_gain * 0.62f, pan);
            }
        }
    }

    /* 4. Bassline / Walking Jazz Bass / Abyssal Drone */
    if (phase_bass > 0.05f) {
        const char *bp = g->bass[v];
        char bc = pat_at(bp, pi);
        if (bc >= '0' && bc <= '7') {
            int k = bc - '0';
            int gap = 1;
            while (gap < spb && pat_at(bp, pi + gap) == '.') gap++;
            float vel = (k == 0 ? 0.94f : 0.76f);
            int hold = (int)(d->step_len * (gap * 0.94 > 1.5 ? gap * 0.94 : 1.5));
            trigger_bass_note(d, ch->root + t->bass_off[k], vel * phase_bass, hold);
        }
    }

    /* 5. Multi-Kit Drum Engine */
    if (phase_drum > 0.05f) {
        float dg = phase_drum * nz(t->drum_mix, 1.0f) * (0.78f + 0.28f * energy);
        float vel_jit = 0.90f + 0.18f * (0.5f + 0.5f * rng_unit(&d->rng));
        float br = (mode == RADIO_MODE_FOCUS) ? 0.78f : 0.96f;
        float brh = br * nz(t->hat_bright, 1.0f);
        float kp = nz(t->kick_pitch, 1.0f);
        float sp = nz(t->snare_pitch, 1.0f);
        bool breakdown = (d->phase == RADIO_PHASE_REST);

        float kl = lvl_of(pat_at(g->kick[v], pi));
        if (kl > 0.0f && !breakdown) {
            drum_trigger(&d->drums[DRUM_KICK], sr, DRUM_KICK, t->kit, kl * 0.96f * dg * vel_jit, kp, 0.0f, br);
        }
        float sl = lvl_of(pat_at(g->snare[v], pi));
        if (sl > 0.0f && !breakdown) {
            drum_trigger(&d->drums[DRUM_SNARE], sr, DRUM_SNARE, t->kit, sl * 0.88f * dg * vel_jit, sp, 0.0f, br);
        } else if (sl > 0.0f && breakdown && sl >= 0.7f) {
            drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, t->kit, 0.40f * dg, 1.0f, 0.25f, br);
        }
        float gl = lvl_of(pat_at(g->ghost[v], pi));
        if (gl > 0.0f) {
            float gpitch = (1.06f + 0.06f * rng_unit(&d->rng)) * sp;
            drum_trigger(&d->drums[DRUM_GHOST], sr, DRUM_GHOST, t->kit, gl * 1.25f * dg * vel_jit, gpitch,
                         (step & 1) ? 0.16f : -0.16f, br);
        }
        float hl = lvl_of(pat_at(g->hat[v], pi));
        if (hl > 0.0f) {
            drum_trigger(&d->drums[DRUM_HAT_C], sr, DRUM_HAT_C, t->kit, hl * 0.62f * dg * vel_jit, 1.0f, 0.22f, brh);
        }
        switch (pat_at(g->perc[v], pi)) {
        case 'r':
            drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, t->kit, 0.44f * dg, 1.0f, -0.30f, br);
            break;
        case 't':
            drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, t->kit, 0.38f * dg, 1.22f, 0.30f, br);
            break;
        case 's':
            drum_trigger(&d->drums[DRUM_SHAKER], sr, DRUM_SHAKER, t->kit, 0.34f * dg * vel_jit, 1.0f, -0.26f, brh);
            break;
        case 'R':
            if (d->phase != RADIO_PHASE_IMMERSION || t->kit == KIT_JAZZ_BRUSH) {
                if (!t->ride_return || d->phase == RADIO_PHASE_RETURN || d->phase == RADIO_PHASE_TRANCE) {
                    drum_trigger(&d->drums[DRUM_RIDE], sr, DRUM_RIDE, t->kit, 0.44f * dg * vel_jit, 1.0f, -0.32f, brh);
                }
            }
            break;
        case 'O':
            drum_trigger(&d->drums[DRUM_HAT_O], sr, DRUM_HAT_O, t->kit, 0.38f * dg, 1.0f, 0.28f, brh);
            break;
        default: break;
        }
        if (bar4_fill && !breakdown) {
            switch (pat_at(g->fill, step)) {
            case 'k': drum_trigger(&d->drums[DRUM_KICK], sr, DRUM_KICK, t->kit, 0.72f * dg, kp, 0.0f, br); break;
            case 's': drum_trigger(&d->drums[DRUM_SNARE], sr, DRUM_SNARE, t->kit, 0.64f * dg, sp * 1.03f, 0.0f, br); break;
            case 'g': drum_trigger(&d->drums[DRUM_GHOST], sr, DRUM_GHOST, t->kit, 0.44f * dg, 1.12f * sp, -0.10f, br); break;
            case 'r': drum_trigger(&d->drums[DRUM_RIM], sr, DRUM_RIM, t->kit, 0.50f * dg, 1.0f, 0.25f, br); break;
            case 'h': drum_trigger(&d->drums[DRUM_HAT_O], sr, DRUM_HAT_O, t->kit, 0.38f * dg, 1.0f, 0.28f, brh); break;
            case 'c': drum_trigger(&d->drums[DRUM_RIDE], sr, DRUM_RIDE, t->kit, 0.45f * dg, 1.0f, -0.30f, brh); break;
            default: break;
            }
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
    int spb = t->steps_per_bar > 0 ? t->steps_per_bar : 16;

    /* Advance musical clock with per-track swing & meter */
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
            if (d->step >= spb) {
                d->step = 0;
                d->bar++;
            }
            deck_step(d, sr, energy, mode);
        }
    }

    /* Slow organic LFOs */
    d->lfo_pad += TAU * (double)nz(t->pad_lfo, 0.085f) / (double)sr;
    if (d->lfo_pad > TAU) d->lfo_pad -= TAU;
    d->lfo_trem += TAU * (double)nz(t->trem_hz, 2.65f) / (double)sr;
    if (d->lfo_trem > TAU) d->lfo_trem -= TAU;
    d->lfo_tex += TAU * 0.04 / (double)sr;
    if (d->lfo_tex > TAU) d->lfo_tex -= TAU;

    /* 1. Multi-Kit Drums */
    float dr_l = 0.0f, dr_r = 0.0f, dr_rev = 0.0f;
    for (int i = 0; i < DRUM_VOICE_COUNT; i++) {
        drum_tick(&d->drums[i], (DrumKind)i, t->kit, sr, &d->rng, &dr_l, &dr_r, &dr_rev);
    }
    float break_cut = 14500.0f;
    if (d->phase == RADIO_PHASE_IMMERSION) {
        break_cut = 1800.0f + 12700.0f * (float)d->bar / (float)(t->intro_bars > 0 ? t->intro_bars : 16);
    } else if (d->phase == RADIO_PHASE_REST) {
        break_cut = 2400.0f;
    } else if (d->phase == RADIO_PHASE_DISSOLUTION) {
        break_cut = 3600.0f;
    }
    if (mode == RADIO_MODE_FOCUS && break_cut > 9200.0f) break_cut = 9200.0f;
    if (break_cut < 12000.0f) {
        svf_tick(&d->break_filt_l, dr_l, break_cut, 0.85f, sr_f, &dr_l, NULL, NULL);
        svf_tick(&d->break_filt_r, dr_r, break_cut, 0.85f, sr_f, &dr_r, NULL, NULL);
    }

    /* 2. Bass Engine (Pure Sub, Acoustic Walking Upright, Analog, Reese, Abyssal Drone) */
    BassVoice *b = &d->bass;
    float bass_mono = 0.0f;
    float bass_side = 0.0f;
    b->cur_freq += (b->target_freq - b->cur_freq) * (nz(t->bass_glide, 120.0f) / sr_f);
    if (b->hold > 0) {
        b->hold--;
        b->env += (b->vel - b->env) * (95.0f / sr_f);
    } else {
        b->env *= expf(-nz(t->bass_decay, 11.0f) / sr_f);
    }
    if (b->env > 0.0005f) {
        float b_age_s = (float)b->age / sr_f;
        b->age++;
        b->p_sub += TAU * (double)b->cur_freq / (double)sr;
        if (b->p_sub > TAU) b->p_sub -= TAU;
        float sub = sinf((float)b->p_sub);
        float upper = 0.0f;

        if (t->bass_style == BASS_UPRIGHT_SUB) {
            /* Acoustic double-bass: finger pluck transient + warm woody 2nd/3rd harmonics */
            b->p_a += TAU * (double)b->cur_freq * 2.0 / (double)sr;
            if (b->p_a > TAU) b->p_a -= TAU;
            float pluck = expf(-b_age_s * 38.0f);
            float woody = sinf((float)b->p_a) * (0.28f + 0.36f * pluck) +
                          sinf((float)(b->p_sub * 3.0)) * (0.10f + 0.22f * pluck);
            upper = woody * (0.45f + 0.55f * b->env);
        } else if (t->bass_style == BASS_ABYSSAL_DRONE) {
            /* Subterranean dark bowed sub-octave + slow-breathing low growl */
            double f_lo = (double)b->cur_freq * 0.5;
            b->p_a += TAU * f_lo / (double)sr;
            b->p_b += TAU * (double)b->cur_freq * 1.0085 / (double)sr;
            if (b->p_a > TAU) b->p_a -= TAU;
            if (b->p_b > TAU) b->p_b -= TAU;
            float deep_oct = sinf((float)b->p_a) * 0.45f;
            float saw = ((float)(b->p_b / TAU) * 2.0f - 1.0f);
            float lp = 0.0f;
            svf_tick(&b->filt, saw, 125.0f + 75.0f * sinf((float)d->lfo_pad), 1.65f, sr_f, &lp, NULL, NULL);
            upper = deep_oct + lp * 0.48f;
            bass_side = lp * 0.08f * sinf((float)d->lfo_tex) * b->env;
        } else if (t->bass_style == BASS_SMOOTH_REESE || t->bass_style == BASS_ANALOG_WARM) {
            double det = (t->bass_style == BASS_SMOOTH_REESE) ? 1.0068 : 1.0028;
            b->p_a += TAU * (double)b->cur_freq * 2.0 / (double)sr;
            b->p_b += TAU * (double)b->cur_freq * 2.0 * det / (double)sr;
            if (b->p_a > TAU) b->p_a -= TAU;
            if (b->p_b > TAU) b->p_b -= TAU;
            float saw1 = (float)(b->p_a / TAU) * 2.0f - 1.0f;
            float saw2 = (float)(b->p_b / TAU) * 2.0f - 1.0f;
            float reese_cut = (t->bass_style == BASS_SMOOTH_REESE ? 380.0f : 290.0f) + 150.0f * sinf((float)d->lfo_pad);
            float lp = 0.0f;
            svf_tick(&b->filt, (saw1 + saw2) * 0.5f, reese_cut, 1.25f, sr_f, &lp, NULL, NULL);
            upper = lp * (t->bass_style == BASS_SMOOTH_REESE ? 0.36f : 0.24f);
            bass_side = (saw1 - saw2) * 0.035f * b->env;
        }
        bass_mono = (sub * 0.28f + upper * 0.34f * nz(t->bass_harm, 1.0f)) * b->env;
    }

    /* 3. Multi-Engine Harmonic Bed (ROMpler, Umbral Drone, Glass Shimmer, Hammond Organ, Tape Granular) */
    float pd_l = 0.0f, pd_r = 0.0f;
    float lfo_s = sinf((float)d->lfo_pad);
    float trem = sinf((float)d->lfo_trem);
    float det = nz(t->pad_detune, 0.0042f);

    for (int i = 0; i < MAX_VOICES; i++) {
        ToneVoice *v = &d->pad[i];
        if (!v->active) continue;
        v->env += (v->target - v->env) * (v->target > v->env ? v->attack : v->release);
        double f = (double)v->freq;
        float w = 0.0f;

        if (t->pad_engine == PAD_UMBRAL_DRONE) {
            /* Dark bowed sub-octave + beating micro-detuned unison + ominous fifth */
            double f_wob = f * (1.0 + 0.003 * (double)lfo_s);
            v->p1 += TAU * (f_wob * 0.5) / (double)sr;
            v->p2 += TAU * (f_wob * (1.0 + (double)det)) / (double)sr;
            v->p3 += TAU * (f_wob * (1.0 - (double)det * 0.92)) / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            if (v->p3 > TAU) v->p3 -= TAU;
            float saw2 = (float)(v->p2 / TAU) * 2.0f - 1.0f;
            float saw3 = (float)(v->p3 / TAU) * 2.0f - 1.0f;
            float bowed = sinf((float)v->p1) * 0.52f + (saw2 + saw3) * 0.28f;
            w = tanhf(bowed * 1.3f) * v->env * 0.42f;
        } else if (t->pad_engine == PAD_GLASS_SHIMMER) {
            /* Crystalline airy octave + 12th shimmer */
            v->p1 += TAU * f / (double)sr;
            v->p2 += TAU * (f * 2.0 * (1.0 + (double)det * 0.6)) / (double)sr;
            v->p3 += TAU * (f * 3.0 * (1.0 - (double)det * 0.5)) / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            if (v->p3 > TAU) v->p3 -= TAU;
            float shim = sinf((float)v->p1) * 0.56f + sinf((float)v->p2) * 0.28f +
                         sinf((float)v->p3) * (0.14f + 0.08f * lfo_s);
            w = shim * v->env * 0.36f;
        } else if (t->pad_engine == PAD_JAZZ_ORGAN) {
            /* Hammond B3 additive drawbars + rotary Leslie shimmer */
            double f_les = f * (1.0 + 0.0028 * (double)trem);
            v->p1 += TAU * (f_les * 0.5) / (double)sr; /* 16' */
            v->p2 += TAU * f_les / (double)sr;         /* 8' */
            v->p3 += TAU * (f_les * 1.5) / (double)sr; /* 5-1/3' */
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            if (v->p3 > TAU) v->p3 -= TAU;
            float draw = sinf((float)v->p1) * 0.32f + sinf((float)v->p2) * 0.44f +
                         sinf((float)v->p3) * 0.20f + sinf((float)(v->p2 * 2.0)) * 0.14f;
            w = tanhf(draw * 1.25f) * v->env * 0.30f * (0.86f + 0.14f * trem);
        } else if (t->pad_engine == PAD_TAPE_GRANULAR) {
            /* Warbling cassette-tape flutter + subtle ring-mod cloud */
            double wob = 1.0 + 0.0075 * (double)lfo_s + 0.0025 * (double)trem;
            v->p1 += TAU * (f * wob) / (double)sr;
            v->p2 += TAU * (f * wob * (1.0 + (double)det)) / (double)sr;
            v->p3 += TAU * (f * 0.5 * wob) / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            if (v->p3 > TAU) v->p3 -= TAU;
            float ring = sinf((float)v->p1) * (0.72f + 0.28f * sinf((float)v->p3));
            float tri = 1.0f - fabsf((float)(v->p2 / TAU) * 4.0f - 2.0f);
            w = (ring * 0.62f + tri * 0.38f) * v->env * 0.36f;
        } else {
            v->p1 += TAU * f / (double)sr;
            v->p2 += TAU * (f * (1.0 + (double)det)) / (double)sr;
            v->p3 += TAU * (f * (1.0 - 0.93 * (double)det)) / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            if (v->p3 > TAU) v->p3 -= TAU;
            float saw = (float)(v->p2 / TAU) * 2.0f - 1.0f;
            float tri = 1.0f - fabsf((float)(v->p3 / TAU) * 4.0f - 2.0f);
            w = (sinf((float)v->p1) * 0.44f + saw * 0.34f + tri * 0.22f) * v->env * 0.36f;
        }

        float pan = (t->pad_engine == PAD_JAZZ_ORGAN) ? clampf(v->pan + trem * 0.30f, -0.9f, 0.9f) : v->pan;
        pd_l += w * cosf((pan + 1.0f) * 0.25f * PI_F);
        pd_r += w * sinf((pan + 1.0f) * 0.25f * PI_F);
    }
    float pad_q = (t->pad_engine == PAD_UMBRAL_DRONE) ? 1.85f : 1.20f;
    float pad_cut = t->pad_bright * 1.50f * pad_open * (0.74f + 0.30f * lfo_s);
    svf_tick(&d->pad_filt_l, pd_l, pad_cut, pad_q, sr_f, &pd_l, NULL, NULL);
    svf_tick(&d->pad_filt_r, pd_r, pad_cut * 1.05f, pad_q, sr_f, &pd_r, NULL, NULL);

    /* 4. Multi-Engine Keys (Rhodes, Jazz Piano, Sonar Bells, Acid Pluck, Ambient Guitar) */
    float ky_l = 0.0f, ky_r = 0.0f;
    float kdec_rate = nz(t->keys_decay, 1.45f);
    for (int i = 0; i < 4; i++) {
        ToneVoice *v = &d->keys[i];
        if (!v->active) continue;
        float age_s = (float)v->age / sr_f;
        float att = age_s < 0.003f ? age_s / 0.003f : 1.0f;
        float decay = expf(-age_s * kdec_rate);
        float s = 0.0f;

        if (t->keys_engine == KEYS_JAZZ_PIANO) {
            /* Crisp percussive multi-harmonic acoustic jazz piano */
            v->p1 += TAU * (double)v->freq / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            float hammer = expf(-age_s * 16.0f);
            float body = sinf((float)v->p1) * 0.52f + sinf((float)(v->p1 * 2.0)) * (0.28f + 0.22f * hammer) +
                         sinf((float)(v->p1 * 3.0)) * (0.14f + 0.18f * hammer) +
                         sinf((float)(v->p1 * 4.0)) * 0.12f * hammer;
            s = body * att * decay * v->vel * 0.44f;
        } else if (t->keys_engine == KEYS_SONAR_BELLS) {
            /* Cold inharmonic submarine / cathedral dark bells */
            v->p1 += TAU * (double)v->freq / (double)sr;
            v->p2 += TAU * (double)v->freq * 2.414 / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            float mod = expf(-age_s * 2.4f);
            float bell = sinf((float)v->p1 + sinf((float)v->p2) * mod * 1.15f);
            s = bell * att * decay * v->vel * 0.46f;
        } else if (t->keys_engine == KEYS_ACID_PLUCK) {
            /* Resonant squelchy filter-envelope experimental acid pluck */
            v->p1 += TAU * (double)v->freq / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            float saw = (float)(v->p1 / TAU) * 2.0f - 1.0f;
            float sq = sinf((float)v->p1) >= 0.0f ? 0.5f : -0.5f;
            float fcut = 280.0f + 2600.0f * expf(-age_s * 18.0f);
            float lp = 0.0f;
            svf_tick(&v->filt, saw * 0.65f + sq * 0.35f, fcut, 3.2f, sr_f, &lp, NULL, NULL);
            s = tanhf(lp * 1.35f) * att * decay * v->vel * 0.46f;
        } else if (t->keys_engine == KEYS_AMBIENT_GUITAR) {
            /* Warm plucked harmonic electric guitar washed in shimmer */
            v->p1 += TAU * (double)v->freq / (double)sr;
            v->p2 += TAU * (double)v->freq * 1.0035 / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            float bright = expf(-age_s * 6.5f);
            float str = (sinf((float)v->p1) * 0.55f + sinf((float)(v->p2 * 2.0)) * 0.25f * (0.4f + 0.6f * bright) +
                         sinf((float)(v->p1 * 3.0)) * 0.18f * bright);
            s = str * att * decay * v->vel * 0.45f;
        } else {
            /* Classic Suitcase Rhodes */
            float tine_env = expf(-age_s * 9.5f);
            v->p1 += TAU * (double)v->freq / (double)sr;
            v->p2 += TAU * (double)v->freq * 4.0 / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            float fm = sinf((float)v->p1 + sinf((float)v->p2) * tine_env * 0.65f);
            float body = fm + sinf((float)(v->p1 * 2.0)) * 0.28f * decay;
            s = body * att * decay * v->vel * 0.42f;
        }

        float pan = clampf(v->pan + trem * 0.18f, -0.88f, 0.88f);
        ky_l += s * cosf((pan + 1.0f) * 0.25f * PI_F);
        ky_r += s * sinf((pan + 1.0f) * 0.25f * PI_F);
        v->age++;
        if (decay < 0.0015f) v->active = false;
    }

    /* 5. Multi-Engine Lead / Solo Voice (Chime, Muted Jazz Horn, Umbral Whisper, Glitch FM) */
    float ld_l = 0.0f, ld_r = 0.0f;
    if (d->lead.active) {
        ToneVoice *v = &d->lead;
        float age_s = (float)v->age / sr_f;
        float dec = expf(-age_s * nz(t->lead_decay, 2.2f));
        float s = 0.0f;

        if (t->lead_engine == LEAD_JAZZ_HORN) {
            /* Expressive muted jazz trumpet / vibraphone solo voice with vibrato */
            float att = age_s < 0.018f ? age_s / 0.018f : 1.0f;
            float vib = 1.0f + 0.0045f * sinf(age_s * 32.0f) * clampf(age_s * 4.0f, 0.0f, 1.0f);
            v->p1 += TAU * (double)(v->freq * vib) / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            float raw = sinf((float)v->p1) * 0.45f + sinf((float)(v->p1 * 2.0)) * 0.30f +
                        sinf((float)(v->p1 * 3.0)) * 0.22f + sinf((float)(v->p1 * 5.0)) * 0.10f;
            float bp = 0.0f, lp = 0.0f;
            svf_tick(&v->filt, raw, 1450.0f + 600.0f * att, 1.4f, sr_f, &lp, &bp, NULL);
            s = (lp * 0.72f + bp * 0.48f) * att * dec * v->vel * 0.56f;
        } else if (t->lead_engine == LEAD_UMBRAL_WHISPER) {
            /* Haunting slow-swell bowed glass / dark ghost choir */
            float att = age_s < 0.22f ? age_s / 0.22f : 1.0f;
            v->p1 += TAU * (double)v->freq / (double)sr;
            v->p2 += TAU * (double)v->freq * 1.498 / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            float glass = sinf((float)v->p1) * 0.72f + sinf((float)v->p2) * 0.28f;
            float lp = 0.0f;
            svf_tick(&v->filt, glass, 680.0f + 320.0f * att, 1.6f, sr_f, &lp, NULL, NULL);
            s = lp * att * dec * v->vel * 0.54f;
        } else if (t->lead_engine == LEAD_GLITCH_FM) {
            /* Sharp experimental FM micro-bleep */
            float att = age_s < 0.002f ? age_s / 0.002f : 1.0f;
            v->p1 += TAU * (double)v->freq / (double)sr;
            v->p2 += TAU * (double)v->freq * 3.414 / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            s = sinf((float)v->p1 + sinf((float)v->p2) * expf(-age_s * 14.0f) * 1.35f) * att * dec * v->vel * 0.50f;
        } else {
            float att = age_s < 0.006f ? age_s / 0.006f : 1.0f;
            v->p1 += TAU * (double)v->freq / (double)sr;
            v->p2 += TAU * (double)v->freq * 3.0 / (double)sr;
            if (v->p1 > TAU) v->p1 -= TAU;
            if (v->p2 > TAU) v->p2 -= TAU;
            s = sinf((float)v->p1 + sinf((float)v->p2) * expf(-age_s * 8.0f) * 0.55f) * att * dec * v->vel * 0.48f;
        }

        ld_l = s * cosf((v->pan + 1.0f) * 0.25f * PI_F);
        ld_r = s * sinf((v->pan + 1.0f) * 0.25f * PI_F);
        v->age++;
        if (dec < 0.001f) v->active = false;
    }

    /* 6. World Texture (Rain CRT, Tape Hum, Radio Drift, Umbral Subterranean Wind) */
    float wn_l = rng_unit(&d->rng);
    float wn_r = rng_unit(&d->rng);
    float pink_l = (onepole_lp(&d->pink_l[0], wn_l, 0.04f) + onepole_lp(&d->pink_l[1], wn_l, 0.14f) +
                    onepole_lp(&d->pink_l[2], wn_l, 0.32f)) * 0.33f;
    float pink_r = (onepole_lp(&d->pink_r[0], wn_r, 0.04f) + onepole_lp(&d->pink_r[1], wn_r, 0.14f) +
                    onepole_lp(&d->pink_r[2], wn_r, 0.32f)) * 0.33f;
    float tx_l = 0.0f, tx_r = 0.0f;
    if (t->tex_style == TEX_UMBRAL_WIND) {
        /* Dark resonant hollow cavern wind */
        float bp_l = 0.0f, bp_r = 0.0f;
        float wcut = 160.0f + 95.0f * sinf((float)d->lfo_tex);
        svf_tick(&d->wind_filt_l, pink_l, wcut, 2.8f, sr_f, NULL, &bp_l, NULL);
        svf_tick(&d->wind_filt_r, pink_r, wcut * 1.12f, 2.8f, sr_f, NULL, &bp_r, NULL);
        float wl = 0.026f * nz(t->tex_gain, 1.0f);
        tx_l = bp_l * wl;
        tx_r = bp_r * wl;
    } else {
        float tex_lvl = (t->tex_style == TEX_RAIN_CRT ? 0.018f : t->tex_style == TEX_TAPE_HUM ? 0.012f : 0.008f) *
                        nz(t->tex_gain, 1.0f) * (0.75f + 0.25f * sinf((float)d->lfo_tex));
        tx_l = pink_l * tex_lvl;
        tx_r = pink_r * tex_lvl;
    }

    /* Combine dry deck output + apply DJ sub-bass swap HPF during crossfades */
    float out_l = dr_l + bass_mono + bass_side + pd_l + ky_l + ld_l * 0.72f + tx_l;
    float out_r = dr_r + bass_mono - bass_side + pd_r + ky_r + ld_r * 0.72f + tx_r;

    if (sub_cut_coeff > 0.0001f) {
        out_l -= onepole_lp(&d->sub_hpf_l, out_l, sub_cut_coeff);
        out_r -= onepole_lp(&d->sub_hpf_r, out_r, sub_cut_coeff);
    }

    float rsc = nz(t->rev_scale, 1.0f);
    float dsc = nz(t->del_scale, 1.0f);
    *dry_l = out_l;
    *dry_r = out_r;
    *del_l = (ky_l * 0.26f + ld_l * 0.52f + dr_rev * 0.14f) * dsc;
    *del_r = (ky_r * 0.26f + ld_r * 0.52f + dr_rev * 0.14f) * dsc;
    *rev_l = (pd_l * 0.52f + ky_l * 0.38f + ld_l * 0.54f + dr_rev * 0.26f + tx_l * 0.8f) * rsc;
    *rev_r = (pd_r * 0.52f + ky_r * 0.38f + ld_r * 0.54f + dr_rev * 0.26f + tx_r * 0.8f) * rsc;
}

/* --- Shuffle bag & contextual track selection -------------------------------- */

static void refill_bag(RadioEngine *r)
{
    for (int i = 0; i < RADIO_TRACK_COUNT; i++) r->bag[i] = i;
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
    if (r->history_count < RADIO_HISTORY_LEN) r->history_count++;
}

static int pick_next_track(RadioEngine *r, bool prefer_context)
{
    int current = r->decks[r->cur_deck].track_id;
    unsigned ctx_bit = CTX_BIT(r->ctx);
    int best_id = -1;
    float best_score = -1e9f;

    for (int i = 0; i < RADIO_TRACK_COUNT; i++) {
        int id = r->bag[(r->bag_pos + i) % RADIO_TRACK_COUNT];
        if (id == current) continue;
        float score = (float)(rng_next(&r->rng) % 1000u) * 0.001f;
        if (in_recent_history(r, id, 5)) score -= 3.2f;
        else if (in_recent_history(r, id, 8)) score -= 1.4f;

        const TrackSpec *t = &tracks[id];
        /* Encourage stylistic contrast from the outgoing track */
        if (t->kit != tracks[current].kit) score += 0.35f;
        if (t->pad_engine != tracks[current].pad_engine) score += 0.35f;

        if (prefer_context && r->mode == RADIO_MODE_ADAPTIVE) {
            if ((t->info.ctx_mask & ctx_bit) != 0u) score += 2.2f;
        } else if (r->mode == RADIO_MODE_FOCUS) {
            if (t->info.energy <= 0.56f && t->info.bpm <= 170) score += 1.8f;
        } else if (r->mode == RADIO_MODE_AMBIENT) {
            if (t->info.energy <= 0.48f) score += 2.0f;
        } else if (r->mode == RADIO_MODE_JUNGLE) {
            if (t->info.energy >= 0.52f && t->info.bpm >= 158) score += 1.8f;
        }

        if (score > best_score) {
            best_score = score;
            best_id = id;
        }
    }

    r->bag_pos++;
    if (r->bag_pos >= RADIO_TRACK_COUNT) refill_bag(r);
    return best_id >= 0 ? best_id : (current + 1) % RADIO_TRACK_COUNT;
}

static void start_transition(RadioEngine *r, int next_track, float fade_sec)
{
    if (next_track < 0 || next_track >= RADIO_TRACK_COUNT) return;
    int other = 1 - r->cur_deck;
    int start_bar = (fade_sec < 4.0f && r->mode != RADIO_MODE_AMBIENT) ? tracks[next_track].intro_bars : 0;
    deck_start(&r->decks[other], next_track, r->sample_rate, rng_next(&r->rng), start_bar);
    r->transitioning = true;
    r->xfade = 0.0f;
    r->xfade_dur = fade_sec > 0.5f ? fade_sec : 0.5f;
    r->change_serial++;
    r->tracks_played++;
    r->switch_cooldown = 18.0f;
    record_history(r, next_track);
}

/* --- Public API -------------------------------------------------------------- */

RadioEngine *radio_create(int sample_rate, uint32_t seed)
{
    RadioEngine *r = calloc(1, sizeof *r);
    if (r == NULL) return NULL;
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
    r->sm_pad_open = 1.0f;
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
    if (r == NULL || (int)mode < 0 || (int)mode >= RADIO_MODE_COUNT) return;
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

    if (r->switch_cooldown > 0.0f) {
        r->switch_cooldown -= block_sec;
        if (r->switch_cooldown < 0.0f) r->switch_cooldown = 0.0f;
    }
    if (r->pending_ctx != r->ctx) {
        r->ctx_hold_sec += block_sec;
        float needed = (r->pending_ctx == RADIO_CTX_BOOT || r->pending_ctx == RADIO_CTX_VICTORY) ? 0.4f : 1.6f;
        if (r->ctx_hold_sec >= needed) {
            r->ctx = r->pending_ctx;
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

    if (!r->transitioning) {
        const Deck *ad = &r->decks[r->cur_deck];
        const TrackSpec *t = &tracks[ad->track_id];
        if (ad->bar >= t->info.bars_total - 8 && (ad->bar % 4 == 0) && ad->step == 0) {
            int next = pick_next_track(r, true);
            float bar_sec = 60.0f / (float)t->info.bpm * 4.0f;
            float fade_s = clampf(bar_sec * 6.0f, 4.5f, 12.0f);
            start_transition(r, next, fade_s);
        }
    }

    int main_id = radio_current_track(r);
    float beat_sec = 60.0f / (float)tracks[main_id].info.bpm;
    int tap_l = (int)(beat_sec * 0.75f * sr_f);
    int tap_r = (int)(beat_sec * 1.00f * sr_f);
    if (tap_l < 64) tap_l = 64;
    if (tap_r < 64) tap_r = 64;
    if (tap_l >= DELAY_MAX - 8) tap_l = DELAY_MAX - 8;
    if (tap_r >= DELAY_MAX - 8) tap_r = DELAY_MAX - 8;

    float goal_e = target_energy(r);
    float goal_pad = 0.80f + 0.45f * goal_e;
    if (r->mode == RADIO_MODE_FOCUS) goal_pad = 0.88f;
    else if (r->mode == RADIO_MODE_AMBIENT) goal_pad = 1.08f;

    float sub_hpf_coeff = 2.0f * PI_F * 135.0f / sr_f;
    float dc_coeff = 2.0f * PI_F * 24.0f / sr_f;
    float air_coeff = clampf(2.0f * PI_F * 12800.0f / sr_f, 0.1f, 0.92f);

    for (int i = 0; i < frames; i++) {
        r->sm_pad_open += (goal_pad - r->sm_pad_open) * (1.2f / sr_f);
        r->sm_drum_gain += (goal_e - r->sm_drum_gain) * (0.9f / sr_f);

        float g_out = 1.0f, g_in = 0.0f;
        float hpf_out = 0.0f, hpf_in = 0.0f;

        if (r->transitioning) {
            r->xfade += 1.0f / (r->xfade_dur * sr_f);
            if (r->xfade >= 1.0f) {
                r->xfade = 1.0f;
                r->decks[r->cur_deck].active = false;
                r->cur_deck = 1 - r->cur_deck;
                r->transitioning = false;
                r->transitions_done++;
            } else {
                g_out = cosf(r->xfade * 0.5f * PI_F);
                g_in = sinf(r->xfade * 0.5f * PI_F);
                if (r->xfade < 0.5f) hpf_in = sub_hpf_coeff;
                else hpf_out = sub_hpf_coeff;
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

        float dl_out_l, dl_out_r, rv_out_l, rv_out_r;
        delay_process(&r->delay, del_in_l, del_in_r, tap_l, tap_r, &dl_out_l, &dl_out_r);
        reverb_process(&r->reverb, rev_in_l + dl_out_l * 0.25f, rev_in_r + dl_out_r * 0.25f,
                       &rv_out_l, &rv_out_r);

        float wet_scale = (r->mode == RADIO_MODE_AMBIENT) ? 0.56f : 0.42f;
        float ml = dry_l + dl_out_l * 0.30f + rv_out_l * wet_scale;
        float mr = dry_r + dl_out_r * 0.30f + rv_out_r * wet_scale;

        ml -= onepole_lp(&r->dc_l, ml, dc_coeff);
        mr -= onepole_lp(&r->dc_r, mr, dc_coeff);
        ml = onepole_lp(&r->air_l, ml, air_coeff);
        mr = onepole_lp(&r->air_r, mr, air_coeff);

        ml = tanhf(ml * 1.18f) * 0.68f;
        mr = tanhf(mr * 1.18f) * 0.68f;

        float pk = fmaxf(fabsf(ml), fabsf(mr));
        const float ceiling = 0.78f;
        float need = pk > ceiling ? (ceiling / pk) : 1.0f;
        if (need < r->lim_gain) {
            r->lim_gain += (need - r->lim_gain) * 0.35f;
        } else {
            r->lim_gain += (1.0f - r->lim_gain) * (18.0f / sr_f);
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
