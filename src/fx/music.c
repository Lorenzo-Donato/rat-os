#include "fx/music.h"

#include <stdlib.h>
#include <string.h>

/* Same rate as the beeps (beep.c): one audio device, one world. */
#define MUSIC_RATE 22050
#define MUSIC_SEED 0xD9B
#define MUSIC_VOLUME 0.55f /* under the beeps, which must stay audible */
#define MUSIC_FADE 1.2f    /* seconds to go from one song to another */

static void put32(unsigned char *p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

static void put16(unsigned char *p, uint16_t v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

/* A 16-bit mono PCM WAV around one loop, so raylib can stream it. */
static unsigned char *wav_bytes(DnbSong song, int *size)
{
    int frames = dnb_frames(MUSIC_RATE, song);
    if (frames <= 0) {
        return NULL;
    }
    int data = frames * 2;
    unsigned char *wav = malloc((size_t)data + 44);
    if (wav == NULL) {
        return NULL;
    }
    memcpy(wav, "RIFF", 4);
    put32(wav + 4, (uint32_t)(36 + data));
    memcpy(wav + 8, "WAVEfmt ", 8);
    put32(wav + 16, 16);             /* size of this chunk */
    put16(wav + 20, 1);              /* PCM */
    put16(wav + 22, 1);              /* mono */
    put32(wav + 24, MUSIC_RATE);
    put32(wav + 28, MUSIC_RATE * 2); /* bytes per second */
    put16(wav + 32, 2);              /* bytes per frame */
    put16(wav + 34, 16);             /* bits per sample */
    memcpy(wav + 36, "data", 4);
    put32(wav + 40, (uint32_t)data);
    if (dnb_render((int16_t *)(void *)(wav + 44), MUSIC_RATE, song, MUSIC_SEED) != frames) {
        free(wav);
        return NULL;
    }
    *size = data + 44;
    return wav;
}

void soundtrack_init(Soundtrack *s)
{
    s->ready = false;
    s->playing = -1;
    s->fading = -1;
    s->fade = 1.0f;
    for (int i = 0; i < DNB_COUNT; i++) {
        s->wav[i] = NULL;
        memset(&s->loops[i], 0, sizeof s->loops[i]);
    }
    if (!IsAudioDeviceReady()) {
        return;
    }
    for (int i = 0; i < DNB_COUNT; i++) {
        int size = 0;
        s->wav[i] = wav_bytes((DnbSong)i, &size);
        if (s->wav[i] == NULL) {
            continue;
        }
        s->loops[i] = LoadMusicStreamFromMemory(".wav", s->wav[i], size);
        if (s->loops[i].ctxData == NULL) {
            free(s->wav[i]);
            s->wav[i] = NULL;
            continue;
        }
        s->loops[i].looping = true;
        s->ready = true;
    }
}

void soundtrack_free(Soundtrack *s)
{
    if (s->playing >= 0) {
        StopMusicStream(s->loops[s->playing]);
    }
    if (s->fading >= 0) {
        StopMusicStream(s->loops[s->fading]);
    }
    s->playing = -1;
    s->fading = -1;
    for (int i = 0; i < DNB_COUNT; i++) {
        if (s->loops[i].ctxData != NULL) {
            UnloadMusicStream(s->loops[i]); /* after this, the bytes are not read anymore */
            memset(&s->loops[i], 0, sizeof s->loops[i]);
        }
        free(s->wav[i]);
        s->wav[i] = NULL;
    }
    s->ready = false;
}

void soundtrack_update(Soundtrack *s, int song, float volume, float dt)
{
    if (!s->ready) {
        return;
    }
    if (song < 0 || song >= DNB_COUNT || s->loops[song].ctxData == NULL) {
        song = -1;
    }
    if (song != s->playing) {
        if (song >= 0 && song == s->fading) {
            /* turned back before the fade ended: keep both, swap their roles */
            int old = s->playing;
            s->playing = s->fading;
            s->fading = old;
            s->fade = 1.0f - s->fade;
        } else {
            if (s->fading >= 0) {
                StopMusicStream(s->loops[s->fading]); /* a third change: the oldest gives way */
            }
            s->fading = s->playing;
            s->fade = 0.0f;
            s->playing = song;
            if (song >= 0) {
                PlayMusicStream(s->loops[song]);
            }
        }
    }
    s->fade += dt / MUSIC_FADE;
    if (s->fade > 1.0f) {
        s->fade = 1.0f;
    }
    if (s->playing >= 0) {
        SetMusicVolume(s->loops[s->playing], volume * MUSIC_VOLUME * s->fade);
        UpdateMusicStream(s->loops[s->playing]);
    }
    if (s->fading >= 0) {
        SetMusicVolume(s->loops[s->fading], volume * MUSIC_VOLUME * (1.0f - s->fade));
        UpdateMusicStream(s->loops[s->fading]);
        if (s->fade >= 1.0f) {
            StopMusicStream(s->loops[s->fading]);
            s->fading = -1;
        }
    }
}
