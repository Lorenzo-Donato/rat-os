#include "scenes/terminal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/keys.h"
#include "arena/word_card.h"
#include "core/catalog.h"
#include "core/difficulty.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/progress.h"
#include "core/project.h"
#include "core/radio.h"
#include "core/saves.h"
#include "core/story.h"
#include "core/trail.h"
#include "scenes/handbook_view.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "shell/line.h"
#include "shell/shell.h"
#include "term/utf8.h"

#define ROWS 512
#define ROW_BYTES 256
#define COLS 58          /* what fits beside the memory window */

typedef struct {
    char rows[ROWS][ROW_BYTES];
    PaletteIndex colors[ROWS];
    int count, start, back, visible;
    unsigned printed;
    LineInput input;
    double since_enter;
    bool open;       /* greeted: coming back keeps what was printed */
} Terminal;

static Terminal term;

/* --- printing ------------------------------------------------------------------- */

static void add_row(const char *text, size_t len, PaletteIndex color)
{
    int at = (term.start + term.count) % ROWS;
    if (term.count == ROWS) {
        term.start = (term.start + 1) % ROWS;
    } else {
        term.count++;
    }
    if (term.back > 0 && term.back < ROWS) term.back++;
    term.printed++;
    len = len < ROW_BYTES ? len : ROW_BYTES - 1;
    memcpy(term.rows[at], text, len);
    term.rows[at][len] = 0;
    term.colors[at] = color;
}

/* Bytes of text that fit in a row, ending at a space when it can. */
static size_t row_length(const char *text)
{
    size_t at = 0;
    size_t space = 0;
    for (int col = 0; col < COLS && text[at] != 0; col++) {
        uint32_t cp;
        if (text[at] == ' ' && at > 0) {
            space = at;
        }
        at += utf8_decode(text + at, &cp);
    }
    return text[at] == 0 || text[at] == ' ' || space == 0 ? at : space;
}

static void print_text(const char *text, PaletteIndex color)
{
    do {
        size_t n = row_length(text);
        add_row(text, n, color);
        text += n;
        text += n > 0 && *text == ' ';
    } while (*text != 0);
}

static void print_shell(void *ctx, const char *text, ShellTone tone)
{
    static const PaletteIndex colors[] = {PAL_PHOSPHOR, PAL_AMBER, PAL_SIGNAL, PAL_FAULT};
    (void)ctx;
    print_text(text, colors[tone]);
}

/* --- commands ------------------------------------------------------------------- */

static void run_help(App *app)
{
    static const StrId lines[] = {
        S_HELP_LEARN, S_HELP_GUIAS, S_HELP_1, S_HELP_9, S_HELP_STORY, S_HELP_PRATICA, S_HELP_CATALOGO, S_HELP_10, S_HELP_7, S_HELP_EXPLAIN, S_HELP_8, S_HELP_15,
        S_HELP_PROJECT, S_HELP_12, S_HELP_16, S_HELP_13, S_HELP_17, S_HELP_18,
        S_HELP_SYSTEM, S_HELP_6, S_HELP_RADIO, S_HELP_2, S_HELP_3, S_HELP_4, S_HELP_5, S_HELP_11,
        S_HELP_KEYS, S_HELP_14, S_HELP_SCROLL
    };
    for (size_t i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        print_text(tr(lines[i]), tr(lines[i])[0] == '[' ? PAL_AMBER : PAL_PHOSPHOR);
    }
    tutorial_event(&app->tutorial, TE_TERM_HELP);
}

static void run_clear(App *app)
{
    (void)app;
    term.count = term.start = term.back = 0;
}

static void run_lang(App *app)
{
    (void)app;
    i18n_set_lang(i18n_lang() == LANG_PT ? LANG_EN : LANG_PT);
    print_text(tr(S_TERM_LANG), PAL_SIGNAL);
}

