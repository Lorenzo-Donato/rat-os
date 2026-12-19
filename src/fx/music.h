#ifndef RATOS_MUSIC_H
#define RATOS_MUSIC_H

#include <stdbool.h>

#include "core/dnb.h"
#include "raylib.h"

/* The soundtrack: the drum and bass loops of core/dnb.c, each wrapped in
 * a WAV in memory and streamed by raylib. No audio file ships, and
 * nothing is licensed from anyone. One song fades into the next, so
 * opening another screen does not cut the music. */
typedef struct {
    bool ready;
    int playing; /* the song now, or -1 */
    int fading;  /* the one going out, or -1 */
    float fade;  /* 0 to 1 of the transition */
    Music loops[DNB_COUNT];
    unsigned char *wav[DNB_COUNT]; /* the bytes each stream reads from; freed at unload */
} Soundtrack;

/* Call after the audio device is open (beeper_init). Without a device,
 * it simply does nothing. */
void soundtrack_init(Soundtrack *s);
void soundtrack_free(Soundtrack *s);

/* Plays one song (a DnbSong, or -1 for silence) at volume 0..1, moving
 * to it with a short fade. dt is the frame time, in seconds. */
void soundtrack_update(Soundtrack *s, int song, float volume, float dt);

#endif
