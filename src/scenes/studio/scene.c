#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app/keys.h"
#include "arena/breaks.h"
#include "arena/word_help.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/files.h"
#include "core/progress.h"
#include "core/trail.h"
#include "core/saves.h"
#include "core/starters.h"
#include "scenes/editor_view.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "scenes/studio/views.h"
#include "term/utf8.h"

/* RatStudio: the campaign's missions, one file of C each. The player
 * writes, F5 checks the code on many inputs, and the panel beside it
 * shows the mission (default), the memory (F7), R-07's explanation
 * (Ctrl+E, and by itself after a pass) or, over everything, the campaign
 * (F6). */

#define SOURCE_MAX 16384
#define PATH_BYTES 700
#define CHECK_AFTER 0.8   /* seconds without typing */

typedef enum { VIEW_MISSION, VIEW_MEMORY, VIEW_CAMPAIGN, VIEW_LESSON } View;

typedef struct {
    bool ready;
    int mission;
    int catalog_idx;   /* >= 0 when solving a Catalog CP problem */
    EditorView ed;
    MissionReport report;
    bool has_report;
    bool edited;       /* the text changed since the report */
    bool unsaved;      /* the last attempt to save failed */
    int step;          /* shown by the memory view */
    View view;
    bool focus;        /* the editor takes the whole screen */
    int selected;      /* in the campaign list */
    char status[240];
    bool unchecked;    /* the text changed and was not compiled yet */
    double idle;       /* seconds since the last change */
    VmDiag mistake;    /* what the compiler says about line ed.error */
    Breaks points;
    int lines[BREAKS_MAX];
    int gained;
    Farm farm;
} Studio;

static Studio studio;
static char source[SOURCE_MAX];
static SplitDrag studio_split;
static Lang studio_lang;

int studio_panel_w(const Grid *g)
{
    int max_w = g->cols - 36;
    if (max_w < 28) max_w = 28;
    return split_resolve(&studio_split, PANEL_W_DEFAULT, 28, max_w);
}

static const KnownWord studio_base[] = {
    {"ler", "ler()", HL_API},
    {"malloc", "malloc(bytes)", HL_API},
    {"calloc", "calloc(n, bytes)", HL_API},
    {"free", "free(p)", HL_API},
    {"NULL", NULL, HL_API},
};
static KnownWord studio_words[6]; /* the base words and the mission's function */

/* The words the editor knows: the studio's own, plus the function the
 * mission asks for, so its name stands out in the code. */
static int set_words(const Mission *m)
{
    return complete_words_goal(studio_base, (int)(sizeof studio_base / sizeof studio_base[0]),
                               m != NULL ? m->function : NULL, studio_words);
}

/* --- files -------------------------------------------------------------------- */

static const Mission *active_mission(void)
{
    return studio.catalog_idx >= 0 ? &catalog_at(studio.catalog_idx)->mission : mission_at(studio.mission);
}

static void active_file_name(char *out, size_t size)
{
    if (studio.catalog_idx >= 0) {
        catalog_file_name(studio.catalog_idx, out, size);
    } else {
        mission_file_name(studio.mission, out, size);
    }
}

static const char *active_starter_for(Lang lang)
{
    if (studio.catalog_idx >= 0) {
        return catalog_at(studio.catalog_idx)->starter_lang[lang];
    }
    return mission_starter(mission_at(studio.mission), lang);
}

static const char *active_starter(void)
{
    return active_starter_for(i18n_lang());
}

static void load_source(void)
{
    char name[64];
    char path[PATH_BYTES];
    active_file_name(name, sizeof name);
    bool saved = save_file_path(name, path, sizeof path) && file_read_or_backup(path, source, sizeof source) &&
                 !starter_outdated(source);
    buffer_set_text(&studio.ed.buf, saved ? source : active_starter());
    studio.ed.scrolled = studio.ed.clicked = studio.ed.dragging = false;
    studio.ed.top = studio.ed.mark = studio.ed.error = 0;
    studio.ed.suggesting = false;
    studio.unchecked = true;
}

