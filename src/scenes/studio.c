#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app/keys.h"
#include "core/buffer.h"
#include "core/farm.h"
#include "core/i18n.h"
#include "core/mission.h"
#include "core/prefs.h"
#include "scenes/editor_view.h"
#include "scenes/scenes.h"
#include "term/utf8.h"

/* RatStudio: the editor where the player writes C, runs the mission and
 * sees the RatVM's answer. Keys: F5 run, Ctrl+S save, Ctrl+Z undo,
 * ESC back to the desk. */

#define EDITOR_X 0
#define EDITOR_Y 2
#define EDITOR_W 60
#define EDITOR_H 25
#define PANEL_X 60
#define PANEL_W 40
#define SOURCE_MAX 8192

typedef struct {
    bool ready;
    EditorView ed;
    char status[240];
    MissionReport report;
    bool has_report;
    int mem_step;  /* step shown by the memory panel */
    Farm farm;
    char save_path[512];
    char farm_path[512];
} Studio;

static Studio studio;
static char source[SOURCE_MAX];

static bool load_source(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    size_t n = fread(source, 1, SOURCE_MAX - 1, f);
    source[n] = 0;
    fclose(f);
    return buffer_set_text(&studio.ed.buf, source);
}

/* The farm keeps producing while the player is in any scene, so it is
 * collected on every visit and on every exit. */
static void farm_visit(bool show_gain)
{
    int gained = farm_collect(&studio.farm, (long long)time(NULL));
    if (studio.farm_path[0] != 0) {
        farm_save(studio.farm_path, &studio.farm);
    }
    if (show_gain && gained > 0) {
        snprintf(studio.status, sizeof studio.status, tr(S_FARM_IDLE), gained);
    }
}

void studio_enter(App *app)
{
    if (!studio.ready) {
        if (!editor_view_init(&studio.ed)) {
            return;
        }
        bool loaded = app->persist && data_file_path("missao1.c", studio.save_path, sizeof studio.save_path) &&
                      load_source(studio.save_path);
        if (!loaded) {
            buffer_set_text(&studio.ed.buf, mission_acordar.starter);
        }
        if (app->persist && data_file_path("fazenda.dat", studio.farm_path, sizeof studio.farm_path)) {
            farm_load(studio.farm_path, &studio.farm);
        }
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_READY));
        studio.ready = true;
    }
    /* the text the player is writing is kept between visits */
    farm_visit(true);
}

static void save_source(void)
{
    if (studio.save_path[0] == 0) {
        return; /* --no-save */
    }
    buffer_get_text(&studio.ed.buf, source, sizeof source);
    FILE *f = fopen(studio.save_path, "wb");
    if (f == NULL || fwrite(source, 1, strlen(source), f) != strlen(source)) {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_SAVE_FAIL));
    } else {
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_SAVED));
    }
    if (f != NULL) {
        fclose(f);
    }
}

void studio_leave(App *app)
{
    (void)app;
    if (studio.ready) {
        save_source();
        farm_visit(false);
    }
}

static void run_mission(App *app)
{
    buffer_get_text(&studio.ed.buf, source, sizeof source);
    mission_check(&mission_acordar, source, &studio.report);
    studio.has_report = true;
    if (studio.report.status == MISSION_PASSED) {
        farm_record(&studio.farm, studio.report.vm.steps);
        if (studio.farm_path[0] != 0) {
            farm_save(studio.farm_path, &studio.farm);
        }
        beeper_play(&app->beeper, BEEP_TICK);
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_PASS));
    } else {
        beeper_play(&app->beeper, BEEP_FAULT);
        snprintf(studio.status, sizeof studio.status, "%s", tr(S_STUDIO_FAIL));
    }
}

void studio_update(App *app, double dt)
{
    (void)dt;
    if (!studio.ready) {
        app->next_scene = SCENE_DESK;
        return;
    }
    bool ctrl = key_ctrl();

    if (IsKeyPressed(KEY_ESCAPE)) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (IsKeyPressed(KEY_F5)) {
        run_mission(app);
        studio.mem_step = 0;
    }
    if (studio.has_report && studio.report.vm.trace_count > 0) {
        int last = studio.report.vm.trace_count - 1;
        if (IsKeyPressed(KEY_PAGE_DOWN) && studio.mem_step < last) {
            studio.mem_step++;
        }
        if (IsKeyPressed(KEY_PAGE_UP) && studio.mem_step > 0) {
            studio.mem_step--;
        }
    }
    if (ctrl && IsKeyPressed(KEY_S)) {
        save_source();
    }
    editor_view_input(&studio.ed, app);
    editor_view_follow(&studio.ed, EDITOR_H - 2, EDITOR_W - 2 - EDITOR_GUTTER);
}

