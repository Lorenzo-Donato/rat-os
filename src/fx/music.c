#include "fx/music.h"

#include <stdio.h>
#include <string.h>

#define MUSIC_SEED 0x52415437u /* "RAT7" */
#define MUSIC_HEADROOM 0.72f   /* leaves comfortable room for UI beeps */

void soundtrack_init(Soundtrack *s)
{
    memset(s, 0, sizeof *s);
    s->radio = radio_create(RADIO_RATE, MUSIC_SEED);
    if (s->radio == NULL) {
        return;
    }
    s->seen_serial = 0; /* ensures the opening track announces itself */
    if (!IsAudioDeviceReady()) {
        return;
    }
    SetAudioStreamBufferSizeDefault(MUSIC_STREAM_FRAMES);
    s->stream = LoadAudioStream(RADIO_RATE, 16, RADIO_CHANNELS);
    if (!IsAudioStreamValid(s->stream)) {
        return;
    }
    SetAudioStreamVolume(s->stream, 0.0f);
    PlayAudioStream(s->stream);
    s->ready = true;
    s->playing = true;
}

void soundtrack_free(Soundtrack *s)
{
    if (s->ready) {
        StopAudioStream(s->stream);
        UnloadAudioStream(s->stream);
        s->ready = false;
        s->playing = false;
    }
    radio_destroy(s->radio);
    s->radio = NULL;
}

void soundtrack_update(Soundtrack *s, bool enabled, RadioContext ctx, RadioMode mode,
                       int intensity, float volume, float dt)
{
    if (s->radio == NULL) {
        return;
    }
    radio_set_mode(s->radio, mode);
    radio_set_intensity(s->radio, intensity);
    radio_set_context(s->radio, ctx);

    float target = enabled ? volume * MUSIC_HEADROOM : 0.0f;
    float step = dt > 0.0f ? dt * 2.5f : 0.05f;
    if (step > 1.0f) step = 1.0f;
    s->gain += (target - s->gain) * step;
    if (s->gain < 0.0005f && !enabled) {
        s->gain = 0.0f;
    }

    if (!s->ready) {
        return;
    }
    SetAudioStreamVolume(s->stream, s->gain);
    if (!enabled && s->gain <= 0.0f) {
        if (s->playing) {
            PauseAudioStream(s->stream);
            s->playing = false;
        }
        return;
    }
    if (!s->playing) {
        ResumeAudioStream(s->stream);
        s->playing = true;
    }
    /* Feed at most 2 buffers per frame to avoid blocking the main loop. */
    for (int refills = 0; refills < 2 && IsAudioStreamProcessed(s->stream); refills++) {
        radio_render(s->radio, s->chunk, MUSIC_STREAM_FRAMES);
        UpdateAudioStream(s->stream, s->chunk, MUSIC_STREAM_FRAMES);
    }
}

void soundtrack_next(Soundtrack *s)
{
    if (s != NULL && s->radio != NULL) {
        radio_next_track(s->radio);
    }
}

void soundtrack_prev(Soundtrack *s)
{
    if (s != NULL && s->radio != NULL) {
        radio_prev_track(s->radio);
    }
}

void soundtrack_now_playing(const Soundtrack *s, char *out, size_t size)
{
    if (s == NULL || s->radio == NULL || out == NULL || size == 0) {
        if (out != NULL && size > 0) out[0] = 0;
        return;
    }
    const RadioTrackInfo *info = radio_track_info(radio_current_track(s->radio));
    snprintf(out, size, "\xe2\x99\xaa %s \xc2\xb7 %d BPM \xc2\xb7 %s",
             info->title, info->bpm, info->key_name);
}

bool soundtrack_poll_toast(Soundtrack *s, char *out, size_t size)
{
    if (s == NULL || s->radio == NULL) {
        return false;
    }
    uint32_t serial = radio_change_serial(s->radio);
    if (serial == s->seen_serial) {
        return false;
    }
    s->seen_serial = serial;
    soundtrack_now_playing(s, out, size);
    return true;
}
