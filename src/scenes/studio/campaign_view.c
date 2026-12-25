#include <stdio.h>

#include "guide/trail.h"
#include "scenes/studio/views.h"

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

StrId concept_name(Concept c)
{
    static const StrId ids[CONCEPT_COUNT] = {
        S_CONCEPT_VARIABLES, S_CONCEPT_CONDITIONS, S_CONCEPT_LOOPS, S_CONCEPT_FUNCTIONS,
        S_CONCEPT_ARRAYS, S_CONCEPT_POINTERS, S_CONCEPT_HEAP, S_CONCEPT_STRUCTURES,
        S_CONCEPT_ALGORITHMS, S_CONCEPT_THREADS, S_CONCEPT_BITS, S_CONCEPT_CALLBACKS,
        S_CONCEPT_DATA,
    };
    return ids[c];
}

/* The list scrolls to keep the selected stage near the middle. */
static int first_row(int selected, int count, int rows)
{
    int first = selected - rows / 2;
    first = first > count - rows ? count - rows : first;
    return first > 0 ? first : 0;
}

/* One stage per row: the act when it changes, what kind of stage, the
 * title and the idea that is new there. Fields of the Arena are amber. */
static void draw_trail(Grid *g, const Brain *brain, int selected, int open)
{
    grid_window(g, 0, STUDIO_Y, panel_x(g), studio_height(g), tr(S_WIN_CAMPAIGN), BOX_SINGLE, ink(PAL_PHOSPHOR));
    const int rows = studio_height(g) - 2;
    const int first = first_row(selected, trail_count(), rows);
    int act = 0;
    int next = trail_first_open(brain);
    for (int i = first; i < trail_count() && i < first + rows; i++) {
        Stage s = trail_at(i);
        bool field = s.kind == STAGE_FIELD;
        bool done = trail_done(brain, i);
        int y = STUDIO_Y + 1 + i - first;
        char line[160];
        if (s.act != act) {
            act = s.act;
            snprintf(line, sizeof line, "%d", act);
            grid_print(g, 2, y, line, ink(PAL_DIM));
        }
        Style st = i == selected ? style_of(PAL_BG, field ? PAL_AMBER : PAL_SIGNAL, ATTR_NONE)
                                 : ink(field ? PAL_AMBER : done ? PAL_SIGNAL : PAL_PHOSPHOR);
        const char *state = done ? "\xe2\x99\xa6" /* ♦ */ : i == next ? "\xe2\x96\xb8" /* ▸ */ : "\xc2\xb7" /* · */;
        snprintf(line, sizeof line, " %s %s%s", state, s.title[i18n_lang()], i == open ? " *" : "");
        grid_hline(g, 4, y, panel_x(g) - 6, ' ', st);
        grid_print_n(g, 4, y, line, 31, st);
        if (panel_x(g) >= 60) grid_print_n(g, 36, y, s.idea[i18n_lang()], panel_x(g) - 38, st);
    }
    if (first > 0) {
        grid_put(g, panel_x(g) - 2, STUDIO_Y + 1, 0x25b2 /* ▲ */, ink(PAL_DIM));
    }
    if (first + rows < trail_count()) {
        grid_put(g, panel_x(g) - 2, STUDIO_Y + rows, 0x25bc /* ▼ */, ink(PAL_DIM));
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
    int open = trail_first_open(brain);
    if (open < 0) {
        snprintf(out, size, "%s", tr(S_BR_DONE));
        return;
    }
    Stage next = trail_at(open);
    if (a.kind == ADVICE_REVIEW && next.kind == STAGE_MISSION) {
        const Mission *review = mission_at(a.review);
        snprintf(out, size, tr(S_BR_REVIEW), next.title[lang], review->title[lang], tr(concept_name(review->concept)));
    } else {
        snprintf(out, size, tr(next.kind == STAGE_FIELD ? S_BR_FIELD : S_BR_NEXT), next.title[lang], next.idea[lang]);
    }
}

static void draw_brain(Grid *g, const Brain *brain)
{
    static const StrId habits[HABIT_COUNT] = {S_HABIT_SYNTAX, S_HABIT_OUTPUT, S_HABIT_LOOP, S_HABIT_MEMORY, S_HABIT_RUNTIME,
                                                S_HABIT_FORMAT};
    int pw = studio_panel_w(g);
    int x = panel_x(g) + 2;
    int w = pw - 4;
    int y = STUDIO_Y + 1;
    grid_pane(g, panel_x(g), STUDIO_Y, pw, studio_height(g), tr(S_WIN_BRAIN), BOX_SINGLE, ink(PAL_PHOSPHOR));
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
    char done[80];
    snprintf(done, sizeof done, tr(S_BR_STAGES), trail_done_count(brain), trail_count());
    y += 1 + grid_print_wrapped(g, x, y + 1, w, 1, done, ink(PAL_SIGNAL));
    Habit habit = brain_habit(brain);
    if (habit != HABIT_COUNT) {
        grid_print(g, x, y + 1, tr(S_BR_HABIT), ink(PAL_DIM));
        grid_print_wrapped(g, x, y + 2, w, 4, tr(habits[habit]), ink(PAL_PHOSPHOR));
    }
}

void campaign_view_draw(Grid *g, const Brain *brain, int selected, int open)
{
    draw_trail(g, brain, selected, open);
    draw_brain(g, brain);
}
