#include "guide/guide.h"

#include <stddef.h>

#include "guide/guide_parts.h"

static const GuideModule *const modules[GUIDE_MODULES] = {
    [GUIDE_MOD_PROGRAMMING] = &guide_programming,
    [GUIDE_MOD_EDITOR] = &guide_editor,
    [GUIDE_MOD_MEMORY] = &guide_memory,
    [GUIDE_MOD_RATOS_TERM] = &guide_ratos,
    [GUIDE_MOD_VISION] = &guide_vision,
    [GUIDE_MOD_HONESTY] = &guide_honesty,
    [GUIDE_MOD_CLASSIC] = &guide_classic,
    [GUIDE_MOD_ARENA] = &guide_arena,
    [GUIDE_MOD_STORY] = &guide_story,
    [GUIDE_MOD_TIPS] = &guide_tips,
};

int guide_module_count(void)
{
    return GUIDE_MODULES;
}

const GuideModule *guide_module(int index)
{
    if (index < 0 || index >= GUIDE_MODULES) {
        return NULL;
    }
    return modules[index];
}
