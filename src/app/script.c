#include "app/script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/keys.h"
#include "term/font.h"
#include "term/utf8.h"

typedef struct {
    FILE *file;
    char line[512];
    int number;
    bool active;
    bool failed;
    bool english;       /* from an "english" line on */
    int wait;
    int held[4];       /* keys down in this frame */
    int held_count;
    const char *typing; /* what is left of a "type" line */
    uint32_t typed;     /* the character of this frame */
    int pause;          /* frames between two typed characters */
    int patience;       /* frames an "until" may still wait */
    double since;       /* when that wait began */
    GridPointer mouse;  /* as the last lines left it */
} Script;

/* An "until" gives up after both. Frames alone will not do: without a clock
 * to hold them, they may all go by before another program has answered. */
enum { UNTIL_FRAMES = 3600, UNTIL_SECONDS = 20 };

static Script script;

int key_char(void)
{
    if (script.typed != 0) {
        int c = (int)script.typed;
        script.typed = 0;
        return c;
    }
    return GetCharPressed();
}

bool script_load(const char *path)
{
    script.file = fopen(path, "r");
    script.active = script.file != NULL;
    return script.active;
}

bool script_running(void)
{
    return script.active;
}

bool script_failed(void)
{
    return script.failed;
}

const char *script_line(void)
{
    return script.line;
}

static void fail(const Grid *grid, const char *why)
{
    fprintf(stderr, "script line %d: %s: %s\n", script.number, why, script.line);
    for (int y = 0; grid != NULL && y < grid->rows; y++) {
        for (int x = 0; x < grid->cols; x++) {
            char glyph[8];
            glyph[utf8_encode(grid_at_const(grid, x, y)->cp, glyph)] = 0;
            fputs(glyph, stderr);
        }
        fputc('\n', stderr);
    }
    script.failed = true;
    script.active = false;
}

/* --- keys --------------------------------------------------------------------- */

static int key_code(const char *name)
{
    static const struct {
        const char *name;
        int key;
    } names[] = {
        {"Ctrl", KEY_LEFT_CONTROL}, {"Shift", KEY_LEFT_SHIFT}, {"Alt", KEY_LEFT_ALT}, {"Enter", KEY_ENTER},
        {"Esc", KEY_ESCAPE},        {"Tab", KEY_TAB},          {"Space", KEY_SPACE},  {"Backspace", KEY_BACKSPACE},
        {"Delete", KEY_DELETE},     {"Home", KEY_HOME},        {"End", KEY_END},      {"PgUp", KEY_PAGE_UP},
        {"PgDn", KEY_PAGE_DOWN},    {"Up", KEY_UP},            {"Down", KEY_DOWN},    {"Left", KEY_LEFT},
        {"Right", KEY_RIGHT},       {"/", KEY_SLASH},
    };
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        if (strcmp(names[i].name, name) == 0) {
            return names[i].key;
        }
    }
    if (name[0] == 'F' && name[1] != 0) {
        return KEY_F1 + atoi(name + 1) - 1;
    }
    bool single = name[0] != 0 && name[1] == 0;
    bool known = (name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= '0' && name[0] <= '9');
    return single && known ? name[0] : 0; /* raylib uses their ASCII codes */
}

static void set_key(int key, bool down)
{
    AutomationEvent e = {0, down ? 2u : 1u, {key, 0, 0, 0}}; /* INPUT_KEY_DOWN, INPUT_KEY_UP */
    PlayAutomationEvent(e);
}

static void press_combination(char *names)
{
    for (char *name = strtok(names, "+"); name != NULL && script.held_count < 4; name = strtok(NULL, "+")) {
        int key = key_code(name);
        if (key == 0) {
            fail(NULL, "unknown key");
            return;
        }
        set_key(key, true);
        script.held[script.held_count++] = key;
    }
}

static void release_keys(void)
{
    while (script.held_count > 0) {
        set_key(script.held[--script.held_count], false);
    }
}

/* --- lines -------------------------------------------------------------------- */