static void run_crt(App *app)
{
    app->settings.crt = !app->settings.crt;
    print_text(tr(app->settings.crt ? S_TERM_CRT_ON : S_TERM_CRT_OFF), PAL_SIGNAL);
}

static void run_boot(App *app) { app->next_scene = SCENE_BOOT; }
static void run_studio(App *app)
{
    catalog_set_active(-1);
    app->next_scene = SCENE_STUDIO;
}
static void run_story(App *app) { app->next_scene = SCENE_STORY; }
static void run_practice(App *app) { arena_open_practice(app); }
static void run_arena(App *app)
{
    if (arena_has_session()) {
        app->next_scene = SCENE_ARENA;
    } else {
        arena_open_practice(app);
    }
}
static void run_battle(App *app) { arena_open_battle(app); }
static void run_menu(App *app) { app->next_scene = SCENE_TITLE; }
static void run_exit(App *app) { app->quit = true; }

static void run_radio(App *app, const char *arg)
{
    char sub[32] = "";
    char val[32] = "";
    int n = sscanf(arg, "%31s %31s", sub, val);
    if (n <= 0) {
        char track[96];
        soundtrack_now_playing(&app->soundtrack, track, sizeof track);
        char msg[240];
        const char *phase = app->soundtrack.radio != NULL
                                ? radio_phase_name(radio_current_phase(app->soundtrack.radio))
                                : "-";
        snprintf(msg, sizeof msg, tr(S_RADIO_NOW), track,
                 radio_mode_name((RadioMode)app->settings.music_mode, i18n_lang()), phase);
        print_text(msg, PAL_SIGNAL);
        return;
    }
    if (strcmp(sub, "next") == 0 || strcmp(sub, "prox") == 0 || strcmp(sub, "proxima") == 0) {
        soundtrack_next(&app->soundtrack);
        char track[96];
        soundtrack_now_playing(&app->soundtrack, track, sizeof track);
        print_text(track, PAL_SIGNAL);
        return;
    }
    if (strcmp(sub, "prev") == 0 || strcmp(sub, "ant") == 0 || strcmp(sub, "anterior") == 0) {
        soundtrack_prev(&app->soundtrack);
        char track[96];
        soundtrack_now_playing(&app->soundtrack, track, sizeof track);
        print_text(track, PAL_SIGNAL);
        return;
    }
    if (strcmp(sub, "list") == 0 || strcmp(sub, "listar") == 0 || strcmp(sub, "faixas") == 0) {
        for (int t = 0; t < RADIO_TRACK_COUNT; t++) {
            const RadioTrackInfo *info = radio_track_info(t);
            char row[128];
            snprintf(row, sizeof row, " %2d  %-24s  %3d BPM  %s",
                     info->id, info->title, info->bpm, info->key_name);
            print_text(row, PAL_PHOSPHOR);
        }
        return;
    }
    if ((strcmp(sub, "play") == 0 || strcmp(sub, "tocar") == 0) && n == 2) {
        char *end = NULL;
        long id = strtol(val, &end, 10);
        if (end != val && *end == 0 && id >= 0 && id < RADIO_TRACK_COUNT) {
            soundtrack_play_track(&app->soundtrack, (int)id);
            const RadioTrackInfo *info = radio_track_info((int)id);
            char row[128];
            snprintf(row, sizeof row, "\xe2\x99\xaa %s \xc2\xb7 %d BPM \xc2\xb7 %s",
                     info->title, info->bpm, info->key_name);
            print_text(row, PAL_SIGNAL);
            return;
        }
    }
    if ((strcmp(sub, "mode") == 0 || strcmp(sub, "modo") == 0) && n == 2) {
        int m = -1;
        if (strcmp(val, "adaptive") == 0 || strcmp(val, "adaptativo") == 0) m = RADIO_MODE_ADAPTIVE;
        else if (strcmp(val, "focus") == 0 || strcmp(val, "foco") == 0 || strcmp(val, "concentracao") == 0) m = RADIO_MODE_FOCUS;
        else if (strcmp(val, "ambient") == 0 || strcmp(val, "ambiente") == 0) m = RADIO_MODE_AMBIENT;
        else if (strcmp(val, "jungle") == 0) m = RADIO_MODE_JUNGLE;
        if (m >= 0) {
            app->settings.music_mode = m;
            char msg[128];
            snprintf(msg, sizeof msg, tr(S_RADIO_MODE_SET), radio_mode_name((RadioMode)m, i18n_lang()));
            print_text(msg, PAL_SIGNAL);
            return;
        }
    }
    print_text(tr(S_RADIO_USAGE), PAL_AMBER);
}

