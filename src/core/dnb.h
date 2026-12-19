#ifndef RATOS_DNB_H
#define RATOS_DNB_H

#include <stdint.h>

/* Drum and bass made from nothing: no samples, no audio files. Each song
 * has its own tempo and mood, synthesized sample by sample. The same seed
 * always gives the same loop, and the tails wrap around the end, so the
 * loop has no seam. */

typedef enum {
    DNB_TITLE,  /* the title screen: slow and liquid */
    DNB_DESK,   /* the desk: easy */
    DNB_STUDIO, /* RatStudio: focused */
    DNB_ARENA,  /* a training field: driving */
    DNB_BATTLE, /* a colony battle: harder and faster */
    DNB_COUNT
} DnbSong;

#define DNB_BARS 8 /* bars in every loop */

/* Tempo of a song, in BPM; 0 past the last one. */
int dnb_bpm(DnbSong song);

/* Frames of 16-bit mono samples the loop takes at this rate. */
int dnb_frames(int sample_rate, DnbSong song);

/* Fills out with dnb_frames(sample_rate, song) samples and returns how
 * many. The mix is soft-clipped and normalized; out must hold them all. */
int dnb_render(int16_t *out, int sample_rate, DnbSong song, uint32_t seed);

#endif
