/* RatStudio's screen: the editor, the example and the bars. */
#include <stdio.h>
#include <string.h>

#include "arena/word_help.h"
#include "core/catalog.h"
#include "progress/progress.h"
#include "guide/trail.h"
#include "scenes/editor_view.h"
#include "scenes/mentor_view.h"
#include "scenes/todo_notes.h"
#include "scenes/scenes.h"
#include "term/split.h"
#include "scenes/studio/state.h"
#include "scenes/studio/views.h"
#include "term/utf8.h"

/* --- drawing ------------------------------------------------------------------ */

/* The word under the cursor, if it is one the RatStudio does not have. */
static bool studio_notice(char *out, size_t size)
{
    return studio_state.view == VIEW_MISSION &&
           word_notice(&studio_state.ed.buf, studio_state.ed.words, studio_state.ed.word_count, WORD_PLACE_STUDIO, 0, out, size);
}

/* What the compiler says of the text being typed, why a word is not here,
 * or the last message. An error on the cursor's line gives way to the
 * notice: it is usually about the same word, told better. */
static void draw_message(Grid *g, int y)
{
    char notice[300];
    const bool told = studio_notice(notice, sizeof notice);
    if (studio_state.ed.error > 0 && !(told && studio_state.ed.error == studio_state.ed.buf.row + 1)) {
        char line[VM_MSG_BYTES + 32];
        snprintf(line, sizeof line, tr(S_STUDIO_LINT), studio_state.mistake.line, studio_state.mistake.msg);
        grid_print_n(g, 1, y, line, g->cols - 2, style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
    } else if (told) {
        grid_print_n(g, 1, y, notice, g->cols - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    } else {
        grid_print_n(g, 1, y, studio_state.status, g->cols - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    }
}

static void draw_help_bar(Grid *g, StrId help)
{
    Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    if (g->cols < 100 && help == S_STUDIO_HELP) help = S_STUDIO_COMPACT;
    if (g->cols < 100 && help == S_STUDIO_FOCUS) help = S_FOCUS_COMPACT;
    grid_print_n(g, 1, g->rows - 1, tr(help), g->cols - 2, bar);
}

/* The spare line below the status is free while editing: the signature of
 * the call under the cursor, and a hint for the usual functions. */
static void draw_example(Grid *g)
{
    if (studio_state.view != VIEW_MISSION || studio_state.ed.error || (studio_state.has_report && !studio_state.edited)) return;
    const char *line = buffer_line(&studio_state.ed.buf, studio_state.ed.buf.row);
    if (strstr(line, "//")) return;
    char signature[96] = "";
    const KnownWord *call = complete_call_at(&studio_state.ed.buf, studio_state.ed.words, studio_state.ed.word_count);
    if (call != NULL) {
        complete_signature(call, signature, sizeof signature);
    }
    bool has_hint = true;
    StrId hint = S_STUDIO_READ;
    if (strstr(line, "malloc(") || strstr(line, "calloc(")) hint = S_STUDIO_ALLOC;
    else if (strstr(line, "ler(")) hint = S_STUDIO_READ;
    else if (strstr(line, "printf(")) hint = S_STUDIO_PRINT;
    else has_hint = false;
    if (signature[0] == 0 && !has_hint) return;
    int y = g->rows - 2;
    int used = signature[0] ? (int)utf8_length(signature) + 2 : 0;
    if (used && has_hint && used + (int)utf8_length(tr(hint)) > g->cols - 2) {
        /* Temporarily replace the shortcut reminder, never the diagnostic. */
        grid_hline(g, 1, 1, g->cols - 2, ' ', style_of(PAL_DIM, PAL_BG, ATTR_NONE));
        y = 1;
        used = 0;
    }
    if (signature[0]) {
        grid_print_n(g, 1, y, signature, g->cols - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    }
    if (has_hint) {
        grid_print_n(g, 1 + used, g->rows - 2, tr(hint), g->cols - 2 - used, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    }
}

/* The line under the title: the way back from a step aside, or the keys. */
static void draw_keys(Grid *g, bool aside)
{
    const StrId keys = aside ? S_MN_RETURN : studio_state.view == VIEW_MEMORY ? S_STUDIO_DEBUG : S_STUDIO_CLEAR;
    grid_print_n(g, 1, 1, tr(keys), g->cols - 2, style_of(aside ? PAL_AMBER : PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
}

static void draw_bars(Grid *g, bool aside)
{
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_WIN_STUDIO), bar);
    grid_print(g, g->cols - 20, 0, tr(S_MN_KEY), bar_dim);
    if (studio_state.unsaved) {
        grid_print(g, g->cols - 34, 0, tr(S_UNSAVED), style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
    }
    if (studio_state.view != VIEW_CAMPAIGN) {
        char points[144];
        int n = snprintf(points, sizeof points, tr(S_STUDIO_POINTS), studio_state.ed.break_count);
        for (int i = 0; i < studio_state.ed.break_count && n >= 0 && n < (int)sizeof points; i++) {
            n += snprintf(points + n, sizeof points - (size_t)n, " %d", studio_state.lines[i]);
        }
        grid_print_n(g, 14, 0, points, g->cols - 40, bar_dim);
        draw_keys(g, aside);
        if (studio_state.has_report && !studio_state.edited && studio_state.report.status == MISSION_PASSED) {
            char text[192];
            if (studio_state.catalog_idx >= 0) {
                const CatalogProgress *cp = catalog_progress();
                snprintf(text, sizeof text, tr(S_CAT_AC_BANNER),
                         studio_state.report.cases, studio_state.report.planned, studio_state.report.steps,
                         studio_active_mission()->par,
                         catalog_achievement_unlocked_count(cp), catalog_achievement_count());
            } else {
                snprintf(text, sizeof text, tr(S_STUDIO_DONE), studio_state.report.cases, studio_state.report.planned, studio_state.report.steps,
                         mission_at(studio_state.mission)->par, studio_state.gained);
            }
            grid_print_n(g, 1, g->rows - 2, text, g->cols - 2, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
        }
    }
    draw_example(g);
    draw_message(g, g->rows - 3);
    draw_help_bar(g, studio_state.view == VIEW_CAMPAIGN ? S_STUDIO_HELP_LIST : S_STUDIO_HELP);
}

static void draw_editor(const App *app, Grid *g)
{
    char name[64];
    char title[96];
    studio_active_file_name(name, sizeof name);
    EditorBox box = studio_editor_box(app);
    snprintf(title, sizeof title, box.w < 60 ? "RatVM · %s" : tr(S_WIN_EDITOR), name);
    editor_view_draw(&studio_state.ed, g, 0, box.y, box.w, box.h, title, true);
}

void studio_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    if (!studio_state.ready) {
        grid_print(g, 2, 2, "RatStudio: sem memória para o editor.", style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
        return;
    }
    static MentorBrief brief; /* large */
    NowLine now[NOW_LINES];
    LiveCode live;
    memset(&brief, 0, sizeof brief);
    studio_brief(&brief);
    studio_live(&live, brief.code, sizeof brief.code);
    todo_notes(&studio_state.ed, &live);
    PanelData data = {studio_state.mission, studio_state.catalog_idx, studio_state.has_report ? &studio_state.report : NULL, studio_state.step, progress(), &studio_state.farm,
                      studio_state.edited, app->tutorial.on, now, coach_now(brief.tasks, brief.task_count, now)};
    if (studio_state.view == VIEW_CAMPAIGN) {
        campaign_view_draw(g, progress(), studio_state.selected, trail_of(STAGE_MISSION, studio_state.mission));
    } else if (studio_state.focus) {
        draw_editor(app, g);
        draw_message(g, g->rows - 2);
        draw_help_bar(g, S_STUDIO_FOCUS);
        return;
    } else {
        draw_editor(app, g);
        (studio_state.view == VIEW_MEMORY   ? memory_view_draw
         : studio_state.view == VIEW_LESSON ? lesson_view_draw
                                      : panel_draw)(g, &data);
    }
    if (!studio_state.focus) {
        const SplitRow columns = studio_columns(g);
        split_show(g, &columns, STUDIO_Y, STUDIO_Y + studio_height(g) - 1);
    }
    draw_bars(g, app->back.on);
}
