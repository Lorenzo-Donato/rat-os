#ifndef RATOS_MUSIC_H
#define RATOS_MUSIC_H

#include <stdbool.h>

#include "raylib.h"

/* The soundtrack: the drum and bass loop of core/dnb.c, wrapped in a WAV
 * in memory and streamed by raylib. No audio file ships, and nothing is
 * licensed from anyone. */
typedef struct {
    bool ready;
    bool playing;
    Music loop;
    unsigned char *wav; /* the bytes the stream reads from; freed at unload */
} Soundtrack;

/* Call after the audio device is open (beeper_init). Without a device,
 * it simply does nothing. */
void soundtrack_init(Soundtrack *s);
void soundtrack_free(Soundtrack *s);

/* Plays while wanted, at volume 0..1; stops when not. */
void soundtrack_update(Soundtrack *s, bool wanted, float volume);

#endif