/* The text of the editor goes to source. False if it does not fit: half a
 * program must be neither saved nor run. */
static bool take_source(void)
{
    if (buffer_get_text(&studio.ed.buf, source, sizeof source) < sizeof source) {
        return true;
    }
    studio.unsaved = true;
    snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_TOO_BIG));
    return false;
}

static bool save_source(bool quiet)
{
    char name[64];
    char path[PATH_BYTES];
    active_file_name(name, sizeof name);
    if (!save_file_path(name, path, sizeof path)) {
        return true; /* playing without saves */
    }
    if (!take_source()) {
        return false;
    }
    studio.unsaved = !file_write(path, source);
    if (studio.unsaved) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_SAVE_FAIL));
    } else if (!quiet) {
        snprintf(studio.status, sizeof studio.status, tr(S_STUDIO_SAVED), name);
    }
    return !studio.unsaved;
}

static void save_progress(void)
{
    char path[PATH_BYTES];
    if (save_file_path("fazenda.dat", path, sizeof path)) {
        farm_save(path, &studio.farm);
    }
    progress()->last = studio.mission;
    progress_save();
}

static void load_farm(void)
{
    char path[PATH_BYTES];
    int from = 0;
    if (save_file_path("fazenda.dat", path, sizeof path) && farm_load_from(path, &studio.farm, &from) && from > 0) {
        saves_note_recovery();
    }
}

/* --- missions ----------------------------------------------------------------- */

static void open_mission(int mission)
{
    studio.mission = mission;
    studio.catalog_idx = -1;
    studio.ed.word_count = set_words(mission_at(mission));
    studio.points.count = studio.ed.break_count = 0;
    studio.ed.breaks = studio.lines;
    studio.has_report = false;
    studio.edited = false;
    studio.unsaved = false;
    studio.step = 0;
    load_source();
    snprintf(studio.status, sizeof studio.status, tr(S_STUDIO_OPENED), mission + 1, mission_at(mission)->title[i18n_lang()]);
}

static void open_catalog_problem(int idx)
{
    if (idx < 0 || idx >= catalog_count()) idx = 0;
    studio.catalog_idx = idx;
    catalog_set_active(idx);
    const Mission *m = &catalog_at(idx)->mission;
    studio.ed.word_count = set_words(m);
    studio.points.count = studio.ed.break_count = 0;
    studio.ed.breaks = studio.lines;
    studio.has_report = false;
    studio.edited = false;
    studio.unsaved = false;
    studio.step = 0;
    studio.view = VIEW_MISSION;
    load_source();
    snprintf(studio.status, sizeof studio.status, "%s · %s", tr(S_CAT_ACH_WIN), m->title[i18n_lang()]);
}

/* Switching throws the editor's text away, so a mission that cannot be
 * saved needs to be left twice. */
static void switch_mission(int mission)
{
    static int insisted = -1;
    if (mission != studio.mission) {
        if (!save_source(true) && insisted != mission) {
            insisted = mission;
            studio.view = VIEW_MISSION;
            snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_LEAVE_UNSAVED));
            return;
        }
        insisted = -1;
        open_mission(mission);
        save_progress();
    }
    studio.view = VIEW_MISSION;
}

/* Opens a stage of the trail: a mission here, or a field in the Arena. */
static void open_stage(App *app, int stage)
{
    Stage s = trail_at(stage);
    if (s.kind == STAGE_MISSION) {
        switch_mission(s.index);
    } else {
        arena_open_field(app, s.index);
    }
}

static void next_stage(App *app)
{
    if (studio.catalog_idx >= 0) {
        save_source(true);
        open_catalog_problem((studio.catalog_idx + 1) % catalog_count());
        return;
    }
    const TutorialStep *asked = tutorial_step(&app->tutorial);
    if (asked != NULL && asked->done == TE_ENTER_ARENA) {
        app->next_scene = SCENE_ARENA;
        return;
    }
    if (tour_holds(app)) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_TU_HOLDS));
        return;
    }
    int next = trail_of(STAGE_MISSION, studio.mission) + 1;
    if (next < trail_count()) {
        open_stage(app, next);
    } else {
        studio.view = VIEW_CAMPAIGN;
    }
}

