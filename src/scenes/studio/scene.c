#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app/keys.h"
#include "core/prefs.h"
#include "scenes/editor_view.h"
#include "scenes/scenes.h"
#include "scenes/studio/views.h"

/* RatStudio: the campaign's missions, one file of C each. The player
 * writes, F5 checks the code on many inputs, and the panel beside it
 * shows the mission (default), the memory (F7) or, over everything, the
 * campaign (F6). */

#define SOURCE_MAX 16384
#define PATH_BYTES 512

typedef enum { VIEW_MISSION, VIEW_MEMORY, VIEW_CAMPAIGN } View;

typedef struct {
    bool ready;
    bool persist;
    int mission;
    EditorView ed;
    MissionReport report;
    bool has_report;
    bool edited;       /* the text changed since the report */
    int step;          /* shown by the memory view */
    View view;
    int selected;      /* in the campaign list */
    char status[240];
    Brain brain;
    Farm farm;
} Studio;

static Studio studio;
static char source[SOURCE_MAX];

/* --- files -------------------------------------------------------------------- */

static void mission_file(int mission, char *out, size_t size)
{
    if (mission == 0) {
        snprintf(out, size, "missao1.c"); /* its name since before the campaign */
    } else {
        snprintf(out, size, "missao-%s.c", mission_at(mission)->id);
    }
}

/* Where a data file lives. False with --no-save. */
static bool saved_path(const char *name, char out[PATH_BYTES])
{
    return studio.persist && data_file_path(name, out, PATH_BYTES);
}

static void load_source(void)
{
    char name[64];
    char path[PATH_BYTES];
    mission_file(studio.mission, name, sizeof name);
    FILE *f = saved_path(name, path) ? fopen(path, "rb") : NULL;
    if (f == NULL) {
        buffer_set_text(&studio.ed.buf, mission_at(studio.mission)->starter);
    } else {
        source[fread(source, 1, sizeof source - 1, f)] = 0;
        fclose(f);
        buffer_set_text(&studio.ed.buf, source);
    }
    studio.ed.buf.undo_len = 0;
    studio.ed.top = studio.ed.left = studio.ed.mark = 0;
}

static void save_source(void)
{
    char name[64];
    char path[PATH_BYTES];
    mission_file(studio.mission, name, sizeof name);
    if (!saved_path(name, path)) {
        return;
    }
    bool fits = buffer_get_text(&studio.ed.buf, source, sizeof source) < sizeof source;
    FILE *f = fits ? fopen(path, "wb") : NULL;
    bool ok = f != NULL && fwrite(source, 1, strlen(source), f) == strlen(source);
    if (f != NULL) {
        ok = fclose(f) == 0 && ok;
    }
    snprintf(studio.status, sizeof studio.status, tr(ok ? S_STUDIO_SAVED : S_STUDIO_SAVE_FAIL), name);
}

static void save_progress(void)
{
    char path[PATH_BYTES];
    if (saved_path("fazenda.dat", path)) {
        farm_save(path, &studio.farm);
    }
    if (saved_path("campanha.dat", path)) {
        studio.brain.last = studio.mission;
        brain_save(path, &studio.brain);
    }
}

static void load_progress(void)
{
    char path[PATH_BYTES];
    if (saved_path("fazenda.dat", path)) {
        farm_load(path, &studio.farm);
    }
    if (saved_path("campanha.dat", path)) {
        brain_load(path, &studio.brain);
    }
}

/* --- missions ----------------------------------------------------------------- */

static void open_mission(int mission)
{
    studio.mission = mission;
    studio.selected = mission;
    studio.has_report = false;
    studio.step = 0;
    load_source();
    snprintf(studio.status, sizeof studio.status, tr(S_STUDIO_OPENED), mission + 1, mission_at(mission)->title[i18n_lang()]);
}

static void switch_mission(int mission)
{
    if (mission != studio.mission) {
        save_source();
        open_mission(mission);
        save_progress();
    }
    studio.view = VIEW_MISSION;
}

static void reward(App *app)
{
    const Mission *m = mission_at(studio.mission);
    int yield = farm_yield(studio.report.steps, m->par);
    int gained = farm_record(&studio.farm, studio.mission, yield, (long long)time(NULL));
    beeper_play(&app->beeper, BEEP_TICK);
    snprintf(studio.status, sizeof studio.status, "%s", tr(gained > 0 ? S_STUDIO_PASS : S_STUDIO_DAILY));
}

static void run_mission(App *app)
{
    buffer_get_text(&studio.ed.buf, source, sizeof source);
    mission_check(mission_at(studio.mission), source, &studio.report);
    studio.has_report = true;
    studio.edited = false;
    brain_record(&studio.brain, studio.mission, &studio.report);
    if (studio.report.status == MISSION_PASSED) {
        studio.step = 0;
        reward(app);
    } else {
        /* a failure is worth seeing where it happened */
        bool stopped = studio.report.status == MISSION_VM_ERROR || studio.report.status == MISSION_LEAKED;
        int last = memory_steps(&studio.report) - 1;
        studio.step = stopped && last > 0 ? last : 0;
        beeper_play(&app->beeper, BEEP_FAULT);
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_FAIL));
    }
    save_progress();
}

