#ifndef RATOS_CASES_H
#define RATOS_CASES_H

#include "core/mission.h"

/* Making the inputs of a case and printing a list as the exercises ask for
 * it: what the campaign, the Catalog and Rat Memories share. */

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

/* Drawings, added to the end of out: a line with spaces and then n times
 * c, and the room of tela, whole or with a piece forgotten. */
void case_line(int blanks, char c, int n, char *out, size_t size);
void case_canvas(const MissionInput *in, bool rows, bool columns, bool rat, char *out, size_t size);

/* What sorteia(limit) draws in the programs with hundreds of rats: the
 * same numbers from the same seed. */
int case_drawn(int *seed, int limit);

/* Lists whose largest value is asked for. */
void maior_make(int i, uint32_t *rng, MissionInput *in);
int largest(const int32_t *v, int n);

/* The text whose length is at in->v[at], into out (MISSION_INPUTS bytes).
 * Returns where the next number is. */
int case_text(const MissionInput *in, int at, char *out);
/* The names that missions with rows of texts draw by number, in
 * alphabetical order. */
#define CASE_NAMES 7
const char *case_name(int32_t which);

/* The player's file is compiled with these. */
#define FILES(list) .files = list, .file_count = (int)(sizeof(list) / sizeof(list)[0])

#endif
