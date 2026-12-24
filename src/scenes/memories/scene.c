/* Rat Memories: a module apart, about managing memory in C. */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "scenes/memories/state.h"
#include "scenes/scenes.h"
#include "term/utf8.h"

MemoriesView memories_view;

Style memories_ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

void memories_say(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(memories_view.status, sizeof memories_view.status, fmt, ap);
    va_end(ap);
}

StrId memories_mode_name(MemoryMode mode)
{
    static const StrId names[MEM_MODE_COUNT] = {S_MR_LEARN, S_MR_PREDICT, S_MR_REPAIR, S_MR_BUILD, S_MR_OPTIMIZE};
    return names[mode];
}

StrId memories_mode_how(MemoryMode mode)
{
    static const StrId how[MEM_MODE_COUNT] = {S_MR_LEARN_HOW, S_MR_PREDICT_HOW, S_MR_REPAIR_HOW, S_MR_BUILD_HOW, S_MR_OPTIMIZE_HOW};
    return how[mode];
}

/* --- the scene ------------------------------------------------------------------- */

void memories_enter(App *app)
{
    (void)app;
    MemoriesView *v = &memories_view;
    if (v->ready) {
        return; /* where the player left it */
    }
    if (!editor_view_init(&v->ed, NULL, 0)) {
        return;
    }
    v->ready = true;
    v->place = PLACE_ARCHIVE;
    v->lang = i18n_lang();
    const MemoryProgress *p = memories_progress();
    v->selected = v->exercise = p->last;
    if (p->incompatible) {
        memories_say("%s", tr(S_MR_NEWER));
    }
}

void memories_open_at(App *app, int exercise)
{
    if (memories_view.ready) {
        memories_view.place = PLACE_ARCHIVE;
        memories_view.theory_open = false;
        memories_view.selected = exercise;
    } else {
        memories_progress()->last = exercise;
    }
    app->next_scene = SCENE_MEMORIES;
}

void memories_leave(App *app)
{
    (void)app;
    if (memories_view.ready) {
        if (memories_view.place == PLACE_EXERCISE) {
            memories_keep_source(true);
        }
        native_stop(&memories_view.native);
        memories_save();
    }
}

void memories_reset(void)
{
    native_stop(&memories_view.native);
    editor_view_free(&memories_view.ed);
    memset(&memories_view, 0, sizeof memories_view);
}

void memories_update(App *app, double dt)
{
    if (!memories_view.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    native_watch(app);
    switch (memories_view.place) {
    case PLACE_ARCHIVE: archive_input(app); break;
    case PLACE_EXERCISE: exercise_input(app, dt); break;
    case PLACE_LAB: lab_input(app); break;
    case PLACE_NATIVE: native_input(app); break;
    }
}

/* --- drawing --------------------------------------------------------------------- */

/* "CHAPTER 04 — MEMORY FOR RENT"; the names are plain letters. */
static void chapter_title(int chapter, char *out, size_t size)
{
    char name[48];
    snprintf(name, sizeof name, "%s", memories_chapter(chapter)->name);
    for (char *c = name; *c != 0; c++) {
        *c = (char)toupper((unsigned char)*c);
    }
    snprintf(out, size, tr(S_MR_CHAPTER), memories_chapter(chapter)->number, name);
}

void memories_draw_bars(Grid *g, int chapter, StrId help)
{
    const Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    const Style dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    char line[120];
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_MR_TITLE), bar);
    grid_print(g, g->cols - 11, 0, tr(S_KEY_HANDBOOK), dim);
    if (chapter >= 0) {
        snprintf(line, sizeof line, "MEM://%02d", memories_chapter(chapter)->number);
        grid_print(g, g->cols - 22, 0, line, style_of(PAL_AMBER, PAL_CIRCUIT, ATTR_NONE));
        chapter_title(chapter, line, sizeof line);
    } else {
        snprintf(line, sizeof line, "%s", tr(S_MR_MOTTO));
    }
    grid_print(g, 1, 1, line, memories_ink(PAL_AMBER));
    if (memories_view.unsaved && memories_view.place == PLACE_EXERCISE) {
        grid_print(g, g->cols - 40, 0, tr(S_UNSAVED), style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
    }
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', dim);
    grid_print_n(g, 1, g->rows - 1, tr(help), g->cols - 2, dim);
}

void memories_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, memories_ink(PAL_PHOSPHOR));
    if (!memories_view.ready) {
        return;
    }
    switch (memories_view.place) {
    case PLACE_ARCHIVE: archive_draw(g); break;
    case PLACE_EXERCISE: exercise_draw(g); break;
    case PLACE_LAB: lab_draw(g); break;
    case PLACE_NATIVE: native_draw(g); break;
    }
}
