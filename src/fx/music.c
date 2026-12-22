#include "fx/music.h"

#include <stdio.h>
#include <string.h>

#ifdef _MSC_VER
#include <intrin.h>
static inline int atomic_get_i(const int *p)
{
    return (int)_InterlockedOr((volatile long *)p, 0);
}
static inline void atomic_set_i(int *p, int v)
{
    _InterlockedExchange((volatile long *)p, (long)v);
}
static inline void atomic_inc_i(int *p)
{
    _InterlockedIncrement((volatile long *)p);
}
static inline uint32_t atomic_get_u(const uint32_t *p)
{
    return (uint32_t)_InterlockedOr((volatile long *)p, 0);
}
static inline void atomic_set_u(uint32_t *p, uint32_t v)
{
    _InterlockedExchange((volatile long *)p, (long)v);
}
#else
static inline int atomic_get_i(const int *p)
{
    return __atomic_load_n(p, __ATOMIC_ACQUIRE);
}
static inline void atomic_set_i(int *p, int v)
{
    __atomic_store_n(p, v, __ATOMIC_RELEASE);
}
static inline void atomic_inc_i(int *p)
{
    __atomic_fetch_add(p, 1, __ATOMIC_ACQ_REL);
}
static inline uint32_t atomic_get_u(const uint32_t *p)
{
    return __atomic_load_n(p, __ATOMIC_ACQUIRE);
}
static inline void atomic_set_u(uint32_t *p, uint32_t v)
{
    __atomic_store_n(p, v, __ATOMIC_RELEASE);
}
#endif

#define MUSIC_SEED 0x52415437u /* "RAT7" */
#define MUSIC_HEADROOM 0.72f   /* leaves comfortable room for UI beeps */

/* Raylib's AudioCallback has no user-data pointer, so the single live
 * soundtrack instance is published here while the stream callback is bound. */
static Soundtrack *active_soundtrack;

static void music_audio_callback(void *buffer_data, unsigned int frames)
{
    int16_t *out = (int16_t *)buffer_data;
    Soundtrack *s = active_soundtrack;
    if (s == NULL || s->radio == NULL || frames == 0) {
        memset(out, 0, (size_t)frames * RADIO_CHANNELS * sizeof(int16_t));
        return;
    }

    radio_set_mode(s->radio, (RadioMode)atomic_get_i(&s->want_mode));
    radio_set_context(s->radio, (RadioContext)atomic_get_i(&s->want_ctx));
    radio_set_intensity(s->radio, atomic_get_i(&s->want_intensity));

    int nr = atomic_get_i(&s->next_req);
    if (nr != s->next_ack) {
        s->next_ack = nr;
        radio_next_track(s->radio);
    }
    int pr = atomic_get_i(&s->prev_req);
    if (pr != s->prev_ack) {
        s->prev_ack = pr;
        radio_prev_track(s->radio);
    }
    int tr = atomic_get_i(&s->play_req);
    if (tr != s->play_ack) {
        s->play_ack = tr;
        int tid = atomic_get_i(&s->want_track);
        if (tid >= 0 && tid < RADIO_TRACK_COUNT) {
            radio_play_track(s->radio, tid, true);
        }
    }

    float target_gain = (float)atomic_get_i(&s->want_gain_q15) / 32768.0f;
    if (target_gain < 0.0f) target_gain = 0.0f;
    if (target_gain > 1.0f) target_gain = 1.0f;

    /* Even when muted, keep silence clean without pausing the hardware
     * stream so switching focus or unmuting never pops or drops frames. */
    if (target_gain <= 0.0001f && s->gain <= 0.0001f) {
        s->gain = 0.0f;
        memset(out, 0, (size_t)frames * RADIO_CHANNELS * sizeof(int16_t));
        atomic_set_i(&s->pub_track, radio_current_track(s->radio));
        atomic_set_u(&s->pub_serial, radio_change_serial(s->radio));
        return;
    }

    radio_render(s->radio, out, (int)frames);

    /* Per-sample smooth gain ramp (~120 ms time constant) avoids zipper
     * noise and keeps stream volume completely independent of frame rate. */
    float g = s->gain;
    const float alpha = 1.0f / (0.12f * (float)RADIO_RATE);
    for (unsigned int i = 0; i < frames; i++) {
        g += (target_gain - g) * alpha;
        float l = (float)out[i * 2] * g;
        float r = (float)out[i * 2 + 1] * g;
        if (l > 32767.0f) l = 32767.0f;
        if (l < -32768.0f) l = -32768.0f;
        if (r > 32767.0f) r = 32767.0f;
        if (r < -32768.0f) r = -32768.0f;
        out[i * 2] = (int16_t)l;
        out[i * 2 + 1] = (int16_t)r;
    }
    if (g < 0.0001f && target_gain <= 0.0001f) {
        g = 0.0f;
    }
    s->gain = g;

    atomic_set_i(&s->pub_track, radio_current_track(s->radio));
    atomic_set_u(&s->pub_serial, radio_change_serial(s->radio));
}