static void start_over(void)
{
    buffer_select_all(&studio.ed.buf);
    if (buffer_insert_text(&studio.ed.buf, active_starter())) {
        buffer_move_to(&studio.ed.buf, (TextPos){0, 0}, false);
        studio.edited = studio.unchecked = true;
        studio.has_report = false;
        studio.points.count = studio.ed.break_count = 0;
        studio.step = studio.ed.error = 0;
        studio.view = VIEW_MISSION;
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_RESET));
    }
}

static void reward(App *app)
{
    if (studio.catalog_idx >= 0) {
        CatalogProgress *cp = catalog_progress();
        unsigned newly = catalog_record_pass(cp, studio.catalog_idx, studio.report.steps);
        studio.gained = 0;
        beeper_play(&app->beeper, BEEP_SEAL);
        if (newly != 0) {
            for (int i = 0; i < catalog_achievement_count(); i++) {
                if (newly & (1u << i)) {
                    snprintf(studio.status, sizeof studio.status, tr(S_CAT_ACH_NEW),
                             catalog_achievement_at(i)->title[i18n_lang()]);
                    return;
                }
            }
        }
        snprintf(studio.status, sizeof studio.status, tr(S_CAT_AC_BANNER),
                 studio.report.cases, studio.report.planned, studio.report.steps,
                 active_mission()->par,
                 catalog_achievement_unlocked_count(cp), catalog_achievement_count());
        return;
    }
    const Mission *m = mission_at(studio.mission);
    int yield = farm_yield(studio.report.steps, m->par);
    int gained = farm_record(&studio.farm, studio.mission, yield, (long long)time(NULL));
    studio.gained = gained;
    beeper_play(&app->beeper, BEEP_SEAL);
    snprintf(studio.status, sizeof studio.status, "%s", 
             tr(app->tutorial.on ? S_TU_PASS : gained > 0 ? S_STUDIO_PASS : S_STUDIO_DAILY));
}

/* A moment after the typing stops: saves, and marks a mistake before
 * the player has to run to find it. */
static void check_source(void)
{
    const Mission *m = active_mission();
    studio.unchecked = false;
    save_source(true);
    if (!take_source()) {
        return;
    }
    studio.ed.error = mission_compiles(m, source, &studio.mistake) ? 0 : studio.mistake.line;
    studio.ed.related_line = studio.mistake.related_line;
}

static TutorialEvent failure_event(Mistake kind)
{
    return kind == MISTAKE_SYNTAX   ? TE_FAIL_SYNTAX
           : kind == MISTAKE_LOGIC  ? TE_FAIL_OUTPUT
           : kind == MISTAKE_FORMAT ? TE_FAIL_FORMAT
                                    : TE_FAIL_OTHER;
}

static void toggle_point(void)
{
    int line = studio.ed.buf.row + 1;
    int before = studio.points.count;
    if (!breaks_toggle(&studio.points, "", line)) {
        snprintf(studio.status, sizeof studio.status, tr(S_AR_BREAKS_FULL), BREAKS_MAX);
        return;
    }
    studio.ed.break_count = breaks_in(&studio.points, "", studio.lines);
    snprintf(studio.status, sizeof studio.status, tr(studio.points.count > before ? S_STUDIO_MARK : S_STUDIO_UNMARK), line);
}

static void jump_point(int from, bool backward)
{
    if (!studio.has_report || studio.edited) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_RUN_AGAIN));
        return;
    }
    const VmResult *vm = &studio.report.vm;
    int at = breaks_trace(vm, studio.lines, studio.ed.break_count, from, backward);
    if (at < 0) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(!backward && vm->trace_truncated ? S_STUDIO_SHORT : S_STUDIO_NO_HIT));
        return;
    }
    studio.step = at;
    studio.focus = false;
    studio.view = VIEW_MEMORY;
    int line = vm->trace[at].line;
    buffer_move_to(&studio.ed.buf, (TextPos){line - 1, 0}, false);
    studio.ed.suggesting = false;
    snprintf(studio.status, sizeof studio.status, tr(S_STUDIO_HIT), line, at + 1, vm->trace_count);
}