static void run_handbook(App *app)
{
    (void)app;
    handbook_open("terminal", NULL);
}

static void run_tutorial(App *app)
{
    tour_begin(app, 0);
}

static void run_guides(App *app)
{
    guide_open(app, -1, false);
}

static void run_profile(App *app)
{
    guide_open(app, -1, true);
}

static void run_catalog(App *app)
{
    app->next_scene = SCENE_CATALOG;
}

static void run_route_hint(App *app)
{
    Lang lang = i18n_lang();
    int studio_done = trail_done_count(progress());
    int story_done = story_progress()->cleared;
    int cat_done = catalog_solved_count(catalog_progress(), -1);
    GuideStartPlan plan = guide_start_plan(app->settings.term_level, app->settings.editor_level,
                                           app->settings.code_level, level_now(), studio_done, story_done, cat_done);
    char line[256];
    snprintf(line, sizeof line, "R-07 [%s]: %s", level_name(level_now()), plan.where[lang]);
    print_text(line, PAL_AMBER);
    print_text(plan.rationale[lang], PAL_PHOSPHOR);
    print_text(plan.next_tip[lang], PAL_SIGNAL);
}

/* explain share() or inspect shared: the card of one API word. */
static void run_explain(const char *what)
{
    char word[32];
    snprintf(word, sizeof word, "%s", what);
    word[strcspn(word, "( ")] = 0;
    if (word[0] == 0) {
        print_text(tr(S_TERM_EXPLAIN_USE), PAL_AMBER);
        return;
    }
    static char card[4096];
    if (word_card(word, card, sizeof card) == 0) {
        print_text(tr(S_TERM_NO_WORD), PAL_AMBER);
        return;
    }
    for (const char *p = card; *p != 0;) {
        size_t len = strcspn(p, "\n");
        char row[ROW_BYTES];
        snprintf(row, sizeof row, "%.*s", (int)len, p);
        PaletteIndex color = p == card ? PAL_SIGNAL : strncmp(p, "    ", 4) == 0 ? PAL_AMBER : PAL_PHOSPHOR;
        print_text(row, color);
        p += len + (p[len] == '\n');
    }
}

static void run_about(App *app)
{
    (void)app;
    print_text(tr(S_TERM_ABOUT), PAL_PHOSPHOR);
    print_text(tr(S_TERM_ABOUT_VM), PAL_DIM);
}

/* Both languages always work; the help shows the current one. */
static const struct {
    const char *name;
    void (*run)(App *app);
} commands[] = {
    {"ajuda", run_help},       {"help", run_help},         {"estudio", run_studio},     {"studio", run_studio},
    {"historia", run_story},   {"story", run_story},       {"pratica", run_practice},   {"practice", run_practice},
    {"catalogo", run_catalog}, {"catalog", run_catalog},   {"cp", run_catalog},         {"leetcode", run_catalog},
    {"dica", run_route_hint},  {"hint", run_route_hint},   {"rota", run_route_hint},    {"route", run_route_hint},
    {"arena", run_arena},      {"batalha", run_battle},    {"battle", run_battle},
    {"manual", run_handbook},  {"handbook", run_handbook}, {"tutorial", run_tutorial},
    {"guias", run_guides},     {"guides", run_guides},     {"academia", run_guides},    {"academy", run_guides},
    {"aprender", run_guides},  {"learn", run_guides},      {"perfil", run_profile},     {"profile", run_profile},
    {"boas-vindas", run_profile}, {"welcome", run_profile},
    {"menu", run_menu},        {"limpar", run_clear},      {"clear", run_clear},        {"idioma", run_lang},
    {"lang", run_lang},        {"crt", run_crt},           {"boot", run_boot},          {"reiniciar", run_boot},
    {"reboot", run_boot},      {"sobre", run_about},       {"about", run_about},        {"sair", run_exit},
    {"exit", run_exit},
};
#define COMMAND_COUNT ((int)(sizeof commands / sizeof commands[0]))

