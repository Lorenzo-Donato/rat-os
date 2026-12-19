#ifndef RATOS_MUSIC_H
#define RATOS_MUSIC_H

#include <stdbool.h>

#include "core/dnb.h"
#include "raylib.h"

/* The soundtrack: the drum and bass loops of core/dnb.c, each wrapped in
 * a WAV in memory and streamed by raylib. No audio file ships, and
 * nothing is licensed from anyone. */
typedef struct {
    bool ready;
    int playing; /* the song now, or -1 */
    Music loops[DNB_COUNT];
    unsigned char *wav[DNB_COUNT]; /* the bytes each stream reads from; freed at unload */
} Soundtrack;

/* Call after the audio device is open (beeper_init). Without a device,
 * it simply does nothing. */
void soundtrack_init(Soundtrack *s);
void soundtrack_free(Soundtrack *s);

/* Plays one song (a DnbSong, or -1 for silence) at volume 0..1. */
void soundtrack_update(Soundtrack *s, int song, float volume);

#endif