static void run_mission(App *app)
{
    tutorial_event(&app->tutorial, TE_RUN);
    if (!take_source()) {
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    mission_check(active_mission(), source, &studio.report);
    studio.has_report = true;
    studio.edited = false;
    if (studio.catalog_idx < 0) {
        brain_record(progress(), studio.mission, &studio.report);
    }
    bool passed = studio.report.status == MISSION_PASSED;
    tutorial_event(&app->tutorial, passed ? TE_PASS : failure_event(mission_mistake(&studio.report)));
    check_source();
    if (passed) {
        studio.step = 0;
        if (studio.catalog_idx < 0) {
            studio.view = studio.view == VIEW_MISSION ? VIEW_LESSON : studio.view; /* why it worked */
        }
        reward(app);
    } else {
        studio.view = studio.view == VIEW_LESSON ? VIEW_MISSION : studio.view;
        /* a failure is worth seeing where it happened */
        bool stopped = studio.report.status == MISSION_VM_ERROR || studio.report.status == MISSION_LEAKED;
        int last = memory_steps(&studio.report) - 1;
        studio.step = stopped && last > 0 ? last : 0;
        beeper_play(&app->beeper, BEEP_FAULT);
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_FAIL));
    }
    if (studio.points.count && !app->tutorial.on && studio.report.vm.trace_count) {
        jump_point(-1, false);
    }
    if (studio.catalog_idx < 0) {
        save_progress();
    }
}

/* --- scene -------------------------------------------------------------------- */

/* Opens as the command line asks: a mission, a view, a step. */
static void apply_start(App *app)
{
    const StartOptions *o = &app->start;
    int asked = o->mission != NULL ? mission_find(o->mission) : -1;
    open_mission(asked >= 0 ? asked : progress()->last);
    if (o->studio_step >= 0) {
        run_mission(app);
        int last = memory_steps(&studio.report) - 1;
        studio.step = last < 0 ? 0 : o->studio_step < last ? o->studio_step : last;
    } else if (asked < 0) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_READY));
    }
    studio.view = (View)o->studio_view;
    app->start.studio_view = VIEW_MISSION;
}

void studio_enter(App *app)
{
    studio_lang = i18n_lang();
    if (!studio.ready) {
        if (!editor_view_init(&studio.ed, studio_words, set_words(NULL))) {
            return;
        }
        studio.ready = true;
        studio.catalog_idx = -1;
        load_farm();
        if (catalog_active() >= 0) {
            open_catalog_problem(catalog_active());
        } else {
            apply_start(app);
        }
    } else if (catalog_active() >= 0 && studio.catalog_idx != catalog_active()) {
        open_catalog_problem(catalog_active());
    } else if (catalog_active() < 0 && studio.catalog_idx >= 0) {
        open_mission(studio.mission);
    }
    /* the farm keeps producing while the player is elsewhere */
    int gained = farm_collect(&studio.farm, (long long)time(NULL));
    if (gained > 0 && studio.catalog_idx < 0) {
        snprintf(studio.status, sizeof studio.status, tr(S_FARM_IDLE), gained);
    }
}

const char *studio_hint(void)
{
    if (!studio.ready) return NULL;
    if (studio.catalog_idx >= 0) {
        return catalog_at(studio.catalog_idx)->mission.hint[i18n_lang()];
    }
    bool open = progress()->missions[studio.mission].passes == 0;
    return open && level_rules(level_now())->hints ? mission_at(studio.mission)->hint[i18n_lang()] : NULL;
}

/* Only writes down what to open: the scene may not exist yet. */
void studio_open_mission(App *app, int mission)
{
    catalog_set_active(-1);
    if (studio.ready) {
        switch_mission(mission);
    } else {
        progress()->last = mission;
    }
    app->next_scene = SCENE_STUDIO;
}

