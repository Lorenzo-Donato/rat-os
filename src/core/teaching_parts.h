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

/* The walk through a case of maior: extremos starts the same way. */
void maior_explain(const MissionInput *in, char *out, size_t size);

/* The texts, a file for each group of missions. teaching.c looks in all. */
#define BASIC_TEACHINGS 6
extern const Teaching basic_teachings[BASIC_TEACHINGS];
#define FUNCTION_TEACHINGS 5
extern const Teaching function_teachings[FUNCTION_TEACHINGS];
#define POINTER_TEACHINGS 4
extern const Teaching pointer_teachings[POINTER_TEACHINGS];
#define STRUCTURE_TEACHINGS 5
extern const Teaching structure_teachings[STRUCTURE_TEACHINGS];
#define INDEX_TEACHINGS 6
extern const Teaching index_teachings[INDEX_TEACHINGS];
#define ALGORITHM_TEACHINGS 7
extern const Teaching algorithm_teachings[ALGORITHM_TEACHINGS];
#define BRIDGE_TEACHINGS 4
extern const Teaching bridge_teachings[BRIDGE_TEACHINGS];
#define MEMORY_BRIDGE_TEACHINGS 5
extern const Teaching memory_bridge_teachings[MEMORY_BRIDGE_TEACHINGS];
/* Texts by hand and arrays of structs; more on networks; two more sorts. */
#define RECORD_TEACHINGS 3
extern const Teaching record_teachings[RECORD_TEACHINGS];
#define NETWORK_TEACHINGS 3
extern const Teaching network_teachings[NETWORK_TEACHINGS];
#define SORT_TEACHINGS 2
extern const Teaching sort_teachings[SORT_TEACHINGS];
#define PATTERN_TEACHINGS 4
extern const Teaching pattern_teachings[PATTERN_TEACHINGS];
#define CRAFT_TEACHINGS 7
extern const Teaching craft_teachings[CRAFT_TEACHINGS];
#define THREAD_TEACHINGS 3
extern const Teaching thread_teachings[THREAD_TEACHINGS];
#define BITS_TEACHINGS 6
extern const Teaching bits_teachings[BITS_TEACHINGS];
#define FLUENT_TEACHINGS 4
extern const Teaching fluent_teachings[FLUENT_TEACHINGS];
#define LAYOUT_TEACHINGS 3
extern const Teaching layout_teachings[LAYOUT_TEACHINGS];
#define CALLBACK_TEACHINGS 4
extern const Teaching callback_teachings[CALLBACK_TEACHINGS];
#define BEHAVIOR_TEACHINGS 3
extern const Teaching behavior_teachings[BEHAVIOR_TEACHINGS];
#define DATA_TEACHINGS 3
extern const Teaching data_teachings[DATA_TEACHINGS];
#define KERNEL_TEACHINGS 5
extern const Teaching kernel_teachings[KERNEL_TEACHINGS];
#define DEVICE_TEACHINGS 3
extern const Teaching device_teachings[DEVICE_TEACHINGS];
#define PASSING_TEACHINGS 4
extern const Teaching passing_teachings[PASSING_TEACHINGS];
#define TEXT_TEACHINGS 7
extern const Teaching text_teachings[TEXT_TEACHINGS];
#define KMEMORY_TEACHINGS 4
extern const Teaching kmemory_teachings[KMEMORY_TEACHINGS];
#define KTASK_TEACHINGS 2
extern const Teaching ktask_teachings[KTASK_TEACHINGS];
#define KSHELL_TEACHINGS 3
extern const Teaching kshell_teachings[KSHELL_TEACHINGS];
#define KPAGING_TEACHINGS 3
extern const Teaching kpaging_teachings[KPAGING_TEACHINGS];
#define KBOOT_TEACHINGS 2
extern const Teaching kboot_teachings[KBOOT_TEACHINGS];

#endif