void soundtrack_init(Soundtrack *s)
{
    memset(s, 0, sizeof *s);
    s->radio = radio_create(RADIO_RATE, MUSIC_SEED);
    if (s->radio == NULL) {
        return;
    }
    s->seen_serial = 0; /* ensures the opening track announces itself */
    s->want_mode = (int)RADIO_MODE_ADAPTIVE;
    s->want_ctx = (int)RADIO_CTX_BOOT;
    s->want_intensity = 1;
    s->want_gain_q15 = 0;
    s->pub_track = radio_current_track(s->radio);
    s->pub_serial = radio_change_serial(s->radio);
    if (!IsAudioDeviceReady()) {
        return;
    }
    SetAudioStreamBufferSizeDefault(MUSIC_STREAM_FRAMES);
    s->stream = LoadAudioStream(RADIO_RATE, 16, RADIO_CHANNELS);
    if (!IsAudioStreamValid(s->stream)) {
        return;
    }
    SetAudioStreamVolume(s->stream, 1.0f);
    active_soundtrack = s;
    SetAudioStreamCallback(s->stream, music_audio_callback);
    PlayAudioStream(s->stream);
    s->ready = true;
    s->playing = true;
}

void soundtrack_free(Soundtrack *s)
{
    if (s->ready) {
        /* Detach callback first (acquires miniaudio's device lock) so the
         * audio thread cannot touch s->radio after this call returns. */
        SetAudioStreamCallback(s->stream, NULL);
        StopAudioStream(s->stream);
        UnloadAudioStream(s->stream);
        if (active_soundtrack == s) {
            active_soundtrack = NULL;
        }
        s->ready = false;
        s->playing = false;
    }
    radio_destroy(s->radio);
    s->radio = NULL;
}

void soundtrack_update(Soundtrack *s, bool enabled, RadioContext ctx, RadioMode mode,
                       int intensity, float volume, float dt)
{
    (void)dt;
    if (s->radio == NULL) {
        return;
    }
    float target = enabled ? volume * MUSIC_HEADROOM : 0.0f;
    if (target < 0.0f) target = 0.0f;
    if (target > 1.0f) target = 1.0f;
    int q15 = (int)(target * 32768.0f + 0.5f);
    if (q15 < 0) q15 = 0;
    if (q15 > 32768) q15 = 32768;

    atomic_set_i(&s->want_mode, (int)mode);
    atomic_set_i(&s->want_ctx, (int)ctx);
    atomic_set_i(&s->want_intensity, intensity);
    atomic_set_i(&s->want_gain_q15, q15);

    if (!s->ready) {
        /* Headless/silent mode: no audio thread, update directly. */
        radio_set_mode(s->radio, mode);
        radio_set_context(s->radio, ctx);
        radio_set_intensity(s->radio, intensity);
        s->gain = target;
        atomic_set_i(&s->pub_track, radio_current_track(s->radio));
        atomic_set_u(&s->pub_serial, radio_change_serial(s->radio));
        return;
    }
    if (!s->playing) {
        PlayAudioStream(s->stream);
        s->playing = true;
    }
}

void soundtrack_next(Soundtrack *s)
{
    if (s == NULL || s->radio == NULL) {
        return;
    }
    if (s->ready) {
        atomic_inc_i(&s->next_req);
    } else {
        radio_next_track(s->radio);
        atomic_set_i(&s->pub_track, radio_current_track(s->radio));
        atomic_set_u(&s->pub_serial, radio_change_serial(s->radio));
    }
}

void soundtrack_prev(Soundtrack *s)
{
    if (s == NULL || s->radio == NULL) {
        return;
    }
    if (s->ready) {
        atomic_inc_i(&s->prev_req);
    } else {
        radio_prev_track(s->radio);
        atomic_set_i(&s->pub_track, radio_current_track(s->radio));
        atomic_set_u(&s->pub_serial, radio_change_serial(s->radio));
    }
}

void soundtrack_play_track(Soundtrack *s, int track_id)
{
    if (s == NULL || s->radio == NULL || track_id < 0 || track_id >= RADIO_TRACK_COUNT) {
        return;
    }
    if (s->ready) {
        atomic_set_i(&s->want_track, track_id);
        atomic_inc_i(&s->play_req);
    } else {
        radio_play_track(s->radio, track_id, true);
        atomic_set_i(&s->pub_track, radio_current_track(s->radio));
        atomic_set_u(&s->pub_serial, radio_change_serial(s->radio));
    }
}

void soundtrack_now_playing(const Soundtrack *s, char *out, size_t size)
{
    if (s == NULL || s->radio == NULL || out == NULL || size == 0) {
        if (out != NULL && size > 0) out[0] = 0;
        return;
    }
    int track_id = atomic_get_i(&s->pub_track);
    const RadioTrackInfo *info = radio_track_info(track_id);
    snprintf(out, size, "\xe2\x99\xaa %s \xc2\xb7 %d BPM \xc2\xb7 %s",
             info->title, info->bpm, info->key_name);
}

bool soundtrack_poll_toast(Soundtrack *s, char *out, size_t size)
{
    if (s == NULL || s->radio == NULL) {
        return false;
    }
    uint32_t serial = atomic_get_u(&s->pub_serial);
    if (serial == s->seen_serial) {
        return false;
    }
    s->seen_serial = serial;
    soundtrack_now_playing(s, out, size);
    return true;
}