void studio_open_trail(App *app, int stage)
{
    catalog_set_active(-1);
    app->next_scene = SCENE_STUDIO;
    app->start.studio_view = VIEW_CAMPAIGN; /* if this is the first visit */
    studio.view = VIEW_CAMPAIGN;
    studio.selected = stage;
}

void studio_open_catalog(App *app, int problem)
{
    catalog_set_active(problem);
    if (studio.ready) {
        save_source(true);
        open_catalog_problem(problem);
    }
    app->next_scene = SCENE_STUDIO;
}

void studio_reset(void)
{
    editor_view_free(&studio.ed);
    memset(&studio, 0, sizeof studio);
    studio.catalog_idx = -1;
}

void studio_leave(App *app)
{
    (void)app;
    if (studio.ready) {
        save_source(true);
        farm_collect(&studio.farm, (long long)time(NULL));
        save_progress();
    }
}

/* --- input -------------------------------------------------------------------- */

static void campaign_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE) || key_f(6)) {
        studio.view = VIEW_MISSION;
    } else if (key_enter()) {
        studio.view = VIEW_MISSION;
        if (tour_holds(app)) {
            snprintf(studio.status, sizeof studio.status, "%s", tr(S_TU_HOLDS));
        } else {
            open_stage(app, studio.selected);
        }
    } else if (key_hit(KEY_UP) && studio.selected > 0) {
        studio.selected--;
    } else if (key_hit(KEY_DOWN) && studio.selected < trail_count() - 1) {
        studio.selected++;
    }
    key_discard_text();
}

static void step_input(App *app)
{
    if (studio.edited) return;
    int last = memory_steps(studio.has_report ? &studio.report : NULL) - 1;
    int step = studio.step + key_page();
    if (step != studio.step && step >= 0 && step <= last) {
        studio.step = step;
        if (studio.view == VIEW_MEMORY && !studio.edited) {
            memory_line(&studio.report, step, studio.status, sizeof studio.status);
        }
        tutorial_event(&app->tutorial, TE_STEP);
    }
}

static void show_trail(void)
{
    studio.selected = trail_of(STAGE_MISSION, studio.mission);
    studio.view = VIEW_CAMPAIGN;
}

/* What shows beside the editor brings the panel back. */
static void show(View view)
{
    studio.view = view;
    studio.focus = false;
}

/* The keys that are not the editor's. Returns false if the scene or the
 * view changed and the frame is over. */
static bool command_input(App *app)
{
    if (IsKeyPressed(KEY_ESCAPE) && !editor_view_escape(&studio.ed)) {
        if (studio.focus) {
            studio.focus = false;
            return true;
        }
        app->next_scene = studio.catalog_idx >= 0 ? SCENE_CATALOG : SCENE_DESK;
        return false;
    }
    if (key_focus()) {
        studio.focus = !studio.focus;
    }
    if (key_run()) {
        studio.focus = false; /* the answer is beside the code */
        run_mission(app);
    }
    if (key_f(6)) {
        show_trail();
        return false;
    }
    if (key_f(7)) {
        show(studio.view == VIEW_MEMORY && !studio.focus ? VIEW_MISSION : VIEW_MEMORY);
        tutorial_event(&app->tutorial, TE_MEMORY);
    }
    if (key_f(8)) {
        studio.focus = false;
        next_stage(app);
        return false;
    }
    if (key_ctrl() && IsKeyPressed(KEY_E)) {
        show(studio.view == VIEW_LESSON && !studio.focus ? VIEW_MISSION : VIEW_LESSON);
        tutorial_event(&app->tutorial, TE_EXPLAIN);
    }
    if (key_ctrl() && IsKeyPressed(KEY_S)) {
        save_source(false);
    }
    if (key_ctrl() && IsKeyPressed(KEY_B)) {
        toggle_point();
        tutorial_event(&app->tutorial, TE_BREAKPOINT);
    }
    if (key_ctrl() && IsKeyPressed(KEY_J)) jump_point(studio.step, key_shift());
    if (key_ctrl() && IsKeyPressed(KEY_R)) {
        start_over();
    }
    return true;
}

