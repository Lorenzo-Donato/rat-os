#include "scenes/mentor_view.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/catalog.h"
#include "core/text.h"
#include "guide/handbook.h"
#include "guide/knowledge.h"
#include "guide/tier.h"
#include "guide/topics.h"
#include "guide/whys.h"
#include "scenes/handbook_view.h"
#include "scenes/page_view.h"
#include "scenes/scenes.h"
#include "story/story.h"
#include "term/split.h"

enum { TOP = 1, SPEECH = 3, BODY = 8, PAGE_BYTES = 12288 };

typedef struct {
    bool open;
    MentorTab tab;
    MentorBrief brief;
    int scroll;
    int rows;               /* of the page on the screen, for PgUp and PgDn */
    int subject;            /* of the hints */
    HintLevel hint;
    int whys[WHYS_MOST];
    int why_count, why;
    const char *page;       /* of the handbook, or NULL */
    int practice;           /* a mission, or -1 */
    char text[PAGE_BYTES];
} MentorView;

typedef struct {
    int x, y, w, h;
} Pane;

static MentorView view;

/* --- what is on the screen --------------------------------------------------------- */

void mentor_add_subject(MentorBrief *b, Subject s, const char *name)
{
    if (b->subject_count < MENTOR_SUBJECTS) {
        b->subjects[b->subject_count] = s;
        snprintf(b->names[b->subject_count], sizeof b->names[0], "%s", name);
        b->subject_count++;
    }
}

/* The lists that only choose an activity: there is one selected. */
static void listed_brief(MentorBrief *b, Activity a, const char *title)
{
    snprintf(b->title, sizeof b->title, "%s", title);
    mentor_add_subject(b, subject_of(a), title);
}

static void catalog_brief(MentorBrief *b)
{
    const int at = catalog_shown();
    if (at >= 0) {
        listed_brief(b, (Activity){ACTIVITY_PROBLEM, at}, catalog_at(at)->mission.title[i18n_lang()]);
    }
}

static void story_brief(MentorBrief *b)
{
    const int at = story_progress()->selected;
    if (at >= 0 && at < story_count()) {
        listed_brief(b, (Activity){ACTIVITY_CHAPTER, at}, story_at(at)->title[i18n_lang()]);
    }
}

static void fill(const App *app, MentorBrief *b)
{
    memset(b, 0, sizeof *b);
    switch (app->scene) {
    case SCENE_STUDIO: studio_brief(b); break;
    case SCENE_ARENA: arena_brief(b); break;
    case SCENE_MEMORIES: memories_brief(b); break;
    case SCENE_API: drill_brief(b); break;
    case SCENE_CATALOG: catalog_brief(b); break;
    case SCENE_STORY: story_brief(b); break;
    default: break;
    }
}

/* False when there is no activity, or it is not one of the trail's. */
static bool activity_of(const MentorBrief *b, Activity *out)
{
    if (b->subject_count == 0 || b->subjects[0].kind >= ACTIVITY_KINDS) {
        return false;
    }
    *out = (Activity){(ActivityKind)b->subjects[0].kind, b->subjects[0].index};
    return true;
}

const char *mentor_page(const App *app)
{
    static MentorBrief b;
    Activity a;
    fill(app, &b);
    return activity_of(&b, &a) ? topic_page_of(a) : NULL;
}

/* --- the hints ---------------------------------------------------------------------- */

HintLevel mentor_more(Subject s, HintLevel shown)
{
    const HintLevel next = hint_next(shown, level_now());
    ladder_see(s, next);
    return next;
}

static void show_subject(int subject)
{
    const MentorBrief *b = &view.brief;
    view.subject = subject;
    view.hint = b->subject_count > 0 ? ladder_seen(b->subjects[subject]) : HINT_OFF;
    view.scroll = 0;
}

/* --- pages ---------------------------------------------------------------------------- */

typedef struct {
    size_t used;
} Writer;

static void add(Writer *w, const char *text)
{
    const int n = snprintf(view.text + w->used, sizeof view.text - w->used, "%s", text);
    w->used += n > 0 ? (size_t)n : 0;
    w->used = w->used < sizeof view.text ? w->used : sizeof view.text - 1;
}

static void add_named(Writer *w, StrId format, const char *name)
{
    char line[200];
    snprintf(line, sizeof line, tr(format), name);
    add(w, line);
    add(w, "\n");
}

/* What the subject builds on and the player has not practiced. It is only
 * told: nothing is locked, and who already knows it goes on. */
