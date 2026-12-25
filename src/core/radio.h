#ifndef RATOS_RADIO_H
#define RATOS_RADIO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "core/i18n.h"

/* RAT-FM: RatOS's evolutionary stereo Drum & Bass / Atmospheric Jungle
 * radio engine. Runs headless in pure C17 at 44.1 kHz stereo with zero
 * external audio files, zero per-frame allocations, and deterministic
 * seeds. Drives both real-time Raylib streaming and offline OST export. */

#define RADIO_RATE 44100
#define RADIO_CHANNELS 2
#define RADIO_TRACK_COUNT 10
#define RADIO_HISTORY_LEN 6

typedef enum {
    RADIO_MODE_ADAPTIVE = 0, /* context-aware track weighting and energy */
    RADIO_MODE_FOCUS,        /* steady liquid groove, low-fatigue highs */
    RADIO_MODE_AMBIENT,      /* lush pads, Rhodes and space, soft drums */
    RADIO_MODE_JUNGLE,       /* continuous rolling breaks across all screens */
    RADIO_MODE_COUNT
} RadioMode;

typedef enum {
    RADIO_CTX_BOOT = 0,
    RADIO_CTX_TITLE,
    RADIO_CTX_DESK,
    RADIO_CTX_STUDIO,
    RADIO_CTX_STORY,
    RADIO_CTX_ARENA_PREP,
    RADIO_CTX_ARENA,
    RADIO_CTX_BATTLE,
    RADIO_CTX_CRITICAL,
    RADIO_CTX_VICTORY,
    RADIO_CTX_DEFEAT,
    RADIO_CTX_COUNT
} RadioContext;

typedef enum {
    RADIO_PHASE_IMMERSION = 0,
    RADIO_PHASE_ASCENT,
    RADIO_PHASE_TRANCE,
    RADIO_PHASE_REST,
    RADIO_PHASE_RETURN,
    RADIO_PHASE_DISSOLUTION,
    RADIO_PHASE_COUNT
} RadioPhase;

typedef struct {
    int id;
    const char *title;
    const char *subtitle[LANG_COUNT];
    const char *key_name;
    int bpm;
    int bars_total;      /* full arrangement length before next track */
    unsigned ctx_mask;   /* preferred RadioContext bitmask */
    float energy;        /* 0.25 (ambient) .. 0.95 (driving jungle) */
} RadioTrackInfo;

/* Opaque-sized engine state: allocated once (heap or static), never in
 * audio callbacks. Defined in radio.c; use radio_create/radio_destroy or
 * embed via radio_sizeof(). */
typedef struct RadioEngine RadioEngine;

/* Metadata for track 0..RADIO_TRACK_COUNT-1. */
const RadioTrackInfo *radio_track_info(int track_id);
const char *radio_mode_name(RadioMode mode, Lang lang);
const char *radio_phase_name(RadioPhase phase);

/* Lifecycle. */
/* Offline export from the very first sample, without a live crossfade. */
void radio_reset_track(RadioEngine *r, uint32_t seed, int track);
RadioEngine *radio_create(int sample_rate, uint32_t seed);
void radio_destroy(RadioEngine *r);
void radio_reset(RadioEngine *r, uint32_t seed);

/* Controls (safe to call from main thread between render calls). */
void radio_set_mode(RadioEngine *r, RadioMode mode);
RadioMode radio_get_mode(const RadioEngine *r);
void radio_set_context(RadioEngine *r, RadioContext ctx);
RadioContext radio_get_context(const RadioEngine *r);
/* Intensity scale 0..2: 0 = reduced, 1 = normal, 2 = vivid. */
void radio_set_intensity(RadioEngine *r, int intensity);
int radio_get_intensity(const RadioEngine *r);

/* Track transport: smoothly crossfades (DJ-style with sub-bass swap). */
void radio_next_track(RadioEngine *r);
void radio_prev_track(RadioEngine *r);
void radio_play_track(RadioEngine *r, int track_id, bool fast_fade);

/* Query current state (for UI toast, status bar, telemetry and tests). */
int radio_current_track(const RadioEngine *r);
RadioPhase radio_current_phase(const RadioEngine *r);
int radio_current_bar(const RadioEngine *r);
bool radio_is_transitioning(const RadioEngine *r);
uint32_t radio_change_serial(const RadioEngine *r);
int radio_tracks_played(const RadioEngine *r);
int radio_transitions_done(const RadioEngine *r);

/* Renders `frames` interleaved stereo 16-bit PCM frames (frames * 2 int16s).
 * Output is master-limited below -1 dBTP and targeted near -16 LUFS. */
void radio_render(RadioEngine *r, int16_t *out_stereo, int frames);

/* Renders into floating-point stereo buffers (-1..1) for analysis/testing. */
void radio_render_float(RadioEngine *r, float *out_stereo, int frames);

#endif