/* Where the editor goes: beside the panel, or alone on the screen. */
typedef struct {
    int y, w, h;
} EditorBox;

static EditorBox editor_box(const App *app)
{
    int y = studio.focus ? 0 : STUDIO_Y;
    const Grid *g = &app->grid;
    int bottom = g->rows - (studio.focus ? 2 : 3);
    return (EditorBox){y, studio.focus ? g->cols : panel_x(g), tutorial_floor(&app->tutorial, AT_STUDIO, bottom) - y};
}

static void editor_input(App *app, double dt)
{
    int before = buffer_line_count(&studio.ed.buf);
    int row = studio.ed.buf.row;
    int did = editor_view_input(&studio.ed, app);
    if (did != 0) {
        int top = studio.ed.buf.row < row ? studio.ed.buf.row : row;
        breaks_shift(&studio.points, "", top + 1, buffer_line_count(&studio.ed.buf) - before);
        studio.ed.break_count = breaks_in(&studio.points, "", studio.lines);
        if (studio.has_report && !studio.edited) {
            snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_CHANGED));
        }
        studio.edited = studio.unchecked = true;
        studio.ed.error = 0;
        studio.idle = 0.0;
    }
    if ((did & EDIT_COMPLETED) != 0) {
        tutorial_event(&app->tutorial, TE_COMPLETE);
    }
    studio.idle += dt;
    if (studio.unchecked && studio.idle > CHECK_AFTER) {
        check_source();
    }
}

/* Marks the line of the step shown, when it is in the player's file and
 * the code is still the one that ran. */
static void mark_step(void)
{
    const VmSnapshot *snap = memory_snapshot(studio.has_report ? &studio.report : NULL, studio.step);
    studio.ed.mark = snap != NULL && snap->file == 0 && !studio.edited ? snap->line : 0;
}

