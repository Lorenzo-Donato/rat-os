#include "story/story.h"

#include <stdio.h>
#include <string.h>

#include "arena/rivals.h"
#include "core/files.h"
#include "core/saves.h"
#include "story/story_parts.h"

#define STORY_FILE "historia.dat"

static StoryProgress state;
static bool loaded;

int story_count(void)
{
    return STORY_CHAPTERS;
}

const StoryChapter *story_at(int i)
{
    if (i < 0 || i >= STORY_CHAPTERS) {
        return &story_chapters[0];
    }
    return &story_chapters[i];
}

typedef struct {
    StoryProgress parsed;
    bool future_version;
    bool saw_state;     /* the line without which it is no record */
} StoryParseCtx;

static bool story_parse_version(StoryParseCtx *ctx, int version)
{
    if (version > STORY_FORMAT) ctx->future_version = true;
    return version >= 1 && version <= STORY_FORMAT;
}

static bool story_parse_state(StoryParseCtx *ctx, int unlocked, int selected)
{
    if (unlocked < 0 || unlocked >= STORY_CHAPTERS || selected < 0 || selected >= STORY_CHAPTERS) return false;
    ctx->parsed.unlocked = unlocked;
    ctx->parsed.selected = selected;
    ctx->saw_state = true;
    return true;
}

static bool story_parse_chapter(StoryParseCtx *ctx, int chapter, int wins, int turns, int lead)
{
    if (chapter < 0 || chapter >= STORY_CHAPTERS || wins < 0 || wins > 1000000 || turns < 0 || turns > 1000000) return false;
    ctx->parsed.rec[chapter].wins = wins;
    ctx->parsed.rec[chapter].best_turns = turns;
    ctx->parsed.rec[chapter].best_lead = lead;
    return true;
}

static bool story_parse_line(StoryParseCtx *ctx, const char *line)
{
    int v[4] = {0};
    if (line[0] == 0 || line[0] == '#' || strncmp(line, "end ", 4) == 0) {
        return true; /* blank, comment or sealed trailer */
    }
    if (sscanf(line, "version %d", &v[0]) == 1) return story_parse_version(ctx, v[0]);
    if (sscanf(line, "story %d %d", &v[0], &v[1]) == 2) return story_parse_state(ctx, v[0], v[1]);
    if (sscanf(line, "cap %d %d %d %d", &v[0], &v[1], &v[2], &v[3]) == 4) {
        return story_parse_chapter(ctx, v[0], v[1], v[2], v[3]);
    }
    return false;
}

static bool story_parse_record(void *ctx_ptr, char *text)
{
    StoryParseCtx *ctx = ctx_ptr;
    memset(&ctx->parsed, 0, sizeof ctx->parsed);
    ctx->parsed.active = -1;
    ctx->parsed.pending_epilogue = -1;
    ctx->saw_state = false;

    for (char *line = text; *line; ) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = 0;
        if (!story_parse_line(ctx, line)) return false;
        if (!nl) break;
        line = nl + 1;
    }
    if (!ctx->saw_state) return false;
    ctx->parsed.cleared = 0;
    for (int i = 0; i < STORY_CHAPTERS; i++) {
        if (ctx->parsed.rec[i].wins > 0) ctx->parsed.cleared++;
    }
    return true;
}

StoryProgress *story_progress(void)
{
    if (loaded) {
        return &state;
    }
    loaded = true;
    memset(&state, 0, sizeof state);
    state.active = -1;
    state.pending_epilogue = -1;
    char path[SAVE_PATH_BYTES];
    char text[1024];
    int source = 0;
    StoryParseCtx ctx;
    memset(&ctx, 0, sizeof ctx);
    if (save_file_path(STORY_FILE, path, sizeof path)) {
        if (file_load_record_from(path, text, sizeof text, story_parse_record, &ctx, &source)) {
            if (source > 0) saves_note_recovery();
            state = ctx.parsed;
        }
        /* A newer game wrote the file: an older .bak may show the progress,
         * but nothing may be written over the newer record. */
        state.incompatible = ctx.future_version;
    }
    return &state;
}

bool story_save(void)
{
    char path[SAVE_PATH_BYTES];
    if (!loaded || state.incompatible || !save_file_path(STORY_FILE, path, sizeof path)) {
        return false;
    }
    char text[1024];
    int n = snprintf(text, sizeof text, "# RatOS story\nversion %d\nstory %d %d\n",
                     STORY_FORMAT, state.unlocked, state.selected);
    if (n < 0 || (size_t)n >= sizeof text) {
        state.write_failed = true;
        return false;
    }
    for (int i = 0; i < STORY_CHAPTERS; i++) {
        if (state.rec[i].wins > 0) {
            int add = snprintf(text + n, sizeof text - (size_t)n, "cap %d %d %d %d\n",
                               i, state.rec[i].wins, state.rec[i].best_turns, state.rec[i].best_lead);
            if (add < 0 || (size_t)add >= sizeof text - (size_t)n) {
                state.write_failed = true;
                return false;
            }
            n += add;
        }
    }
    bool ok = file_write_record(path, text);
    state.write_failed = !ok;
    return ok;
}

void story_forget(void)
{
    loaded = false;
    memset(&state, 0, sizeof state);
    state.active = -1;
    state.pending_epilogue = -1;
}

int story_active(void)
{
    return story_progress()->active;
}

void story_set_active(int chapter)
{
    StoryProgress *p = story_progress();
    p->active = (chapter >= 0 && chapter < STORY_CHAPTERS) ? chapter : -1;
}

bool story_is_unlocked(const StoryProgress *p, int chapter)
{
    if (chapter < 0 || chapter >= STORY_CHAPTERS) return false;
    return p == NULL ? chapter == 0 : chapter <= p->unlocked;
}

bool story_is_cleared(const StoryProgress *p, int chapter)
{
    if (p == NULL || chapter < 0 || chapter >= STORY_CHAPTERS) return false;
    return p->rec[chapter].wins > 0;
}

void story_record_win(StoryProgress *p, int chapter, int turns, int lead)
{
    if (p == NULL || chapter < 0 || chapter >= STORY_CHAPTERS) return;
    StoryRecord *r = &p->rec[chapter];
    if (r->wins == 0) {
        p->cleared++;
        r->best_turns = turns;
        r->best_lead = lead;
    } else {
        if (turns > 0 && (r->best_turns == 0 || turns < r->best_turns)) r->best_turns = turns;
        if (lead > r->best_lead) r->best_lead = lead;
    }
    if (r->wins < 1000000) r->wins++;
    p->pending_epilogue = chapter;
    if (chapter + 1 < STORY_CHAPTERS && p->unlocked < chapter + 1) {
        p->unlocked = chapter + 1;
        p->selected = chapter + 1;
    }
    story_save();
}

void story_starter_project(int chapter, Worktree *wt)
{
    const StoryChapter *c = story_at(chapter);
    if (c->is_battle) {
        battle_starter_project(wt); /* gives lib.h and lib.c */
    }
    if (c->team) {
        const StoryTeam *t = &story_team[i18n_lang()];
        wt_write(wt, t->header, t->header_text);
        wt_write(wt, t->source, t->source_text);
    }
    const char *src = (i18n_lang() == LANG_EN && c->starter_en != NULL) ? c->starter_en : c->starter;
    wt_write(wt, "bot.c", src);
}

void story_file_name(int chapter, char *out, size_t size)
{
    const StoryChapter *c = story_at(chapter);
    snprintf(out, size, "story-%s.wt", c->id);
}
