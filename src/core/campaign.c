#include <stdio.h>
#include <string.h>

#include "core/campaign_parts.h"

static const Mission *const ordered[] = {
    /* Act 1 */
    &basic_missions[0], &basic_missions[1], &basic_missions[2], &craft_missions[0], &bridge_missions[0],
    /* Act 2 */
    &basic_missions[3], &basic_missions[4], &basic_missions[5], &pattern_missions[0], &pattern_missions[1],
    &bits_missions[0],
    /* Act 3 */
    &craft_missions[1], &function_missions[0], &passing_missions[0], &function_missions[1], &function_missions[2],
    &pattern_missions[2], &craft_missions[2], &fluent_missions[0], &bits_missions[1],
    /* Act 4 */
    &bridge_missions[1], &function_missions[3], &bridge_missions[2], &craft_missions[3], &function_missions[4],
    &bridge_missions[3], &craft_missions[4], &pattern_missions[3], &text_missions[0], &bits_missions[2], &bits_missions[3],
    /* Act 5 */
    &memory_bridge_missions[0], &pointer_missions[0], &passing_missions[1], &pointer_missions[1],
    &memory_bridge_missions[1], &text_missions[1], &text_missions[2], &passing_missions[2], &text_missions[3],
    &callback_missions[0],
    /* Act 6 */
    &pointer_missions[2], &memory_bridge_missions[2], &pointer_missions[3], &memory_bridge_missions[3],
    &craft_missions[5], &craft_missions[6], &text_missions[4], &passing_missions[3], &fluent_missions[1],
    /* Act 7 */
    &structure_missions[0], &record_missions[0], &record_missions[1], &text_missions[5], &text_missions[6],
    &structure_missions[1], &record_missions[2], &layout_missions[0], &layout_missions[1], &layout_missions[2],
    &bits_missions[4], &chain_missions[0], &chain_missions[1], &network_missions[0],
    &chain_missions[2], &memory_bridge_missions[4], &bits_missions[5], &network_missions[1],
    &index_missions[0], &index_missions[1], &index_missions[2],
    &index_missions[3], &index_missions[4], &index_missions[5],
    &network_missions[2],
    /* Act 8, before the fields on the same patterns */
    &callback_missions[1], &fluent_missions[2], &callback_missions[2], &callback_missions[3],
    &behavior_missions[1], &behavior_missions[0], &fluent_missions[3],
    /* Act 9 */
    &algorithm_missions[0], &sort_missions[0], &algorithm_missions[1], &algorithm_missions[2],
    &algorithm_missions[3], &algorithm_missions[4], &algorithm_missions[5], &sort_missions[1],
    &behavior_missions[2], &algorithm_missions[6],
    &data_missions[0], &data_missions[1], &data_missions[2],
    /* Act 10 */
    &thread_missions[0], &thread_missions[1], &thread_missions[2],
    /* Act 11 */
    &kernel_missions[0], &kernel_missions[1], &kernel_missions[2], &kernel_missions[3], &kernel_missions[4],
    &device_missions[0], &device_missions[1], &device_missions[2],
    &kmemory_missions[0], &kmemory_missions[1], &kmemory_missions[2], &kmemory_missions[3],
    &ktask_missions[0], &ktask_missions[1],
    &kshell_missions[0], &kshell_missions[1], &kshell_missions[2],
    &kpaging_missions[0], &kpaging_missions[1], &kpaging_missions[2],
    &kboot_missions[0], &kboot_missions[1],
};

_Static_assert((int)(sizeof ordered / sizeof ordered[0]) ==
                   BASIC_MISSIONS + FUNCTION_MISSIONS + POINTER_MISSIONS + STRUCTURE_MISSIONS +
                       CHAIN_MISSIONS + INDEX_MISSIONS + ALGORITHM_MISSIONS + BRIDGE_MISSIONS +
                       MEMORY_BRIDGE_MISSIONS + RECORD_MISSIONS + NETWORK_MISSIONS + SORT_MISSIONS +
                       PATTERN_MISSIONS + CRAFT_MISSIONS + THREAD_MISSIONS + BITS_MISSIONS + FLUENT_MISSIONS +
                       LAYOUT_MISSIONS + CALLBACK_MISSIONS + BEHAVIOR_MISSIONS + DATA_MISSIONS +
                       PASSING_MISSIONS + TEXT_MISSIONS +
                       KERNEL_MISSIONS + DEVICE_MISSIONS + KMEMORY_MISSIONS + KTASK_MISSIONS + KSHELL_MISSIONS +
                       KPAGING_MISSIONS + KBOOT_MISSIONS,
               "ordered[] must list every mission exactly once");

int mission_count(void)
{
    return (int)(sizeof ordered / sizeof ordered[0]);
}

const Mission *mission_at(int i)
{
    return ordered[i];
}

int mission_find(const char *id)
{
    for (int i = 0; i < mission_count(); i++) {
        if (strcmp(mission_at(i)->id, id) == 0) {
            return i;
        }
    }
    return -1;
}

const char *mission_starter(const Mission *m, Lang lang)
{
    if (m == NULL) return "";
    return (lang == LANG_EN && m->starter_en != NULL) ? m->starter_en : m->starter;
}

void mission_file_name(int mission, char *out, size_t size)
{
    if (mission == 0) {
        snprintf(out, size, "missao1.c"); /* its name since before the campaign */
    } else {
        snprintf(out, size, "missao-%s.c", mission_at(mission)->id);
    }
}
