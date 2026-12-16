#include <stdio.h>

#include "scenes/studio/views.h"

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

StrId concept_name(Concept c)
{
    static const StrId ids[CONCEPT_COUNT] = {
        S_CONCEPT_VARIABLES, S_CONCEPT_CONDITIONS, S_CONCEPT_LOOPS, S_CONCEPT_FUNCTIONS,
        S_CONCEPT_ARRAYS, S_CONCEPT_POINTERS, S_CONCEPT_HEAP,
    };
    return ids[c];
}

static void draw_missions(Grid *g, const Brain *brain, int selected, int open)
{
    grid_window(g, 0, STUDIO_Y, EDITOR_W, STUDIO_H, tr(S_WIN_CAMPAIGN), BOX_SINGLE, ink(PAL_PHOSPHOR));
    int y = STUDIO_Y + 1;
    int act = 0;
    for (int i = 0; i < mission_count(); i++) {
        const Mission *m = mission_at(i);
        const MissionRecord *r = &brain->missions[i];
        char line[160];
        snprintf(line, sizeof line, "%d", m->act);
        if (m->act != act) {
            act = m->act;
            grid_print(g, 2, y, line, ink(PAL_DIM));
        }
        snprintf(line, sizeof line, " %s %s%s", r->passes > 0 ? "\xe2\x99\xa6" : "\xc2\xb7", m->title[i18n_lang()],
                 i == open ? " *" : "");
        Style st = i == selected ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : ink(r->passes > 0 ? PAL_SIGNAL : PAL_PHOSPHOR);
        grid_hline(g, 4, y, EDITOR_W - 6, ' ', st);
        grid_print_n(g, 4, y, line, 34, st);
        grid_print_n(g, 40, y, tr(concept_name(m->concept)), 16, st);
        y++;
    }
}

/* Ten cells for a percentage. */
static void draw_meter(Grid *g, int x, int y, int percent)
{
    for (int i = 0; i < 10; i++) {
        bool full = percent >= (i + 1) * 10;
        grid_put(g, x + i, y, full ? 0x2593 : 0x2591, ink(full ? PAL_SIGNAL : PAL_CIRCUIT));
    }
}

static void advice_text(const Brain *brain, char *out, size_t size)
{
    Advice a = brain_advice(brain);
    Lang lang = i18n_lang();
    const char *next = mission_at(a.mission)->title[lang];
    if (a.kind == ADVICE_DONE) {
        snprintf(out, size, "%s", tr(S_BR_DONE));
    } else if (a.kind == ADVICE_NEXT) {
        snprintf(out, size, tr(S_BR_NEXT), next);
    } else {
        const Mission *review = mission_at(a.review);
        snprintf(out, size, tr(S_BR_REVIEW), next, review->title[lang], tr(concept_name(review->concept)));
    }
}

static void draw_brain(Grid *g, const Brain *brain)
{
    static const StrId habits[HABIT_COUNT] = {S_HABIT_SYNTAX, S_HABIT_OUTPUT, S_HABIT_LOOP, S_HABIT_MEMORY, S_HABIT_RUNTIME};
    int x = PANEL_X + 2;
    int w = PANEL_W - 4;
    int y = STUDIO_Y + 1;
    grid_window(g, PANEL_X, STUDIO_Y, PANEL_W, STUDIO_H, tr(S_WIN_BRAIN), BOX_SINGLE, ink(PAL_PHOSPHOR));
    for (int c = 0; c < CONCEPT_COUNT; c++, y++) {
        int mastery = brain_mastery(brain, (Concept)c);
        char percent[16];
        snprintf(percent, sizeof percent, "%3d%%", mastery);
        grid_print_n(g, x, y, tr(concept_name((Concept)c)), 12, ink(PAL_PHOSPHOR));
        draw_meter(g, x + 13, y, mastery);
        grid_print(g, x + 24, y, percent, ink(PAL_DIM));
    }
    char text[400];
    advice_text(brain, text, sizeof text);
    y += 1 + grid_print_wrapped(g, x, y + 1, w, 6, text, ink(PAL_AMBER));
    Habit habit = brain_habit(brain);
    if (habit != HABIT_COUNT) {
        grid_print(g, x, y + 1, tr(S_BR_HABIT), ink(PAL_DIM));
        grid_print_wrapped(g, x, y + 2, w, 4, tr(habits[habit]), ink(PAL_PHOSPHOR));
    }
}

void campaign_view_draw(Grid *g, const Brain *brain, int selected, int open)
{
    draw_missions(g, brain, selected, open);
    draw_brain(g, brain);
}