void studio_update(App *app, double dt)
{
    if (!studio.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (studio_lang != i18n_lang()) {
        Lang prev = studio_lang;
        studio_lang = i18n_lang();
        if (take_source() && strcmp(source, active_starter_for(prev)) == 0) {
            buffer_set_text(&studio.ed.buf, active_starter_for(studio_lang));
            studio.unchecked = true;
        }
    }
    if (!studio.focus) {
        const Grid *g = &app->grid;
        int max_w = g->cols - 36;
        if (split_v_update(&studio_split, &app->pointer, g->cols, panel_x(g),
                           STUDIO_Y, STUDIO_Y + studio_height(g) - 1,
                           28, max_w < 28 ? 28 : max_w, true)) {
            return;
        }
    }
    if (studio.view == VIEW_CAMPAIGN) {
        campaign_input(app);
        return;
    }
    if (!command_input(app)) {
        return;
    }
    step_input(app);
    editor_input(app, dt);
    mark_step();
    EditorBox box = editor_box(app);
    editor_view_follow(&studio.ed, box.h - 2, box.w - 2 - EDITOR_GUTTER);
}

/* --- drawing ------------------------------------------------------------------ */

/* The word under the cursor, if it is one the RatStudio does not have. */
static bool studio_notice(char *out, size_t size)
{
    return studio.view == VIEW_MISSION &&
           word_notice(&studio.ed.buf, studio.ed.words, studio.ed.word_count, WORD_PLACE_STUDIO, 0, out, size);
}

/* What the compiler says of the text being typed, why a word is not here,
 * or the last message. An error on the cursor's line gives way to the
 * notice: it is usually about the same word, told better. */
static void draw_message(Grid *g, int y)
{
    char notice[300];
    const bool told = studio_notice(notice, sizeof notice);
    if (studio.ed.error > 0 && !(told && studio.ed.error == studio.ed.buf.row + 1)) {
        char line[VM_MSG_BYTES + 32];
        snprintf(line, sizeof line, tr(S_STUDIO_LINT), studio.mistake.line, studio.mistake.msg);
        grid_print_n(g, 1, y, line, g->cols - 2, style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
    } else if (told) {
        grid_print_n(g, 1, y, notice, g->cols - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    } else {
        grid_print_n(g, 1, y, studio.status, g->cols - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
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
    if (studio.view != VIEW_MISSION || studio.ed.error || (studio.has_report && !studio.edited)) return;
    const char *line = buffer_line(&studio.ed.buf, studio.ed.buf.row);
    if (strstr(line, "//")) return;
    char signature[96] = "";
    const KnownWord *call = complete_call_at(&studio.ed.buf, studio.ed.words, studio.ed.word_count);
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

static void draw_bars(Grid *g)
{
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_WIN_STUDIO), bar);
    grid_print(g, g->cols - 11, 0, tr(S_KEY_HANDBOOK), bar_dim);
    if (studio.unsaved) {
        grid_print(g, g->cols - 25, 0, tr(S_UNSAVED), style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
    }
    if (studio.view != VIEW_CAMPAIGN) {
        char points[144];
        int n = snprintf(points, sizeof points, tr(S_STUDIO_POINTS), studio.ed.break_count);
        for (int i = 0; i < studio.ed.break_count && n >= 0 && n < (int)sizeof points; i++) {
            n += snprintf(points + n, sizeof points - (size_t)n, " %d", studio.lines[i]);
        }
        grid_print_n(g, 14, 0, points, g->cols - 40, bar_dim);
        grid_print_n(g, 1, 1, tr(studio.view == VIEW_MEMORY ? S_STUDIO_DEBUG : S_STUDIO_CLEAR), g->cols - 2,
                     style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
        if (studio.has_report && !studio.edited && studio.report.status == MISSION_PASSED) {
            char text[192];
            if (studio.catalog_idx >= 0) {
                const CatalogProgress *cp = catalog_progress();
                snprintf(text, sizeof text, tr(S_CAT_AC_BANNER),
                         studio.report.cases, studio.report.planned, studio.report.steps,
                         active_mission()->par,
                         catalog_achievement_unlocked_count(cp), catalog_achievement_count());
            } else {
                snprintf(text, sizeof text, tr(S_STUDIO_DONE), studio.report.cases, studio.report.planned, studio.report.steps,
                         mission_at(studio.mission)->par, studio.gained);
            }
            grid_print_n(g, 1, g->rows - 2, text, g->cols - 2, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
        }
    }
    draw_example(g);
    draw_message(g, g->rows - 3);
    draw_help_bar(g, studio.view == VIEW_CAMPAIGN ? S_STUDIO_HELP_LIST : S_STUDIO_HELP);
}

static void draw_editor(const App *app, Grid *g)
{
    char name[64];
    char title[96];
    active_file_name(name, sizeof name);
    EditorBox box = editor_box(app);
    snprintf(title, sizeof title, box.w < 60 ? "RatVM · %s" : tr(S_WIN_EDITOR), name);
    editor_view_draw(&studio.ed, g, 0, box.y, box.w, box.h, title, true);
}

void studio_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    if (!studio.ready) {
        grid_print(g, 2, 2, "RatStudio: sem memória para o editor.", style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
        return;
    }
    PanelData data = {studio.mission, studio.catalog_idx, studio.has_report ? &studio.report : NULL, studio.step, progress(), &studio.farm,
                      studio.edited, app->tutorial.on};
    if (studio.view == VIEW_CAMPAIGN) {
        campaign_view_draw(g, progress(), studio.selected, trail_of(STAGE_MISSION, studio.mission));
    } else if (studio.focus) {
        draw_editor(app, g);
        draw_message(g, g->rows - 2);
        draw_help_bar(g, S_STUDIO_FOCUS);
        return;
    } else {
        draw_editor(app, g);
        (studio.view == VIEW_MEMORY   ? memory_view_draw
         : studio.view == VIEW_LESSON ? lesson_view_draw
                                      : panel_draw)(g, &data);
    }
    if (!studio.focus) {
        split_v_draw(&studio_split, g, panel_x(g), STUDIO_Y, STUDIO_Y + studio_height(g) - 1);
    }
    draw_bars(g);
}
