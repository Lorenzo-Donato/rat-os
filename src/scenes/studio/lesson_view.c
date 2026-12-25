#include <stdio.h>

#include "battle/difficulty.h"
#include "core/catalog.h"
#include "core/diagram.h"
#include "core/teaching.h"
#include "scenes/studio/pen.h"
#include "scenes/studio/views.h"

/* R-07's explanation, over the mission's panel (Ctrl+E). It depends on
 * where the player is: the idea before a run (with R-07's whiteboard diagram
 * whenever space permits), the mistake worked out on paper after a failure,
 * and why the solution works after a pass. */

static void title(Pen *pen, StrId text, PaletteIndex color)
{
    pen_text(pen, 1, tr(text), color);
}

static void draw_whiteboard_if_fits(Pen *pen, const Mission *m)
{
    if (m == NULL) return;
    DiagramId diag = diagram_for_mission(m->id);
    if (diag == DIAG_NONE) return;
    int avail_h = (pen->last - pen->y) + 1;
    int px = panel_x(pen->g) + 2;
    int pw = studio_panel_w(pen->g) - 4;
    if (avail_h >= 7 && pw >= 28) {
        pen->y++;
        diagram_draw_compact(pen->g, px, pen->y, pw, 6, diag, 0, i18n_lang());
        pen->y += 7;
    }
}

/* --- before a run ------------------------------------------------------------- */

static void draw_idea(Pen *pen, const Mission *m, const Teaching *t)
{
    Lang lang = i18n_lang();
    title(pen, S_LS_IDEA, PAL_AMBER);
    pen_text(pen, 9, t->lesson[lang], PAL_PHOSPHOR);
    draw_whiteboard_if_fits(pen, m);
    pen_section(pen, tr(S_LS_TRY_T), tr(S_LS_TRY), PAL_PHOSPHOR);
}

/* --- after a failure ---------------------------------------------------------- */

static void draw_story(Pen *pen, const MissionReport *rep, PaletteIndex color)
{
    char story[160];
    if (mission_story(rep, story, sizeof story)) {
        pen_section(pen, tr(S_LS_STORY), story, color);
    }
}

static void draw_mistake(Pen *pen, const PanelData *d, const Teaching *t)
{
    Lang lang = i18n_lang();
    const MissionReport *rep = d->report;
    HelpLevel level = level_help(level_now(), brain_help(d->brain, d->mission));
    char text[400];
    char in[200];
    title(pen, S_LS_PAPER, PAL_AMBER);
    mission_input_text(mission_at(d->mission), &rep->input, in, sizeof in);
    if (in[0] != 0) {
        snprintf(text, sizeof text, tr(S_MI_INPUTS), in);
        pen_text(pen, 3, text, PAL_PHOSPHOR);
    }
    if (level_now() == LEVEL_PURIST) { /* the case that failed, and no more */
        draw_story(pen, rep, PAL_FAULT);
        return;
    }
    t->explain(&rep->input, text, sizeof text);
    pen_text(pen, 6, text, PAL_SIGNAL);
    draw_story(pen, rep, PAL_FAULT);
    if (rep->slip != NULL) {
        bool tell = level >= HELP_TELL;
        pen_section(pen, tr(tell ? S_LS_WHAT : S_LS_THINK), tell ? rep->slip->tell[lang] : rep->slip->ask[lang], PAL_AMBER);
        if (tell) {
            return; /* the mistake was named: nothing else competes with it */
        }
    }
    pen_section(pen, tr(S_LS_REMEMBER), t->lesson[lang], PAL_PHOSPHOR);
}

/* --- after a pass ------------------------------------------------------------- */

static void draw_cost(Pen *pen, const Mission *m, const MissionReport *rep)
{
    char line[200];
    bool good = rep->steps <= m->par;
    snprintf(line, sizeof line, tr(good ? S_LS_COST_GOOD : S_LS_COST), rep->cases, rep->steps, m->par);
    pen_text(pen, 3, line, good ? PAL_SIGNAL : PAL_AMBER);
    if (rep->peak_heap_bytes > 0) {
        snprintf(line, sizeof line, tr(S_MI_PEAK), rep->peak_heap_bytes);
        pen_text(pen, 1, line, PAL_PHOSPHOR);
    }
}

static void draw_why(Pen *pen, const PanelData *d, const Teaching *t)
{
    Lang lang = i18n_lang();
    const Mission *m = mission_at(d->mission);
    const MissionReport *rep = d->report;
    title(pen, S_LS_WHY, PAL_SIGNAL);
    pen_text(pen, 8, teaching_why(t, m, rep, lang), PAL_PHOSPHOR);
    draw_story(pen, rep, PAL_SIGNAL);
    pen->y++;
    draw_cost(pen, m, rep);
    pen_section(pen, tr(S_LS_OTHER), teaching_other(t, m, rep, lang), PAL_PHOSPHOR);
}

void lesson_view_draw(Grid *g, const PanelData *d)
{
    if (d->catalog_idx >= 0) {
        const CatalogProblem *cp = catalog_at(d->catalog_idx);
        Lang lang = i18n_lang();
        Pen pen = {g, STUDIO_Y + 1, STUDIO_Y + studio_height(g) - 2};
        grid_window(g, panel_x(g), STUDIO_Y, studio_panel_w(g), studio_height(g), tr(S_WIN_LESSON), BOX_SINGLE, pen_ink(PAL_AMBER));
        pen_text(&pen, 1, cp->mission.title[lang], PAL_SIGNAL);
        pen_section(&pen, tr(S_CAT_HINT_HDR), cp->mission.hint[lang], PAL_PHOSPHOR);
        pen_section(&pen, tr(S_CAT_EXAMPLE), cp->example[lang], PAL_SIGNAL);
        return;
    }
    const Teaching *t = teaching_of(d->mission);
    const MissionReport *rep = d->report;
    Pen pen = {g, STUDIO_Y + 1, STUDIO_Y + studio_height(g) - 2};
    grid_window(g, panel_x(g), STUDIO_Y, studio_panel_w(g), studio_height(g), tr(S_WIN_LESSON), BOX_SINGLE, pen_ink(PAL_PHOSPHOR));
    bool judged = rep != NULL && (rep->status == MISSION_WRONG_OUTPUT || rep->status == MISSION_FORMAT);
    const Mission *m = mission_at(d->mission);
    if (d->old_report) {
        pen_text(&pen, 3, tr(S_STUDIO_CHANGED), PAL_AMBER);
        draw_idea(&pen, m, t);
    } else if (rep != NULL && rep->status == MISSION_PASSED) {
        draw_why(&pen, d, t);
    } else if (judged) {
        draw_mistake(&pen, d, t);
    } else {
        draw_idea(&pen, m, t);
    }
}
