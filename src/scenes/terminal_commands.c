/* The commands of the terminal, and the ones it hands to the shell. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/word_card.h"
#include "core/catalog.h"
#include "core/i18n.h"
#include "progress/project.h"
#include "core/radio.h"
#include "scenes/game.h"
#include "scenes/handbook_view.h"
#include "scenes/scenes.h"
#include "scenes/next_step.h"
#include "scenes/terminal_parts.h"
#include "shell/line.h"
#include "shell/shell.h"

/* --- commands ------------------------------------------------------------------- */

static void run_help(App *app)
{
    static const StrId lines[] = {
        S_HELP_LEARN, S_HELP_ROTA, S_HELP_GUIAS, S_HELP_1, S_HELP_9, S_HELP_STORY, S_HELP_PRATICA, S_HELP_CATALOGO, S_HELP_MEMORIES, S_HELP_TREINO_API, S_HELP_KERNEL, S_HELP_10, S_HELP_7, S_HELP_EXPLAIN, S_HELP_8, S_HELP_15,
        S_HELP_PROJECT, S_HELP_12, S_HELP_16, S_HELP_13, S_HELP_17, S_HELP_18,
        S_HELP_SYSTEM, S_HELP_6, S_HELP_RADIO, S_HELP_2, S_HELP_3, S_HELP_4, S_HELP_5, S_HELP_11,
        S_HELP_KEYS, S_HELP_14, S_HELP_SCROLL
    };
    for (size_t i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        terminal_print(tr(lines[i]), tr(lines[i])[0] == '[' ? PAL_AMBER : PAL_PHOSPHOR);
    }
    tutorial_event(&app->tutorial, TE_TERM_HELP);
}

static void run_clear(App *app)
{
    (void)app;
    terminal.count = terminal.start = terminal.back = 0;
}

static void run_lang(App *app)
{
    (void)app;
    i18n_set_lang(i18n_lang() == LANG_PT ? LANG_EN : LANG_PT);
    terminal_print(tr(S_TERM_LANG), PAL_SIGNAL);
}