static void add_needs(Writer *w)
{
    const char *needs[TOPIC_NEEDS_MOST];
    char names[200] = "";
    const int n = topic_needs(view.page, needs);
    for (int i = 0; i < n; i++) {
        if (knowledge_of(needs[i]).state < KNOWLEDGE_PRACTICED) {
            text_append(names, sizeof names, names[0] != 0 ? ", " : "");
            text_append(names, sizeof names, handbook_page(handbook_index(needs[i]))->title[i18n_lang()]);
        }
    }
    if (names[0] != 0) {
        char line[400];
        snprintf(line, sizeof line, tr(S_MN_NEEDS), names);
        add(w, line);
        add(w, "\n");
    }
}

/* Where to read about it, and where to try it alone. */
static void add_places(Writer *w)
{
    if (view.page != NULL) {
        add_needs(w);
        add_named(w, S_MN_PAGE_IS, handbook_page(handbook_index(view.page))->title[i18n_lang()]);
    }
    if (view.practice >= 0) {
        add_named(w, S_MN_PRACTICE_IS, mission_at(view.practice)->title[i18n_lang()]);
    }
}

static void write_tasks(void)
{
    Writer w = {0};
    if (view.brief.task_count == 0) {
        add(&w, tr(S_MN_NO_TASKS));
        add(&w, "\n\n");
    } else {
        coach_tasks_page(view.brief.tasks, view.brief.task_count, view.text, sizeof view.text);
        w.used = strlen(view.text);
    }
    add_places(&w);
}

static void write_hint(void)
{
    char text[LADDER_TEXT];
    char title[100];
    const MentorBrief *b = &view.brief;
    const HintLevel next = hint_next(view.hint, level_now());
    Writer w = {0};
    if (b->subject_count == 0) {
        add(&w, tr(S_MN_HINT_NONE));
        return;
    }
    if (b->subject_count > 1) {
        add_named(&w, S_MN_SUBJECTS, b->names[view.subject]);
        add(&w, "\n");
    }
    if (view.hint == HINT_OFF) {
        add(&w, tr(S_MN_HINT_START));
        add(&w, "\n\n");
    } else {
        snprintf(title, sizeof title, "# %d/%d %s\n", (int)view.hint, (int)HINT_PARTIAL, ladder_name(view.hint));
        ladder_text(b->subjects[view.subject], view.hint, text, sizeof text);
        add(&w, title);
        add(&w, text);
        add(&w, "\n\n");
        if (next != HINT_OFF) {
            add_named(&w, S_MN_HINT_MORE, ladder_name(next));
        } else if (view.hint == HINT_PARTIAL) {
            add(&w, tr(S_MN_HINT_END));
            add(&w, "\n");
        } else {
            add_named(&w, S_MN_HINT_LEVEL, level_name(level_now()));
        }
        add(&w, "\n");
    }
    add_places(&w);
}

static void write_why(void)
{
    char line[160], where[260];
    Writer w = {0};
    if (view.why_count == 0) {
        add(&w, tr(S_MN_WHY_NONE));
        return;
    }
    const WhyNote *why = whys_at(view.whys[view.why]);
    add(&w, "# ");
    add(&w, why->question[i18n_lang()]);
    add(&w, "\n");
    const int n = whys_line(why, view.brief.code, line, sizeof line);
    if (n > 0) {
        snprintf(where, sizeof where, tr(S_MN_WHY_LINE), n);
        add(&w, where);
        snprintf(where, sizeof where, "\n  %s\n\n", line);
        add(&w, where);
    }
    add(&w, why->body[i18n_lang()]);
}

static void write_page(void)
{
    view.text[0] = 0;
    switch (view.tab) {
    case MENTOR_TASKS: write_tasks(); break;
    case MENTOR_HINT: write_hint(); break;
    case MENTOR_WHY: write_why(); break;
    default: coach_findings_page(view.brief.found, view.brief.found_count, view.brief.ran, view.text, sizeof view.text); break;
    }
}

/* What R-07 says beside the page. */
static void say(char *out, size_t size)
{
    const MentorBrief *b = &view.brief;
    const CoachTask *next = coach_next(b->tasks, b->task_count);
    if (view.tab == MENTOR_HINT) {
        snprintf(out, size, "%s", tr(S_MN_SAYS_HINT));
    } else if (view.tab == MENTOR_WHY) {
        snprintf(out, size, "%s", tr(S_MN_SAYS_WHY));
    } else if (view.tab == MENTOR_FOUND) {
        snprintf(out, size, "%s", tr(S_MN_SAYS_FOUND));
    } else if (b->task_count == 0) {
        snprintf(out, size, "%s", tr(b->subject_count > 0 ? S_MN_LOST : S_MN_SAYS_FREE));
    } else if (next == NULL || (next->duty != DUTY_REQUIRED && !next->first)) {
        snprintf(out, size, "%s", tr(S_MN_DONE));
    } else {
        snprintf(out, size, tr(S_MN_NEXT), next->text);
    }
}

