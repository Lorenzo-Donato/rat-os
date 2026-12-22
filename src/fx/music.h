#ifndef RATOS_MUSIC_H
#define RATOS_MUSIC_H

#include <stdbool.h>
#include <stdint.h>

#include "core/radio.h"
#include "raylib.h"

/* Real-time streaming stereo soundtrack backed by the RAT-FM RadioEngine.
 * Feeds Raylib's AudioStream in small fixed chunks with zero runtime heap
 * allocations and surfaces track-change events for the on-screen toast. */

#define MUSIC_STREAM_FRAMES 2048

typedef struct {
    bool ready;
    bool playing;
    AudioStream stream;
    RadioEngine *radio;
    float gain;              /* smoothed master music volume */
    uint32_t seen_serial;    /* last track change announced to the UI */
    int16_t chunk[MUSIC_STREAM_FRAMES * RADIO_CHANNELS];
} Soundtrack;

/* Call after the audio device is open (beeper_init). Without a device,
 * radio still initializes in silent mode so queries remain valid. */
void soundtrack_init(Soundtrack *s);
void soundtrack_free(Soundtrack *s);

/* Updates context, listening mode, intensity and volume, and feeds audio
 * chunks when the stream requests them. enabled = false fades smoothly to
 * silence without losing radio continuity. */
void soundtrack_update(Soundtrack *s, bool enabled, RadioContext ctx, RadioMode mode,
                       int intensity, float volume, float dt);

/* Manual transport controls (next/prev track with DJ crossfade). */
void soundtrack_next(Soundtrack *s);
void soundtrack_prev(Soundtrack *s);

/* Returns true once whenever a new track begins playing, filling out with
 * the formatted display line for the toast (e.g. "♪ Phosphor Midnight · 164 BPM · Cm9"). */
bool soundtrack_poll_toast(Soundtrack *s, char *out, size_t size);

/* Formats the currently playing track line without consuming a toast event. */
void soundtrack_now_playing(const Soundtrack *s, char *out, size_t size);

#endif
