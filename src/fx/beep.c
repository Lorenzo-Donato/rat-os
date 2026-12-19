#include "fx/beep.h"

#include <math.h>
#include <stdlib.h>

#define BEEP_RATE 22050

typedef struct {
    float freq;      /* Hz */
    float seconds;
    float volume;    /* 0..1 */
    float square;    /* 0 = sine, 1 = square */
    float sweep;     /* Hz added over the duration */
    float noise;     /* 0..1 */
} Tone;

static Wave synth(const Tone *tones, int count)
{
    int frames = 0;
    for (int i = 0; i < count; i++) {
        frames += (int)(tones[i].seconds * BEEP_RATE);
    }
    short *data = calloc((size_t)frames, sizeof(short));
    if (data == NULL) {
        Wave none = {0};
        return none;
    }

    int at = 0;
    unsigned seed = 0x5EED;
    for (int i = 0; i < count; i++) {
        const Tone *t = &tones[i];
        int n = (int)(t->seconds * BEEP_RATE);
        double phase = 0.0;
        for (int k = 0; k < n; k++) {
            float progress = (float)k / (float)n;
            float freq = t->freq + t->sweep * progress;
            phase += 2.0 * 3.14159265358979 * freq / BEEP_RATE;
            float sine = (float)sin(phase);
            float square = sine >= 0.0f ? 1.0f : -1.0f;
            float sample = sine * (1.0f - t->square) + square * t->square;
            seed = seed * 1103515245u + 12345u;
            float noise = ((float)((seed >> 16) & 0x7FFF) / 16383.5f) - 1.0f;
            sample = sample * (1.0f - t->noise) + noise * t->noise;
            /* short attack and a decay, so the beep does not click */
            float attack = progress < 0.02f ? progress / 0.02f : 1.0f;
            float release = 1.0f - progress;
            float env = attack * release * release;
            data[at + k] = (short)(sample * env * t->volume * 32767.0f);
        }
        at += n;
    }

    Wave wave = {0};
    wave.frameCount = (unsigned int)frames;
    wave.sampleRate = BEEP_RATE;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = data;
    return wave;
}

void beeper_init(Beeper *beeper, bool enabled)
{
    beeper->ready = false;
    beeper->enabled = enabled;
    const Tone boot[] = {
        {880.0f, 0.09f, 0.30f, 0.6f, 0.0f, 0.0f},
        {1320.0f, 0.16f, 0.30f, 0.6f, 0.0f, 0.0f},
    };
    const Tone tick[] = {{1760.0f, 0.03f, 0.12f, 1.0f, 0.0f, 0.0f}};
    const Tone key[] = {{220.0f, 0.025f, 0.10f, 0.2f, -80.0f, 0.75f}};
    const Tone fault[] = {
        {196.0f, 0.18f, 0.25f, 1.0f, -20.0f, 0.05f},
        {147.0f, 0.26f, 0.25f, 1.0f, -20.0f, 0.05f},
    };
    const Tone seal[] = {
        {784.0f, 0.07f, 0.26f, 0.5f, 0.0f, 0.0f},
        {988.0f, 0.07f, 0.26f, 0.5f, 0.0f, 0.0f},
        {1175.0f, 0.07f, 0.26f, 0.5f, 0.0f, 0.0f},
        {1568.0f, 0.22f, 0.28f, 0.5f, 0.0f, 0.0f},
    };
    const Tone card[] = {{420.0f, 0.04f, 0.16f, 0.3f, 260.0f, 0.35f}};
    beeper->waves[BEEP_BOOT] = synth(boot, 2);
    beeper->waves[BEEP_TICK] = synth(tick, 1);
    beeper->waves[BEEP_KEY] = synth(key, 1);
    beeper->waves[BEEP_FAULT] = synth(fault, 2);
    beeper->waves[BEEP_SEAL] = synth(seal, 4);
    beeper->waves[BEEP_CARD] = synth(card, 1);
    if (!enabled) {
        return; /* --no-audio: do not even open the device */
    }
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        return;
    }
    for (int i = 0; i < BEEP_COUNT; i++) {
        beeper->sounds[i] = LoadSoundFromWave(beeper->waves[i]);
    }
    beeper->ready = true;
}

void beeper_free(Beeper *beeper)
{
    if (beeper->ready) {
        for (int i = 0; i < BEEP_COUNT; i++) {
            UnloadSound(beeper->sounds[i]);
        }
        beeper->ready = false;
    }
    for (int i = 0; i < BEEP_COUNT; i++) {
        free(beeper->waves[i].data);
        beeper->waves[i].data = NULL;
    }
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
}

void beeper_set_volume(Beeper *beeper, float volume)
{
    if (!beeper->ready) {
        return;
    }
    for (int i = 0; i < BEEP_COUNT; i++) {
        SetSoundVolume(beeper->sounds[i], volume);
    }
}

void beeper_play(Beeper *beeper, BeepKind kind)
{
    if (kind < 0 || kind >= BEEP_COUNT) {
        return;
    }
    if (beeper->heard != NULL) {
        beeper->heard(&beeper->waves[kind]);
    }
    if (beeper->ready && beeper->enabled) {
        PlaySound(beeper->sounds[kind]);
    }
}