/* --- opening and keys -------------------------------------------------------------------- */

static void show_tab(MentorTab tab)
{
    view.tab = tab;
    view.scroll = 0;
}

void mentor_open(App *app, MentorTab tab)
{
    Activity a;
    fill(app, &view.brief);
    const bool known = activity_of(&view.brief, &a);
    view.open = true;
    view.page = known ? topic_page_of(a) : NULL;
    view.practice = view.page != NULL && a.kind != ACTIVITY_MISSION ? topic_practice(view.page, a) : -1;
    view.why_count = whys_for(known ? &a : NULL, view.brief.code, view.whys);
    for (int i = 0; i < whys_count() && !known && view.brief.code[0] == 0 && i < WHYS_MOST; i++) {
        view.whys[i] = i; /* nothing open: all of them */
        view.why_count = i + 1;
    }
    view.why = 0;
    show_subject(0);
    show_tab(tab);
    key_discard_text();
}

bool mentor_is_open(void)
{
    return view.open;
}

static void hint_input(App *app)
{
    const MentorBrief *b = &view.brief;
    const int turn = (key_hit(KEY_RIGHT) ? 1 : 0) - (key_hit(KEY_LEFT) ? 1 : 0);
    if (b->subject_count == 0) {
        return;
    }
    if (turn != 0 && !key_alt() && b->subject_count > 1) {
        show_subject((view.subject + turn + b->subject_count) % b->subject_count);
    }
    if (IsKeyPressed(KEY_D) && hint_next(view.hint, level_now()) != HINT_OFF) {
        view.hint = mentor_more(b->subjects[view.subject], view.hint);
        view.scroll = 0;
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (IsKeyPressed(KEY_A)) {
        view.hint = hint_before(view.hint, level_now());
        view.scroll = 0;
        beeper_play(&app->beeper, BEEP_KEY);
    }
}

static void why_input(void)
{
    const int at = view.why + (key_hit(KEY_DOWN) ? 1 : 0) - (key_hit(KEY_UP) ? 1 : 0);
    if (!key_alt() && at != view.why && at >= 0 && at < view.why_count) {
        view.why = at;
        view.scroll = 0;
    }
}

/* The other two pages are only read. */
static void read_input(void)
{
    if (!key_alt()) {
        view.scroll += (key_hit(KEY_DOWN) ? 1 : 0) - (key_hit(KEY_UP) ? 1 : 0);
    }
}

static void close_view(void)
{
    view.open = false;
    key_discard_text();
}

void mentor_input(App *app)
{
    if (key_mentor() || IsKeyPressed(KEY_ESCAPE)) {
        close_view();
        return;
    }
    if (key_f(9)) {
        close_view();
        handbook_open(app, view.page != NULL ? view.page : "programacao");
        return;
    }
    if (key_ctrl() && IsKeyPressed(KEY_O) && view.practice >= 0) {
        close_view();
        studio_practice(app, view.practice);
        return;
    }
    if (key_hit(KEY_TAB)) {
        show_tab((MentorTab)((view.tab + (key_shift() ? MENTOR_TABS - 1 : 1)) % MENTOR_TABS));
        beeper_play(&app->beeper, BEEP_KEY);
    }
    if (view.tab == MENTOR_HINT) {
        hint_input(app);
    }
    if (view.tab == MENTOR_WHY) {
        why_input();
    } else {
        read_input();
    }
    view.scroll += reading_delta(view.rows - 1);
    key_discard_text();
}

/* --- drawing --------------------------------------------------------------------------------- */

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

/* What is open, and how much of it the player is expected to do alone. */
static void draw_title(Grid *g, Style bar)
{
    char title[200];
    Activity a;
    const char *name = view.brief.title;
    const char *tier = activity_of(&view.brief, &a) ? tier_name(tier_of(a)) : "";
    snprintf(title, sizeof title, "%s%s%s%s%s", tr(S_MN_TITLE), name[0] != 0 ? " · " : "", name, tier[0] != 0 ? " · " : "", tier);
    grid_print_n(g, 1, 0, title, g->cols - 2, bar);
}

static void draw_tabs(Grid *g)
{
    static const StrId names[MENTOR_TABS] = {S_MN_TAB_TASKS, S_MN_TAB_HINT, S_MN_TAB_WHY, S_MN_TAB_FOUND};
    int x = 2;
    for (int i = 0; i < MENTOR_TABS; i++) {
        char name[48];
        snprintf(name, sizeof name, " %s ", tr(names[i]));
        x += grid_print(g, x, TOP, name, (int)view.tab == i ? style_of(PAL_BG, PAL_PHOSPHOR, ATTR_NONE) : ink(PAL_DIM)) + 1;
    }
    grid_print(g, x, TOP, "Tab", ink(PAL_DIM));
}

static void draw_speech(Grid *g, bool still, double time)
{
    char line[400];
    const int x = 2 + art_rat_walk_width() + 2;
    art_rat_walk(g, 2, SPEECH + 1, still ? 0 : (int)(time * 2.0), false, ink(PAL_SIGNAL), ink(PAL_AMBER));
    say(line, sizeof line);
    grid_put(g, x - 1, SPEECH + 1, '<', ink(PAL_AMBER));
    grid_pane(g, x, SPEECH - 1, g->cols - x - 2, BODY - SPEECH, "R-07", BOX_SINGLE, ink(PAL_AMBER));
    grid_print_wrapped(g, x + 2, SPEECH, g->cols - x - 6, BODY - SPEECH - 2, line, ink(PAL_SIGNAL));
    grid_unclip(g);
}

static void draw_questions(Grid *g, int w, int h)
{
    const int rows = h - 2;
    const int most = view.why_count > rows ? view.why_count - rows : 0;
    int first = view.why - rows / 2;
    first = first < 0 ? 0 : first < most ? first : most;
    grid_pane(g, 0, BODY - 1, w, h, tr(S_MN_WHY_LIST), BOX_SINGLE, ink(PAL_PHOSPHOR));
    for (int i = first; i < view.why_count && i < first + rows; i++) {
        const Style st = i == view.why ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE) : ink(PAL_PHOSPHOR);
        grid_hline(g, 1, BODY + i - first, w - 2, ' ', st);
        grid_print_n(g, 2, BODY + i - first, whys_at(view.whys[i])->question[i18n_lang()], w - 4, st);
    }
    grid_unclip(g);
}

