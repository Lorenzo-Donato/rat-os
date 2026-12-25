#ifndef RATOS_STORY_PARTS_H
#define RATOS_STORY_PARTS_H

#include "story/story.h"

/* What the Story mode files share: the starting programs of the chapters,
 * in both languages, and the table that uses them. */

/* --- Shared helper snippets for tactical chapters ---------------------------- */

#define ST_DIRS \
    "int dx(int d) {\n" \
    "    if (d == EAST) return 1;\n" \
    "    if (d == WEST) return -1;\n" \
    "    return 0;\n" \
    "}\n" \
    "int dy(int d) {\n" \
    "    if (d == SOUTH) return 1;\n" \
    "    if (d == NORTH) return -1;\n" \
    "    return 0;\n" \
    "}\n"

extern const char cap01_bot[];
extern const char cap02_bot[];
extern const char cap03_bot[];
extern const char cap04_bot[];
extern const char cap05_bot[];
extern const char cap06_bot[];
extern const char cap07_bot[];
extern const char cap08_bot[];
extern const char cap09_bot[];
extern const char cap10_bot[];
extern const char cap01_bot_en[];
extern const char cap02_bot_en[];
extern const char cap03_bot_en[];
extern const char cap04_bot_en[];
extern const char cap05_bot_en[];
extern const char cap06_bot_en[];
extern const char cap07_bot_en[];
extern const char cap08_bot_en[];
extern const char cap09_bot_en[];
extern const char cap10_bot_en[];
extern const StoryChapter story_chapters[STORY_CHAPTERS];

/* Ready-made files beside bot.c, in the chapters about one idea of C. */
typedef struct {
    const char *header, *source;            /* their names */
    const char *header_text, *source_text;
} StoryTeam;
extern const StoryTeam story_team[LANG_COUNT];

#endif
