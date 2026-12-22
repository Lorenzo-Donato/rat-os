#ifndef RATOS_TEACHING_PARTS_H
#define RATOS_TEACHING_PARTS_H

#include "core/teaching.h"

/* What the teaching files share. The tell_ functions add to the end of
 * out, which must already hold a text. */

bool tell_english(void);
void tell_text(char *out, size_t size, const char *text);
void tell_int(char *out, size_t size, const char *before, int v);
/* "3, 5, 1, ..." */
void tell_values(char *out, size_t size, const int32_t *v, int n);
/* "3 5 1 ", from the start of out */
void tell_spaced(const int32_t *v, int n, char *out, size_t size);

#define SLIPS(list) .slips = list, .slip_count = (int)(sizeof(list) / sizeof(list)[0])
#define OUTPUT(name) static void name(const MissionInput *in, char *out, size_t size)
#define LIST(in) ((in)->v + 1), ((in)->count - 1) /* the values after the count */

/* Act 7, in teaching_structures.c. */
#define STRUCTURE_TEACHINGS 11
extern const Teaching structure_teachings[STRUCTURE_TEACHINGS];

/* Act 9, in teaching_algorithms.c. */
#define ALGORITHM_TEACHINGS 7
extern const Teaching algorithm_teachings[ALGORITHM_TEACHINGS];

/* Intermediate stepping-stone bridges in teaching_bridges.c. */
#define BRIDGE_TEACHINGS 9
extern const Teaching bridge_teachings[BRIDGE_TEACHINGS];

#endif
