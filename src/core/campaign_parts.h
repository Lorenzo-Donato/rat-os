#ifndef RATOS_CAMPAIGN_PARTS_H
#define RATOS_CAMPAIGN_PARTS_H

#include "core/mission.h"

/* What the campaign's files share: making the inputs of a case and
 * printing a list as the missions ask for it. */

int32_t case_pick(uint32_t *rng, int32_t lo, int32_t hi);
void case_add(MissionInput *in, int32_t v);
/* n followed by n values. */
void case_list(MissionInput *in, uint32_t *rng, int n, int32_t lo, int32_t hi);

/* The first cases are written by hand: the smallest that tell right from
 * almost right. */
typedef struct {
    int count;
    int32_t v[8];
} Fixed;

bool case_fixed(const Fixed *list, int n, int i, MissionInput *in);
#define FIXED(list, i, in) case_fixed(list, (int)(sizeof(list) / sizeof(list)[0]), i, in)

/* "3 1 2 \n" */
void case_print(const int32_t *v, int n, char *out, size_t size);

/* The player's file is compiled with these. */
#define FILES(list) .files = list, .file_count = (int)(sizeof(list) / sizeof(list)[0])

/* Act 7, in campaign_structures.c: they come after the others. */
#define STRUCTURE_MISSIONS 11
extern const Mission structure_missions[STRUCTURE_MISSIONS];

/* Act 9, in campaign_algorithms.c: after those. */
#define ALGORITHM_MISSIONS 7
extern const Mission algorithm_missions[ALGORITHM_MISSIONS];

/* Intermediate stepping-stone bridges across Acts 1, 4, 5, 6 and 7. */
#define BRIDGE_MISSIONS 9
extern const Mission bridge_missions[BRIDGE_MISSIONS];

#endif