/* The argument if the line is this command, or NULL. */
static const char *argument(const char *command)
{
    size_t n = strlen(command);
    return strncmp(script.line, command, n) == 0 && script.line[n] == ' ' ? script.line + n + 1 : NULL;
}

static bool next_line(void)
{
    while (fgets(script.line, sizeof script.line, script.file) != NULL) {
        script.number++;
        script.line[strcspn(script.line, "\r\n")] = 0;
        if (script.line[0] != 0 && script.line[0] != '#') {
            return true;
        }
    }
    fclose(script.file);
    script.active = false;
    return false;
}

static void type_next(void)
{
    script.wait = script.pause;
    size_t used = utf8_decode(script.typing, &script.typed);
    script.typing += used;
    if (used == 0 || *script.typing == 0) {
        script.typing = NULL;
    }
}

static void run_key(const char *arg, GridPointer *pointer)
{
    char names[64];
    (void)pointer;
    snprintf(names, sizeof names, "%s", arg);
    press_combination(names);
}

static void run_type(const char *arg, GridPointer *pointer)
{
    (void)pointer;
    script.typing = arg;
    type_next();
}

static void run_mouse(const char *arg, GridPointer *pointer)
{
    char action[12], extra;
    if (sscanf(arg, "%4d %4d %11s%c", &pointer->x, &pointer->y, action, &extra) != 3) {
        fail(NULL, "invalid mouse input");
    } else if (!strcmp(action, "down")) {
        pointer->pressed = pointer->down = true;
    } else if (!strcmp(action, "up")) {
        pointer->down = false;
    } else if (!strcmp(action, "grab")) {
        pointer->right_pressed = pointer->right = true;
    } else if (!strcmp(action, "drop")) {
        pointer->right = false;
    } else if (!strcmp(action, "scroll+")) {
        pointer->wheel = 1;
    } else if (!strcmp(action, "scroll-")) {
        pointer->wheel = -1;
    } else if (strcmp(action, "drag") || !(pointer->down || pointer->right)) {
        fail(NULL, "invalid mouse action");
    }
}

static void run_resize(const char *arg, GridPointer *pointer)
{
    int w, h;
    char extra;
    (void)pointer;
    if (sscanf(arg, "%5dx%5d%c", &w, &h, &extra) != 2 || w < 640 || h < 480 || w > 7680 || h > 4320) {
        fail(NULL, "invalid window size");
        return;
    }
    SetWindowSize(w, h);
}

static void run_wait(const char *arg, GridPointer *pointer)
{
    (void)pointer;
    script.wait = atoi(arg);
}

static void run_slow(const char *arg, GridPointer *pointer)
{
    (void)pointer;
    script.pause = atoi(arg) - 1;
}

static void run_until(const char *arg, GridPointer *pointer)
{
    (void)arg;
    (void)pointer;
    script.patience = UNTIL_FRAMES;
    script.since = GetTime();
}

/* The commands that act. The others, which only look at the screen, are
 * for script_check. */
static const struct {
    const char *name;
    void (*run)(const char *arg, GridPointer *pointer);
} commands[] = {
    {"key", run_key},       {"type", run_type}, {"mouse", run_mouse}, {"resize", run_resize},
    {"wait", run_wait},     {"slow", run_slow}, {"until", run_until},
};
enum { COMMANDS = sizeof commands / sizeof commands[0] };

/* Of the current line, or -1. */
static int command_index(void)
{
    for (int i = 0; i < COMMANDS; i++) {
        if (argument(commands[i].name) != NULL) {
            return i;
        }
    }
    return -1;
}

/* True while the line before still has something to do. */
static bool still_busy(void)
{
    if (script.held_count > 0) {
        release_keys(); /* one frame up between two presses of the same key */
    } else if (script.wait > 0) {
        script.wait--;
    } else if (script.typing != NULL && script.patience <= 0) {
        type_next();
    } else {
        return script.patience > 0; /* script_check looks for the text */
    }
    return true;
}

