#ifndef RATOS_CATALOG_H
#define RATOS_CATALOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "core/i18n.h"
#include "core/mission.h"

/* Competitive Programming Catalog ("Catálogo"): pure algorithmic classics
 * inspired by LeetCode / CSES / Codeforces benchmarks, graded by RatVM.
 * Strictly for Achievements & Badges — never gates Story, Studio or Arena. */

#define CATALOG_PROBLEMS 50
#define CATALOG_ACHIEVEMENTS 10
#define CATALOG_FORMAT 1

typedef enum {
    CAT_EASY = 0,
    CAT_MEDIUM,
    CAT_HARD,
    CAT_DIFF_COUNT
} CatalogDiff;

typedef enum {
    CTAG_ARRAYS  = 1u << 0,
    CTAG_TWOPTR  = 1u << 1,
    CTAG_HASH    = 1u << 2,
    CTAG_STACK   = 1u << 3,
    CTAG_BSEARCH = 1u << 4,
    CTAG_PREFIX  = 1u << 5,
    CTAG_GREEDY  = 1u << 6,
    CTAG_DP      = 1u << 7,
    CTAG_MATH    = 1u << 8,
    CTAG_BITWISE = 1u << 9,
    CTAG_TEXT    = 1u << 10,
    CTAG_SORT    = 1u << 11,
    CTAG_GRID    = 1u << 12,
    CTAG_GRAPH   = 1u << 13,
    CTAG_BACKTRACK = 1u << 14,
} CatalogTag;

#define CATALOG_TAG_COUNT 15

typedef struct {
    CatalogDiff diff;
    unsigned tags;
    const char *complexity;
    const char *example[LANG_COUNT];
    const char *starter_lang[LANG_COUNT];
    Mission mission; /* embeds id, title, brief, hint, make, expect, par */
} CatalogProblem;

typedef struct {
    const char *id;
    const char *title[LANG_COUNT];
    const char *desc[LANG_COUNT];
} CatalogAchievement;

typedef struct {
    bool solved;
    int best_steps;
    bool under_par;
} CatalogEntry;

typedef struct {
    CatalogEntry entry[CATALOG_PROBLEMS];
    unsigned unlocked_mask; /* bit i = CatalogAchievement i */
    int selected;
    int filter_diff;        /* -1 = all, 0..2 = CAT_EASY..CAT_HARD */
    int filter_tag;         /* -1 = all, 0..CATALOG_TAG_COUNT-1 */
    int active;             /* problem index open in Studio, or -1 */
    bool incompatible;      /* newer on-disk format: never overwrite */
    bool write_failed;      /* last catalog_save() failed */
} CatalogProgress;

int catalog_count(void);
const CatalogProblem *catalog_at(int i);
int catalog_find(const char *id);
/* How many there are of a difficulty; all of them with -1. */
int catalog_total(int diff_filter);

const char *catalog_diff_name(CatalogDiff d, Lang lang);
const char *catalog_tag_name(int tag_index, Lang lang);
void catalog_format_tags(unsigned tags, Lang lang, char *out, size_t size);

int catalog_achievement_count(void);
const CatalogAchievement *catalog_achievement_at(int i);

/* Active save progress (persisted in catalogo.dat as a versioned sealed record). */
CatalogProgress *catalog_progress(void);
bool catalog_save(void);
void catalog_forget(void);

int catalog_active(void);
void catalog_set_active(int index);

/* Records a passing run; returns bitmask of newly unlocked achievements. */
unsigned catalog_record_pass(CatalogProgress *p, int index, int steps);

int catalog_solved_count(const CatalogProgress *p, int diff_filter);
int catalog_achievement_unlocked_count(const CatalogProgress *p);

/* Save filename for a catalog problem ("cat-cp_two_sum.c"). */
void catalog_file_name(int index, char *out, size_t size);

#endif
