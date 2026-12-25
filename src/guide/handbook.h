#ifndef RATOS_HANDBOOK_H
#define RATOS_HANDBOOK_H

#include <stdbool.h>

#include "core/i18n.h"

/* The Operator's Handbook: short pages to look something up without
 * leaving the game. Line by line, a body says how it is drawn:
 *   "# text"    a heading
 *   "  text"    kept as it is, colored as C: code, keys, tables
 *   anything    a paragraph, wrapped */

typedef struct {
    const char *id;
    const char *title[LANG_COUNT];
    const char *body[LANG_COUNT];
    bool code;   /* the indented lines are one C program, or go inside
                  * a main; the tests compile them */
} HandbookPage;

/* Each list has a file of its own; handbook.c says the order. */
#define HANDBOOK_GUIDE_PAGES 4
#define HANDBOOK_TOOL_PAGES 4
#define HANDBOOK_BASICS_PAGES 7
#define HANDBOOK_MEMORY_PAGES 8
#define HANDBOOK_ADVANCED_PAGES 4
#define HANDBOOK_ARENA_PAGES 5
#define HANDBOOK_RUN_PAGES 6
#define HANDBOOK_MOST_PAGES 96 /* room for all the parts together */
#define HANDBOOK_COLONY_PAGES 8
#define HANDBOOK_BATTLE_PAGES 5
#define HANDBOOK_PATTERN_PAGES 6
#define HANDBOOK_KERNEL_PAGES 1
#define HANDBOOK_MEMORIES_PAGES 16
extern const HandbookPage handbook_guide_pages[HANDBOOK_GUIDE_PAGES];
extern const HandbookPage handbook_tool_pages[HANDBOOK_TOOL_PAGES];
extern const HandbookPage handbook_basics_pages[HANDBOOK_BASICS_PAGES];
extern const HandbookPage handbook_memory_pages[HANDBOOK_MEMORY_PAGES];
extern const HandbookPage handbook_advanced_pages[HANDBOOK_ADVANCED_PAGES];
extern const HandbookPage handbook_arena_pages[HANDBOOK_ARENA_PAGES];
extern const HandbookPage handbook_run_pages[HANDBOOK_RUN_PAGES];
extern const HandbookPage handbook_colony_pages[HANDBOOK_COLONY_PAGES];
extern const HandbookPage handbook_battle_pages[HANDBOOK_BATTLE_PAGES];
extern const HandbookPage handbook_pattern_pages[HANDBOOK_PATTERN_PAGES];
extern const HandbookPage handbook_kernel_pages[HANDBOOK_KERNEL_PAGES];
const HandbookPage *handbook_memories_pages(void); /* HANDBOOK_MEMORIES_PAGES of them */

int handbook_count(void);
const HandbookPage *handbook_page(int i);
int handbook_index(const char *id);   /* 0 if unknown */

/* The pages that mention the query, title matches first. Case and
 * accents do not matter. An empty query finds every page. Returns how
 * many were written to out, which holds handbook_count() items. */
bool handbook_mentions(const char *text, const char *query);
int handbook_find(const char *query, Lang lang, int *out);

#endif
