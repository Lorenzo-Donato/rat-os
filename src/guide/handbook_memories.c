/* The chapters of Rat Memories as pages of the Handbook: the same text,
 * written once, in src/memories. */
#include <stdio.h>

#include "guide/handbook.h"
#include "memories/memories.h"

_Static_assert(HANDBOOK_MEMORIES_PAGES == MEMORIES_CHAPTERS, "a page for each chapter");

const HandbookPage *handbook_memories_pages(void)
{
    static HandbookPage pages[HANDBOOK_MEMORIES_PAGES];
    static char ids[HANDBOOK_MEMORIES_PAGES][16];
    static char titles[HANDBOOK_MEMORIES_PAGES][LANG_COUNT][48];
    static const char *const names[LANG_COUNT] = {"Memória", "Memory"};
    for (int i = 0; pages[HANDBOOK_MEMORIES_PAGES - 1].id == NULL && i < HANDBOOK_MEMORIES_PAGES; i++) {
        const MemoryChapter *c = memories_chapter(i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            snprintf(titles[i][lang], sizeof titles[i][lang], "%s %d: %s", names[lang], c->number, c->name);
            pages[i].title[lang] = titles[i][lang];
            pages[i].body[lang] = c->theory[lang];
        }
        snprintf(ids[i], sizeof ids[i], "memorias-%d", c->number);
        pages[i].id = ids[i];
    }
    return pages;
}
