#ifndef RATOS_MUSIC_H
#define RATOS_MUSIC_H

#include <stdbool.h>
#include <stdint.h>

#include "core/radio.h"
#include "raylib.h"

/* Real-time streaming stereo soundtrack backed by the RAT-FM RadioEngine.
 * Renders directly inside Raylib/miniaudio's dedicated real-time audio
 * callback thread so window switches, Alt-Tab, compositor stalls or heavy
 * frames never cause audio dropouts or buffer underruns. */

#define MUSIC_STREAM_FRAMES 4096

typedef struct {
    bool ready;
    bool playing;
    AudioStream stream;
    RadioEngine *radio;
    float gain;              /* smoothed master music volume (audio thread) */
    uint32_t seen_serial;    /* last track change announced to the UI */
    /* Lock-free handoff between UI thread and miniaudio callback thread. */
    int want_mode;
    int want_ctx;
    int want_intensity;
    int want_gain_q15;       /* 0..32768 target gain */
    int next_req;
    int prev_req;
    int next_ack;
    int prev_ack;
    int want_track;
    int play_req;
    int play_ack;
    int pub_track;
    uint32_t pub_serial;
} Soundtrack;

/* Call after the audio device is open (beeper_init). Without a device,
 * radio still initializes in silent mode so queries remain valid. */
void soundtrack_init(Soundtrack *s);
void soundtrack_free(Soundtrack *s);

/* Updates context, listening mode, intensity and volume. enabled = false
 * fades smoothly to silence without losing radio continuity. */
void soundtrack_update(Soundtrack *s, bool enabled, RadioContext ctx, RadioMode mode,
                       int intensity, float volume, float dt);

/* Manual transport controls (next/prev/select track with DJ crossfade). */
void soundtrack_next(Soundtrack *s);
void soundtrack_prev(Soundtrack *s);
void soundtrack_play_track(Soundtrack *s, int track_id);

/* Returns true once whenever a new track begins playing, filling out with
 * the formatted display line for the toast (e.g. "♪ Phosphor Midnight · 164 BPM · Cm9"). */
bool soundtrack_poll_toast(Soundtrack *s, char *out, size_t size);

/* Formats the currently playing track line without consuming a toast event. */
void soundtrack_now_playing(const Soundtrack *s, char *out, size_t size);

#endif
