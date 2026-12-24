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

/* Drawings, added to the end of out: a line with spaces and then n times
 * c, and the room of tela, whole or with a piece forgotten. */
void case_line(int blanks, char c, int n, char *out, size_t size);
void case_canvas(const MissionInput *in, bool rows, bool columns, bool rat, char *out, size_t size);

/* What sorteia(limit) draws in the programs with hundreds of rats: the
 * same numbers from the same seed. */
int case_drawn(int *seed, int limit);

/* Lists that missions of other files read too. */
void maior_make(int i, uint32_t *rng, MissionInput *in);
void inverter_make(int i, uint32_t *rng, MissionInput *in);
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

/* The missions, a file for each group; ordered[] in campaign.c has their
 * order. Acts 1 and 2, 3 and 4, 5 and 6. */
#define BASIC_MISSIONS 6
extern const Mission basic_missions[BASIC_MISSIONS];
#define FUNCTION_MISSIONS 5
extern const Mission function_missions[FUNCTION_MISSIONS];
#define POINTER_MISSIONS 4
extern const Mission pointer_missions[POINTER_MISSIONS];

/* Act 7: text and structs; stacks, queues and networks; tables, trees and heaps. */
#define STRUCTURE_MISSIONS 2
extern const Mission structure_missions[STRUCTURE_MISSIONS];
#define CHAIN_MISSIONS 3
extern const Mission chain_missions[CHAIN_MISSIONS];
#define INDEX_MISSIONS 6
extern const Mission index_missions[INDEX_MISSIONS];
/* Act 7 too: words, badges and an array of structs; islands, orders and cables. */
#define RECORD_MISSIONS 3
extern const Mission record_missions[RECORD_MISSIONS];
#define NETWORK_MISSIONS 3
extern const Mission network_missions[NETWORK_MISSIONS];

/* Act 9. */
#define ALGORITHM_MISSIONS 7
extern const Mission algorithm_missions[ALGORITHM_MISSIONS];
#define SORT_MISSIONS 2
extern const Mission sort_missions[SORT_MISSIONS];

/* Stepping stones: into arrays; then into pointers, the heap and grids. */
#define BRIDGE_MISSIONS 4
extern const Mission bridge_missions[BRIDGE_MISSIONS];
#define MEMORY_BRIDGE_MISSIONS 5
extern const Mission memory_bridge_missions[MEMORY_BRIDGE_MISSIONS];

/* Drawings (acts 2 to 4); functions, arrays and rows on the heap (acts 1
 * to 6); act 10. */
#define PATTERN_MISSIONS 4
extern const Mission pattern_missions[PATTERN_MISSIONS];
#define CRAFT_MISSIONS 7
extern const Mission craft_missions[CRAFT_MISSIONS];
#define THREAD_MISSIONS 3
extern const Mission thread_missions[THREAD_MISSIONS];

/* Bits (acts 2 to 7); what the language lets you say (acts 3 to 8); one
 * place in memory seen in two ways (act 7). */
#define BITS_MISSIONS 6
extern const Mission bits_missions[BITS_MISSIONS];
#define FLUENT_MISSIONS 4
extern const Mission fluent_missions[FLUENT_MISSIONS];
#define LAYOUT_MISSIONS 3
extern const Mission layout_missions[LAYOUT_MISSIONS];
/* Pointers to functions (acts 5 to 9); Data-Oriented Design (act 9). */
#define CALLBACK_MISSIONS 4
extern const Mission callback_missions[CALLBACK_MISSIONS];
#define BEHAVIOR_MISSIONS 3
extern const Mission behavior_missions[BEHAVIOR_MISSIONS];
#define DATA_MISSIONS 3
extern const Mission data_missions[DATA_MISSIONS];
/* What a function receives (acts 3 to 6); char * and char ** (acts 4 to 7). */
#define PASSING_MISSIONS 4
extern const Mission passing_missions[PASSING_MISSIONS];
#define TEXT_MISSIONS 7
extern const Mission text_missions[TEXT_MISSIONS];
/* Act 11: the player's part of the RatKernel; see kernel/parts.h. */
#define KERNEL_MISSIONS 5
extern const Mission kernel_missions[KERNEL_MISSIONS];
#define DEVICE_MISSIONS 3
extern const Mission device_missions[DEVICE_MISSIONS];
#define KMEMORY_MISSIONS 4
extern const Mission kmemory_missions[KMEMORY_MISSIONS];
#define KTASK_MISSIONS 2
extern const Mission ktask_missions[KTASK_MISSIONS];
#define KSHELL_MISSIONS 3
extern const Mission kshell_missions[KSHELL_MISSIONS];
#define KPAGING_MISSIONS 3
extern const Mission kpaging_missions[KPAGING_MISSIONS];
#define KBOOT_MISSIONS 2
extern const Mission kboot_missions[KBOOT_MISSIONS];

#endif