static const char *const extra[] = {"explain", "explicar", "inspect", "inspecionar", "radio"};

static const char *command_at(int i)
{
    if (i < COMMAND_COUNT) {
        return commands[i].name;
    }
    i -= COMMAND_COUNT;
    return i < (int)(sizeof extra / sizeof extra[0]) ? extra[i] : NULL;
}

/* Works on the Arena's project, mounted at ~/arena. */
static Shell shell = {.print = print_shell, .width = COLS - 2, .height = ROWS - 4, .other = command_at};

static const char *prompt(void)
{
    static char buf[WT_PATH_BYTES + 40];
    shell_prompt(&shell, buf, sizeof buf);
    return buf;
}

static void after_shell(App *app)
{
    if (shell.edit[0] != 0) {
        arena_open_file(app, shell.edit);
        shell.edit[0] = 0;
    }
}

static void run_line(App *app, const char *line)
{
    char echo[ROW_BYTES + LINE_BYTES];
    char word[32] = "";
    snprintf(echo, sizeof echo, "%s%s", prompt(), line);
    print_text(echo, PAL_PHOSPHOR);
    if (sscanf(line, "%31s", word) != 1) {
        return;
    }
    const char *rest = line + strlen(word);
    while (*rest == ' ') {
        rest++;
    }
    if (strcmp(word, "explain") == 0 || strcmp(word, "explicar") == 0 ||
        strcmp(word, "inspect") == 0 || strcmp(word, "inspecionar") == 0) {
        run_explain(rest);
        return;
    }
    if (strcmp(word, "radio") == 0) {
        run_radio(app, rest);
        tutorial_event(&app->tutorial, TE_TERM_CMD);
        return;
    }
    if (shell_run(&shell, project_arena(), line)) {
        after_shell(app);
        tutorial_event(&app->tutorial, TE_TERM_CMD);
        return;
    }
    for (int i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(commands[i].name, word) == 0) {
            commands[i].run(app);
            return;
        }
    }
    shell_explain(&shell, project_arena(), line);
}

/* Only the first time: going to the Arena and back keeps the screen, the
 * scroll and the lines typed before. Another save starts it over. */
void terminal_open(void)
{
    if (term.open) {
        return;
    }
    term.open = true;
    term.count = term.start = term.back = 0;
    line_set(&term.input, "");
    term.since_enter = 0.0;
    (void)progress();
    print_text(tr(S_TERM_WELCOME1), PAL_SIGNAL);
    print_text(tr(S_TERM_WELCOME2), PAL_DIM);
    print_text(tr(S_TERM_WELCOME3), PAL_AMBER);
    if (saves_info()->recovered) {
        print_text(tr(S_SV_RECOVERED), PAL_AMBER);
    }
    print_text("", PAL_PHOSPHOR);
}

void terminal_reset(void)
{
    memset(&term, 0, sizeof term);
    shell.in_arena = false;
    shell.cwd[0] = 0;
    shell.edit[0] = 0;
}

/* --- keys ------------------------------------------------------------------------- */

