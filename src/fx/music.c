#include "fx/music.h"

#include <stdlib.h>
#include <string.h>

#include "core/dnb.h"

/* Same rate as the beeps (beep.c): one audio device, one world. */
#define MUSIC_RATE 22050
#define MUSIC_SEED 0xD9B
#define MUSIC_VOLUME 0.55f /* under the beeps, which must stay audible */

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

/* A 16-bit mono PCM WAV around the loop, so raylib can stream it. */
static unsigned char *wav_bytes(int *size)
{
    int frames = dnb_frames(MUSIC_RATE);
    int data = frames * 2;
    unsigned char *wav = malloc((size_t)data + 44);
    if (wav == NULL) {
        return NULL;
    }
    memcpy(wav, "RIFF", 4);
    put32(wav + 4, (uint32_t)(36 + data));
    memcpy(wav + 8, "WAVEfmt ", 8);
    put32(wav + 16, 16);                        /* size of this chunk */
    put16(wav + 20, 1);                         /* PCM */
    put16(wav + 22, 1);                         /* mono */
    put32(wav + 24, MUSIC_RATE);
    put32(wav + 28, MUSIC_RATE * 2);            /* bytes per second */
    put16(wav + 32, 2);                         /* bytes per frame */
    put16(wav + 34, 16);                        /* bits per sample */
    memcpy(wav + 36, "data", 4);
    put32(wav + 40, (uint32_t)data);
    if (dnb_render((int16_t *)(void *)(wav + 44), MUSIC_RATE, MUSIC_SEED) != frames) {
        free(wav);
        return NULL;
    }
    *size = data + 44;
    return wav;
}

void soundtrack_init(Soundtrack *s)
{
    s->ready = false;
    s->playing = false;
    s->wav = NULL;
    if (!IsAudioDeviceReady()) {
        return;
    }
    int size = 0;
    s->wav = wav_bytes(&size);
    if (s->wav == NULL) {
        return;
    }
    s->loop = LoadMusicStreamFromMemory(".wav", s->wav, size);
    if (s->loop.ctxData == NULL) {
        free(s->wav);
        s->wav = NULL;
        return;
    }
    s->loop.looping = true;
    s->ready = true;
}

void soundtrack_free(Soundtrack *s)
{
    if (s->ready) {
        StopMusicStream(s->loop);
        UnloadMusicStream(s->loop); /* after this, the bytes are not read anymore */
        s->ready = false;
        s->playing = false;
    }
    free(s->wav);
    s->wav = NULL;
}

void soundtrack_update(Soundtrack *s, bool wanted, float volume)
{
    if (!s->ready) {
        return;
    }
    SetMusicVolume(s->loop, volume * MUSIC_VOLUME);
    if (wanted && !s->playing) {
        PlayMusicStream(s->loop);
        s->playing = true;
    }
    if (wanted && s->playing) {
        UpdateMusicStream(s->loop);
    } else if (!wanted && s->playing) {
        StopMusicStream(s->loop);
        s->playing = false;
    }
}
