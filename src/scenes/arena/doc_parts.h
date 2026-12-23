#ifndef RATOS_ARENA_DOC_PARTS_H
#define RATOS_ARENA_DOC_PARTS_H

#include "core/i18n.h"

/* The pages of the Arena's documentation, a file for each subject;
 * doc_pages.c says the order. */

typedef struct {
    const char *title[LANG_COUNT];
    const char *body[LANG_COUNT];
} DocPage;

#define DOC_API_PAGES 5
#define DOC_RULE_PAGES 8
#define DOC_BATTLE_PAGES 9 /* the last one is made from the API itself */

extern const DocPage doc_api_pages[DOC_API_PAGES];
extern const DocPage doc_rule_pages[DOC_RULE_PAGES];
extern const DocPage doc_battle_pages[DOC_BATTLE_PAGES];

#endif