static void press(GridPointer *pointer)
{
    pointer->pressed = pointer->right_pressed = false;
    pointer->wheel = 0;
    if (!script.active || still_busy() || !next_line()) {
        return;
    }
    const int command = command_index();
    if (command >= 0) {
        commands[command].run(argument(commands[command].name), pointer);
    }
}

GridPointer script_press(const Grid *grid)
{
    press(&script.mouse);
    GridPointer p = script.mouse;
    p.held = p.down;
    p.near_x = p.x < 0 ? 0 : p.x < grid->cols ? p.x : grid->cols - 1;
    p.near_y = p.y < 0 ? 0 : p.y < grid->rows ? p.y : grid->rows - 1;
    if (p.near_x != p.x || p.near_y != p.y) { /* as display_pointer: nothing happens outside */
        p.x = p.y = -1;
        p.down = p.pressed = p.right_pressed = false;
        p.wheel = 0;
    }
    return p;
}

/* A character without a glyph would reach the player as "?". */
static bool all_drawable(const Grid *grid)
{
    for (int i = 0; i < grid->cols * grid->rows; i++) {
        uint32_t cp = grid->cells[i].cp;
        if (cp > ' ' && !font_has_glyph(cp)) {
            return false;
        }
    }
    return true;
}

static bool on_screen(const Grid *grid, const char *text)
{
    for (int y = 0; y < grid->rows; y++) {
        char row[1024];
        size_t n = 0;
        for (int x = 0; x < grid->cols && n + 8 < sizeof row; x++) {
            n += utf8_encode(grid_at_const(grid, x, y)->cp, row + n);
        }
        row[n] = 0;
        if (strstr(row, text) != NULL) {
            return true;
        }
    }
    return false;
}

/* The game's Portuguese gives itself away by its accents, which no text in
 * English has, or by one of these words. */
static bool in_portuguese(const Grid *grid)
{
    static const char *const words[] = {" para ", " uma ", " com ", " sem ", " ratos ", " turno ", " rodada ", " Dica "};
    for (int i = 0; i < grid->cols * grid->rows; i++) {
        const uint32_t cp = grid->cells[i].cp;
        if (cp >= 0xC0 && cp <= 0xFF && cp != 0xD7 && cp != 0xF7) { /* letters, but for the signs of times and divided by */
            return true;
        }
    }
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (on_screen(grid, words[i])) {
            return true;
        }
    }
    return false;
}

static void check_until(const Grid *grid, const char *awaited)
{
    const bool there = on_screen(grid, awaited);
    if (there) {
        script.patience = 0;
    } else if (script.patience > 1 || GetTime() - script.since >= UNTIL_SECONDS) {
        script.patience--;
    }
    if (!there && script.patience == 0) {
        fail(grid, "never came to the screen");
    }
}

/* What must hold in every frame, whatever the line. */
static void check_always(const Grid *grid)
{
    if (script.active && !all_drawable(grid)) {
        fail(grid, "the font lacks a character of the screen");
    }
    if (script.active && script.english && in_portuguese(grid)) {
        fail(grid, "Portuguese on a screen in English");
    }
}

/* The commands that look at the screen. */
static void check_line(const Grid *grid)
{
    const char *awaited = argument("until");
    const char *wanted = argument("expect");
    const char *banned = argument("absent");
    if (strcmp(script.line, "english") == 0) {
        script.english = true;
    } else if (awaited != NULL) {
        check_until(grid, awaited);
    } else if (wanted != NULL) {
        if (!on_screen(grid, wanted)) fail(grid, "not on the screen");
    } else if (banned != NULL) {
        if (on_screen(grid, banned)) fail(grid, "still on the screen");
    } else if (command_index() < 0) {
        fail(NULL, "unknown command");
    }
}

void script_check(const Grid *grid)
{
    check_always(grid);
    const bool busy = script.held_count > 0 || script.wait > 0 || script.typing != NULL;
    if (script.active && !busy) {
        check_line(grid);
    }
}