/* --- scene -------------------------------------------------------------------- */

/* Opens as the command line asks: a mission, a view, a step. */
static void apply_start(App *app)
{
    const StartOptions *o = &app->start;
    int asked = o->mission != NULL ? mission_find(o->mission) : -1;
    open_mission(asked >= 0 ? asked : studio.brain.last);
    if (o->studio_step >= 0) {
        run_mission(app);
        int last = memory_steps(&studio.report) - 1;
        studio.step = last < 0 ? 0 : o->studio_step < last ? o->studio_step : last;
    } else if (asked < 0) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_READY));
    }
    studio.view = (View)o->studio_view;
}

void studio_enter(App *app)
{
    if (!studio.ready) {
        if (!editor_view_init(&studio.ed)) {
            return;
        }
        studio.persist = !app->start.no_save;
        studio.ready = true;
        load_progress();
        apply_start(app);
    }
    /* the farm keeps producing while the player is elsewhere */
    int gained = farm_collect(&studio.farm, (long long)time(NULL));
    if (gained > 0) {
        snprintf(studio.status, sizeof studio.status, tr(S_FARM_IDLE), gained);
    }
}

void studio_leave(App *app)
{
    (void)app;
    if (studio.ready) {
        save_source();
        farm_collect(&studio.farm, (long long)time(NULL));
        save_progress();
    }
}

/* --- input -------------------------------------------------------------------- */

static void campaign_input(void)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_F6)) {
        studio.view = VIEW_MISSION;
    } else if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        switch_mission(studio.selected);
    } else if (key_hit(KEY_UP) && studio.selected > 0) {
        studio.selected--;
    } else if (key_hit(KEY_DOWN) && studio.selected < mission_count() - 1) {
        studio.selected++;
    }
    key_discard_text();
}

static void step_input(void)
{
    int last = memory_steps(studio.has_report ? &studio.report : NULL) - 1;
    if (key_hit(KEY_PAGE_DOWN) && studio.step < last) {
        studio.step++;
    }
    if (key_hit(KEY_PAGE_UP) && studio.step > 0) {
        studio.step--;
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
    (void)dt;
    if (!studio.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (studio.view == VIEW_CAMPAIGN) {
        campaign_input();
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (IsKeyPressed(KEY_F5)) {
        run_mission(app);
    }
    if (IsKeyPressed(KEY_F6)) {
        studio.selected = studio.mission;
        studio.view = VIEW_CAMPAIGN;
        return;
    }
    if (IsKeyPressed(KEY_F7)) {
        studio.view = studio.view == VIEW_MEMORY ? VIEW_MISSION : VIEW_MEMORY;
    }
    if (key_ctrl() && IsKeyPressed(KEY_S)) {
        save_source();
    }
    step_input();
    if (editor_view_input(&studio.ed, app)) {
        studio.edited = true;
    }
    mark_step();
    editor_view_follow(&studio.ed, STUDIO_H - 2, EDITOR_W - 2 - EDITOR_GUTTER);
}

/* --- drawing ------------------------------------------------------------------ */

static void draw_bars(Grid *g)
{
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, SCREEN_COLS, ' ', bar);
    grid_print(g, 1, 0, tr(S_WIN_STUDIO), bar);
    grid_print_n(g, 1, SCREEN_ROWS - 3, studio.status, SCREEN_COLS - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    grid_hline(g, 0, SCREEN_ROWS - 1, SCREEN_COLS, ' ', bar_dim);
    StrId help = studio.view == VIEW_CAMPAIGN ? S_STUDIO_HELP_LIST : S_STUDIO_HELP;
    grid_print_n(g, 1, SCREEN_ROWS - 1, tr(help), SCREEN_COLS - 2, bar_dim);
}

static void draw_editor(Grid *g)
{
    static const char *const api[] = {"ler", "malloc", "calloc", "free", "NULL"};
    char name[64];
    char title[96];
    mission_file(studio.mission, name, sizeof name);
    snprintf(title, sizeof title, tr(S_WIN_EDITOR), name);
    editor_view_draw(&studio.ed, g, 0, STUDIO_Y, EDITOR_W, STUDIO_H, title, true, api, (int)(sizeof api / sizeof api[0]));
}

void studio_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    if (!studio.ready) {
        grid_print(g, 2, 2, "RatStudio: sem memória para o editor.", style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
        return;
    }
    PanelData data = {studio.mission, studio.has_report ? &studio.report : NULL, studio.step, &studio.brain, &studio.farm};
    if (studio.view == VIEW_CAMPAIGN) {
        campaign_view_draw(g, &studio.brain, studio.selected, studio.mission);
    } else {
        draw_editor(g);
        (studio.view == VIEW_MEMORY ? memory_view_draw : panel_draw)(g, &data);
    }
    draw_bars(g);
}