/* The questions and where the answer goes: beside them, if its drawings fit
 * there, or else below them, across the whole screen. */
static Pane draw_why_panes(Grid *g, int h)
{
    static Split beside, below;
    const int side = g->cols * 2 / 5;
    if (g->cols - side - 4 >= WHYS_COLS) {
        const SplitRow row = split_columns(&beside, 0, g->cols, 0, 2, (SplitPane[]){{side, 24}, {0, 40}});
        draw_questions(g, row.size[0], h);
        split_show(g, &row, BODY - 1, BODY + h - 2);
        return (Pane){row.at[1], BODY - 1, row.size[1], h};
    }
    const SplitRow row = split_lines(&below, BODY - 1, h, 0, 2, (SplitPane[]){{h / 3, 4}, {0, 6}});
    draw_questions(g, g->cols, row.size[0]);
    split_show(g, &row, 0, g->cols - 1);
    return (Pane){0, row.at[1], g->cols, row.size[1]};
}

void mentor_draw(App *app)
{
    Grid *g = &app->grid;
    const Style bar = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    const int h = g->rows - BODY;
    Pane page = {0, BODY - 1, g->cols, h};
    grid_clear(g, ink(PAL_PHOSPHOR));
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    draw_title(g, bar);
    draw_tabs(g);
    draw_speech(g, app->settings.reduce_motion, app->time);
    if (view.tab == MENTOR_WHY) {
        page = draw_why_panes(g, h);
    }
    grid_pane(g, page.x, page.y, page.w, page.h, "", BOX_SINGLE, ink(PAL_PHOSPHOR));
    write_page();
    view.rows = page.h - 2;
    page_view_draw(g, page.x + 2, page.y + 1, page.w - 4, page.h - 2, view.text, &view.scroll);
    grid_unclip(g);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar);
    grid_print_n(g, 1, g->rows - 1, tr(view.tab == MENTOR_HINT ? S_MN_HELP_HINT : view.tab == MENTOR_WHY ? S_MN_HELP_WHY : S_MN_HELP),
                 g->cols - 2, bar);
}
