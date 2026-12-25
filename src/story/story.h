#ifndef RATOS_STORY_H
#define RATOS_STORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arena/arena.h"
#include "core/i18n.h"
#include "core/worktree.h"

/* Story Mode ("Crônicas do Setor 7"): a linear, pedagogically balanced
 * battle campaign focused on Rats: Arena. Teaches commands gradually from
 * basic movement and gathering up to full BFS pathfinding, economy,
 * fortifications, multi-role coordination and dynamic round strategies. */

#define STORY_CHAPTERS 10
#define STORY_INTRO_BEATS 3
#define STORY_FORMAT 1

typedef enum {
    STORY_MOOD_CALM = 0,
    STORY_MOOD_TENSE,
    STORY_MOOD_ALERT,
    STORY_MOOD_TRIUMPH,
} StoryMood;

typedef struct {
    const char *speaker;
    const char *callsign[LANG_COUNT];
    StoryMood mood;
    int art_id; /* 0..9 chapter scene art */
    const char *text[LANG_COUNT];
} StoryBeat;

typedef struct {
    StoryBeat intro[STORY_INTRO_BEATS];
    StoryBeat epilogue;
    const char *win_next[LANG_COUNT];
    const char *fail_next[LANG_COUNT];
} StoryDrama;

typedef struct {
    const char *id;
    int act;
    const char *speaker;
    const char *title[LANG_COUNT];
    const char *concept[LANG_COUNT];
    const char *briefing[LANG_COUNT];
    const char *objective[LANG_COUNT];
    const char *commands[LANG_COUNT];
    const char *hint[LANG_COUNT];
    bool is_battle;
    const ArenaScenario *scenario; /* when !is_battle */
    BattleSetup setup;             /* when is_battle */
    int rival;                     /* index in rivals.h, when is_battle */
    uint32_t seed;
    bool team;                     /* the project also has story_team's files */
    const char *starter;           /* bot.c (Portuguese) */
    const char *starter_en;        /* bot.c (English variables + comments) */
} StoryChapter;

typedef struct {
    int wins;
    int best_turns;
    int best_lead;
} StoryRecord;

typedef struct {
    int unlocked;        /* highest unlocked chapter index (0..STORY_CHAPTERS-1) */
    int cleared;         /* number of distinct chapters won (0..STORY_CHAPTERS) */
    int selected;        /* cursor in the Story Hub */
    int active;          /* chapter open in Arena now, or -1 */
    int pending_epilogue;/* chapter index whose victory epilogue should play next, or -1 */
    bool incompatible;   /* newer on-disk format: never overwrite */
    bool write_failed;   /* last story_save() failed */
    StoryRecord rec[STORY_CHAPTERS];
} StoryProgress;

int story_count(void);
const StoryChapter *story_at(int i);
const StoryDrama *story_drama_at(int i);
const char *story_art_at(int art_id);

StoryProgress *story_progress(void);
bool story_save(void);
void story_forget(void);

int story_active(void);
void story_set_active(int chapter);

/* True if chapter i is unlocked (linear progression; chapter 0 always open). */
bool story_is_unlocked(const StoryProgress *p, int chapter);
bool story_is_cleared(const StoryProgress *p, int chapter);

/* Records a victory on chapter i, unlocking chapter i + 1 and saving. */
void story_record_win(StoryProgress *p, int chapter, int turns, int lead);

/* Fills an empty worktree with the chapter's starter files (bot.c, plus
 * lib.h/lib.c for colony battle chapters). */
void story_starter_project(int chapter, Worktree *wt);

/* Save filename for the chapter's isolated worktree ("story-cap01.wt"). */
void story_file_name(int chapter, char *out, size_t size);

#endif