static void draw_editor(App *app)
{
    editor_view_draw(&studio.ed, &app->grid, EDITOR_X, EDITOR_Y, EDITOR_W, EDITOR_H, tr(S_WIN_EDITOR), true, NULL, 0);
}

/* The variables alive before the chosen step, so the player can watch
 * the memory change while the program runs. */
static void draw_memory(Grid *g, int inner)
{
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    Style value = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    Style head = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    int y = EDITOR_Y + EDITOR_H - 6;
    const VmResult *vm = studio.has_report ? &studio.report.vm : NULL;
    if (vm == NULL || vm->trace_count == 0) {
        grid_print_n(g, PANEL_X + 2, y, tr(S_MEM_EMPTY), inner, dim);
        return;
    }
    const VmSnapshot *snap = &vm->trace[studio.mem_step];
    char header[64];
    snprintf(header, sizeof header, tr(S_MEM_HEADER), studio.mem_step + 1, vm->trace_count, snap->line);
    grid_print_n(g, PANEL_X + 2, y, header, inner, head);
    if (snap->var_count == 0) {
        grid_print_n(g, PANEL_X + 2, y + 1, tr(S_MEM_NONE), inner, dim);
        return;
    }
    char row[128] = "";
    for (int i = 0; i < snap->var_count; i++) {
        char item[48];
        snprintf(item, sizeof item, "%s=%d ", snap->names[i], snap->values[i]);
        size_t used = strlen(row);
        if (used + strlen(item) < sizeof row) {
            memcpy(row + used, item, strlen(item) + 1);
        }
    }
    grid_print_n(g, PANEL_X + 2, y + 1, row, inner, value);
}

static void draw_panel(App *app)
{
    Grid *g = &app->grid;
    Style frame = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE);
    Style title = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    Style dim = style_of(PAL_DIM, PAL_BG, ATTR_NONE);
    Style good = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    Style bad = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    Style fault = style_of(PAL_FAULT, PAL_BG, ATTR_NONE);
    int inner = PANEL_W - 4;

    grid_window(g, PANEL_X, EDITOR_Y, PANEL_W, EDITOR_H, tr(S_WIN_MISSION), BOX_SINGLE, frame);
    int y = EDITOR_Y + 1;
    grid_print_n(g, PANEL_X + 2, y, mission_acordar.title, inner, title);
    y += 2;
    y += grid_print_wrapped(g, PANEL_X + 2, y, inner, 4, mission_acordar.brief, dim);
    y++;

    if (studio.has_report) {
        Style feedback = studio.report.status == MISSION_PASSED ? good
                       : studio.report.status == MISSION_VM_ERROR ? fault
                       : bad;
        y += grid_print_wrapped(g, PANEL_X + 2, y, inner, 5, studio.report.feedback, feedback);
        y++;
    }

    grid_print(g, PANEL_X + 2, y, tr(S_WIN_OUTPUT), dim);
    y++;
    if (studio.has_report) {
        const char *s = studio.report.vm.output;
        int shown = 0;
        while (*s != 0 && shown < 4) {
            const char *nl = strchr(s, '\n');
            size_t len = nl != NULL ? (size_t)(nl - s) : strlen(s);
            char line[96];
            if (len >= sizeof line) {
                len = sizeof line - 1;
            }
            memcpy(line, s, len);
            line[len] = 0;
            grid_print_n(g, PANEL_X + 2, y, line, inner, good);
            y++;
            shown++;
            if (nl == NULL) {
                break;
            }
            s = nl + 1;
        }
    }

    draw_memory(g, inner);

    char farm[120];
    snprintf(farm, sizeof farm, tr(S_FARM_LINE), studio.farm.units, studio.farm.runs);
    grid_print_n(g, PANEL_X + 2, EDITOR_Y + EDITOR_H - 3, farm, inner, title);
    (void)app;
}

void studio_draw(App *app)
{
    Grid *g = &app->grid;
    grid_clear(g, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    if (!studio.ready) {
        grid_print(g, 2, 2, "RatStudio: sem memória para o editor.", style_of(PAL_FAULT, PAL_BG, ATTR_NONE));
        return;
    }
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, SCREEN_COLS, ' ', bar);
    grid_print(g, 1, 0, tr(S_WIN_STUDIO), bar);

    draw_editor(app);
    draw_panel(app);

    grid_print_n(g, 1, SCREEN_ROWS - 3, studio.status, SCREEN_COLS - 2, style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    grid_hline(g, 0, SCREEN_ROWS - 1, SCREEN_COLS, ' ', bar_dim);
    grid_print(g, 1, SCREEN_ROWS - 1, tr(S_STUDIO_HELP), bar_dim);
}
