#ifndef RATOS_MEMORIES_TRIALS_H
#define RATOS_MEMORIES_TRIALS_H

#include "core/campaign_parts.h"

/* What tries the exercises whose trials are apart: the cases, the answers and,
 * for those that ask for functions, the files compiled with the player's.
 * The texts are in the file of each chapter. */

#define TRIAL_CASES(name) \
    void trial_##name##_make(int i, uint32_t *rng, MissionInput *in); \
    void trial_##name##_expect(const MissionInput *in, char *out, size_t size)
#define TRIAL_FILES(name) \
    extern const VmFile trial_##name##_files[2]; \
    TRIAL_CASES(name)

/* trials_basics.c */
TRIAL_CASES(narrow);
TRIAL_FILES(byte_of);
TRIAL_FILES(copy_bytes);
TRIAL_CASES(dead_frame);
TRIAL_FILES(history);
TRIAL_CASES(scratch);
TRIAL_CASES(param_size);
TRIAL_CASES(nowhere);
TRIAL_FILES(range);
TRIAL_FILES(overlap);
TRIAL_FILES(two_stars);
/* trials_alignment.c */
TRIAL_FILES(align_up);
TRIAL_CASES(misaligned);
TRIAL_CASES(compare_holes);
TRIAL_FILES(aligned_region);
TRIAL_FILES(compact);
/* trials_arena.c */
TRIAL_FILES(alloc);
TRIAL_FILES(mark);
TRIAL_CASES(nodes);
TRIAL_CASES(escaped);
TRIAL_FILES(chain);
/* trials_pool.c */
TRIAL_FILES(pool);
TRIAL_CASES(twice);
TRIAL_FILES(slab);
/* trials_kingdom.c */
TRIAL_FILES(stack);
TRIAL_FILES(fits);
TRIAL_CASES(coalesce);
TRIAL_FILES(buddy);
/* trials_beyond.c */
TRIAL_FILES(class);
TRIAL_CASES(remote);
TRIAL_FILES(tlsf);
TRIAL_FILES(bitmap);
TRIAL_FILES(scan);
TRIAL_CASES(worst);
/* trials_architect.c */
TRIAL_FILES(header);
TRIAL_FILES(malloc);
TRIAL_FILES(free);
TRIAL_FILES(realloc);
TRIAL_FILES(architect);

/* The fields of a Mission that a trial fills. */
#define TRIAL(name) FILES(trial_##name##_files), .make = trial_##name##_make, .expect = trial_##name##_expect

#endif