static void run_crt(App *app)
{
    app->settings.crt = !app->settings.crt;
    terminal_print(tr(app->settings.crt ? S_TERM_CRT_ON : S_TERM_CRT_OFF), PAL_SIGNAL);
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

/* Is it one of these words, separated by spaces? */
static bool one_of(const char *word, const char *words)
{
    const size_t n = strlen(word);
    for (const char *at = words; n > 0 && (at = strstr(at, word)) != NULL; at += n) {
        if ((at == words || at[-1] == ' ') && (at[n] == ' ' || at[n] == 0)) {
            return true;
        }
    }
    return false;
}

static void radio_tell(App *app)
{
    char track[96];
    char msg[240];
    const char *phase = app->soundtrack.radio != NULL ? radio_phase_name(radio_current_phase(app->soundtrack.radio)) : "-";
    soundtrack_now_playing(&app->soundtrack, track, sizeof track);
    snprintf(msg, sizeof msg, tr(S_RADIO_NOW), track, radio_mode_name((RadioMode)app->settings.music_mode, i18n_lang()), phase);
    terminal_print(msg, PAL_SIGNAL);
}

static void radio_skip(App *app, void (*skip)(Soundtrack *))
{
    char track[96];
    skip(&app->soundtrack);
    soundtrack_now_playing(&app->soundtrack, track, sizeof track);
    terminal_print(track, PAL_SIGNAL);
}

static void radio_list(void)
{
    for (int t = 0; t < RADIO_TRACK_COUNT; t++) {
        const RadioTrackInfo *info = radio_track_info(t);
        char row[128];
        snprintf(row, sizeof row, " %2d  %-24s  %3d BPM  %s", info->id, info->title, info->bpm, info->key_name);
        terminal_print(row, PAL_PHOSPHOR);
    }
}

static bool radio_play(App *app, const char *number)
{
    char *end = NULL;
    const long id = strtol(number, &end, 10);
    if (end == number || *end != 0 || id < 0 || id >= RADIO_TRACK_COUNT) {
        return false;
    }
    soundtrack_play_track(&app->soundtrack, (int)id);
    const RadioTrackInfo *info = radio_track_info((int)id);
    char row[128];
    snprintf(row, sizeof row, "\xe2\x99\xaa %s \xc2\xb7 %d BPM \xc2\xb7 %s", info->title, info->bpm, info->key_name);
    terminal_print(row, PAL_SIGNAL);
    return true;
}

static bool radio_choose_mode(App *app, const char *name)
{
    static const struct {
        const char *words;
        RadioMode mode;
    } modes[] = {
        {"adaptive adaptativo", RADIO_MODE_ADAPTIVE},
        {"focus foco concentracao", RADIO_MODE_FOCUS},
        {"ambient ambiente", RADIO_MODE_AMBIENT},
        {"jungle", RADIO_MODE_JUNGLE},
    };
    for (size_t i = 0; i < sizeof modes / sizeof modes[0]; i++) {
        if (one_of(name, modes[i].words)) {
            char msg[128];
            app->settings.music_mode = (int)modes[i].mode;
            snprintf(msg, sizeof msg, tr(S_RADIO_MODE_SET), radio_mode_name(modes[i].mode, i18n_lang()));
            terminal_print(msg, PAL_SIGNAL);
            return true;
        }
    }
    return false;
}

static void run_radio(App *app, const char *arg)
{
    char sub[32] = "";
    char val[32] = "";
    if (sscanf(arg, "%31s %31s", sub, val) <= 0) {
        radio_tell(app);
    } else if (one_of(sub, "next prox proxima")) {
        radio_skip(app, soundtrack_next);
    } else if (one_of(sub, "prev ant anterior")) {
        radio_skip(app, soundtrack_prev);
    } else if (one_of(sub, "list listar faixas")) {
        radio_list();
    } else if (!(one_of(sub, "play tocar") && radio_play(app, val)) &&
               !(one_of(sub, "mode modo") && radio_choose_mode(app, val))) {
        terminal_print(tr(S_RADIO_USAGE), PAL_AMBER);
    }
}

static void run_handbook(App *app)
{
    handbook_open(app, "terminal", NULL);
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

static void run_memories(App *app)
{
    app->next_scene = SCENE_MEMORIES;
}

static void run_api(App *app)
{
    app->next_scene = SCENE_API;
}

static void run_route(App *app)
{
    guide_open_route(app);
}

/* The same suggestion as the top of the desk, with the reason. */
static void run_hint(App *app)
{
    const NextStep now = next_step_now(app);
    char name[120];
    char line[200];
    next_step_name(now, name, sizeof name);
    snprintf(line, sizeof line, tr(S_RT_HINT), name);
    terminal_print(line, PAL_AMBER);
    terminal_print(next_step_why(now), PAL_PHOSPHOR);
    terminal_print(tr(S_RT_HOW), PAL_SIGNAL);
}

/* explain share() or inspect shared: the card of one API word. */
static void run_explain(const char *what)
{
    char word[32];
    snprintf(word, sizeof word, "%s", what);
    word[strcspn(word, "( ")] = 0;
    if (word[0] == 0) {
        terminal_print(tr(S_TERM_EXPLAIN_USE), PAL_AMBER);
        return;
    }
    static char card[4096];
    if (word_card(word, card, sizeof card) == 0) {
        terminal_print(tr(S_TERM_NO_WORD), PAL_AMBER);
        return;
    }
    for (const char *p = card; *p != 0;) {
        size_t len = strcspn(p, "\n");
        char row[sizeof terminal.lines[0]];
        snprintf(row, sizeof row, "%.*s", (int)len, p);
        PaletteIndex color = p == card ? PAL_SIGNAL : strncmp(p, "    ", 4) == 0 ? PAL_AMBER : PAL_PHOSPHOR;
        terminal_print(row, color);
        p += len + (p[len] == '\n');
    }
}

static void run_about(App *app)
{
    (void)app;
    terminal_print(tr(S_TERM_ABOUT), PAL_PHOSPHOR);
    terminal_print(tr(S_TERM_ABOUT_VM), PAL_DIM);
}

/* Both languages always work; the help shows the current one. */
static const struct {
    const char *name;
    void (*run)(App *app);
} commands[] = {
    {"ajuda", run_help},       {"help", run_help},         {"estudio", run_studio},     {"studio", run_studio},
    {"historia", run_story},   {"story", run_story},       {"pratica", run_practice},   {"practice", run_practice},
    {"catalogo", run_catalog}, {"catalog", run_catalog},   {"cp", run_catalog},         {"leetcode", run_catalog},
    {"memorias", run_memories}, {"memories", run_memories}, {"memoria", run_memories}, {"memory", run_memories},
    {"treino-api", run_api},   {"api-training", run_api},  {"api", run_api},
    {"kernel", terminal_kernel},
    {"dica", run_hint},        {"hint", run_hint},         {"rota", run_route},         {"route", run_route},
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

static const char *terminal_command_at(int i)
{
    if (i < COMMAND_COUNT) {
        return commands[i].name;
    }
    i -= COMMAND_COUNT;
    return i < (int)(sizeof extra / sizeof extra[0]) ? extra[i] : NULL;
}

/* Works on the Arena's project, mounted at ~/arena. */
Shell shell = {.print = terminal_print_shell, .width = TERM_COLS - 2, .height = LINES - 4, .other = terminal_command_at};

const char *terminal_prompt(void)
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

void terminal_run(App *app, const char *line)
{
    shell.width = (terminal.cols > 0 ? terminal.cols : TERM_COLS) - 2;
    char echo[sizeof terminal.lines[0] + LINE_BYTES];
    char word[32] = "";
    snprintf(echo, sizeof echo, "%s%s", terminal_prompt(), line);
    terminal_print(echo, PAL_PHOSPHOR);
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
