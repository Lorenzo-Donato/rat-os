#ifndef RATOS_DNB_H
#define RATOS_DNB_H

#include <stdint.h>

/* Drum and bass made from nothing: no samples, no audio files. The
 * break, the sub bass and the pads are synthesized sample by sample, so
 * the same seed always gives the same loop. The tails wrap around the
 * end, so the loop has no seam. */

#define DNB_BPM 174
#define DNB_BARS 8

/* Frames of 16-bit mono samples the loop takes at this rate. */
int dnb_frames(int sample_rate);

/* Fills out with dnb_frames(sample_rate) samples and returns how many.
 * The mix is soft-clipped and normalized; out must hold them all. */
int dnb_render(int16_t *out, int sample_rate, uint32_t seed);

#endif