static void type_characters(App *app)
{
    int ch;
    while ((ch = key_char()) != 0) {
        if (ch >= 32) {
            line_insert(&term.input, (uint32_t)ch);
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }
}

static void complete(App *app)
{
    char before[LINE_BYTES];
    char text[LINE_BYTES];
    memcpy(text, term.input.text, sizeof text);
    memcpy(before, text, sizeof before);
    unsigned rows = term.printed;
    shell_complete(&shell, project_arena(), text, sizeof text);
    if (strcmp(before, text) != 0) {
        line_set(&term.input, text);
        tutorial_event(&app->tutorial, TE_TERM_TAB);
    } else if (term.printed == rows) {
        line_end(&term.input);
    }
}

static void edit_keys(App *app)
{
    LineInput *l = &term.input;
    if (key_hit(KEY_BACKSPACE)) line_backspace(l);
    if (key_hit(KEY_DELETE)) line_delete(l);
    if (key_hit(KEY_LEFT)) line_move(l, -1);
    if (key_hit(KEY_RIGHT)) line_move(l, 1);
    if (key_hit(KEY_HOME)) line_home(l);
    if (key_hit(KEY_END)) line_end(l);
    if (key_hit(KEY_UP)) line_recall(l, 1);
    if (key_hit(KEY_DOWN)) line_recall(l, -1);
    if (key_hit(KEY_TAB)) complete(app);
}

void terminal_update(App *app, double dt)
{
    term.since_enter += dt;
    type_characters(app);
    int delta = reading_delta(term.visible > 1 ? term.visible - 1 : 1);
    if (key_ctrl() && key_hit(KEY_END)) {
        term.back = 0;
    } else if (delta) {
        term.back -= delta;
    } else {
        edit_keys(app);
    }
    if (key_enter()) {
        char line[LINE_BYTES];
        line_enter(&term.input, line);
        term.since_enter = 0.0;
        beeper_play(&app->beeper, BEEP_TICK);
        run_line(app, line);
    }
}

/* --- drawing ---------------------------------------------------------------------- */

/* The part of the line around the cursor that fits in cols. */
static void draw_input(Grid *g, int x, int y, int cols)
{
    const LineInput *l = &term.input;
    char left[LINE_BYTES];
    snprintf(left, sizeof left, "%.*s", (int)l->at, l->text);
    int cursor = (int)utf8_length(left);
    int skip = cursor >= cols ? cursor - cols + 1 : 0;
    const char *p = l->text;
    uint32_t cp;
    for (int i = 0; i < skip; i++) {
        p += utf8_decode(p, &cp);
    }
    grid_print_n(g, x, y, p, cols, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    /* the cursor is a presence: steady while you type, breathing when idle */
    uint8_t blink = term.since_enter < 0.6 ? ATTR_NONE : ATTR_BLINK;
    if (l->text[l->at] == 0) {
        grid_put(g, x + cursor - skip, y, 0x2588, style_of(PAL_PHOSPHOR, PAL_BG, blink));
    } else {
        utf8_decode(l->text + l->at, &cp);
        grid_put(g, x + cursor - skip, y, cp, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_REVERSE));
    }
}

void terminal_draw(Grid *g, int x, int y, int w, int h)
{
    grid_window(g, x, y, w, h, tr(S_WIN_TERMINAL), BOX_SINGLE, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    int visible = h - 3; /* the last row is the prompt */
    term.visible = visible;
    int limit = term.count > visible ? term.count - visible : 0;
    term.back = term.back < 0 ? 0 : term.back > limit ? limit : term.back;
    int first = limit - term.back;
    Style hint = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);
    if (first > 0) grid_put(g, x + w - 2, y + 1, 0x2191, hint);
    if (term.back > 0) grid_put(g, x + w - 2, y + visible, 0x2193, hint);
    for (int i = first; i < term.count - term.back; i++) {
        int at = (term.start + i) % ROWS;
        grid_print_n(g, x + 2, y + 1 + i - first, term.rows[at], w - 4, style_of(term.colors[at], PAL_BG, ATTR_NONE));
    }
    int row = y + 1 + term.count - first - term.back;
    int used = grid_print_n(g, x + 2, row, prompt(), w - 16, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    draw_input(g, x + 2 + used, row, w - 4 - used);
}
