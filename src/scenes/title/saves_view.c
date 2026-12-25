#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app/keys.h"
#include "battle/difficulty.h"
#include "core/farm.h"
#include "core/saves.h"
#include "guide/trail.h"
#include "scenes/game.h"
#include "scenes/title/title.h"
#include "term/font.h"
#include "term/utf8.h"

typedef struct {
    int passed;  /* stages of the trail */
    int units;   /* of the farm */
} Summary;

static Summary summaries[SAVE_SLOTS];
static int chosen;
static bool confirming;             /* asking whether to delete chosen */

static int new_slot;
static char new_name[SAVE_NAME_BYTES];
static Level new_level = LEVEL_INTERMEDIATE;

/* --- slots ----------------------------------------------------------------------- */

static Summary summarize(int slot)
{
    static Brain brain; /* large */
    Farm farm = {0};
    Summary s = {0, 0};
    char path[700];
    memset(&brain, 0, sizeof brain);
    if (saves_slot_path(slot, "campanha.dat", path, sizeof path)) {
        brain_load(path, &brain);
    }
    if (saves_slot_path(slot, "fazenda.dat", path, sizeof path)) {
        farm_load(path, &farm);
    }
    s.passed = trail_done_count(&brain);
    s.units = farm.units;
    return s;
}

void saves_view_open(void)
{
    confirming = false;
    for (int i = 0; i < SAVE_SLOTS; i++) {
        summaries[i] = summarize(i);
    }
    int latest = saves_latest();
    chosen = latest >= 0 ? latest : 0;
}

static void play_chosen(App *app)
{
    if (!saves_slot(chosen)->used) {
        new_game_open(chosen);
    } else if (saves_slot(chosen)->incompatible) {
        beeper_play(&app->beeper, BEEP_FAULT);
        title_say(tr(S_SV_INCOMPATIBLE));
    } else if (chosen == saves_current()) {
        app->next_scene = SCENE_DESK;
    } else if (saves_open(chosen, (long long)time(NULL))) {
        if (saves_slot(chosen)->recovered) {
            title_say(tr(S_SV_RECOVERED));
        }
        game_begin(app);
    } else {
        title_say(tr(S_SV_FAILED));
    }
}

/* Only the letter deletes; any other key gives up. */
static void confirm_input(App *app)
{
    int ch = key_char();
    bool yes = ch == 's' || ch == 'S' || ch == 'y' || ch == 'Y';
    if (ch == 0 && !IsKeyPressed(KEY_ESCAPE) && !key_enter()) {
        return;
    }
    confirming = false;
    title_say("");
    if (yes) {
        bool gone = saves_delete(chosen);
        beeper_play(&app->beeper, gone ? BEEP_TICK : BEEP_FAULT);
        title_say(tr(gone ? S_SV_DELETED : S_SV_FAILED));
        summaries[chosen] = summarize(chosen);
    }
}

void saves_view_input(App *app)
{
    if (confirming) {
        confirm_input(app);
        return;
    }
    chosen = title_move(app, chosen, SAVE_SLOTS);
    if (IsKeyPressed(KEY_ESCAPE)) {
        title_go(PAGE_MENU);
    } else if (key_enter()) {
        beeper_play(&app->beeper, BEEP_TICK);
        play_chosen(app);
    } else if ((IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) && saves_slot(chosen)->used) {
        char question[200];
        snprintf(question, sizeof question, tr(S_SV_CONFIRM), saves_slot(chosen)->name);
        title_say(question);
        confirming = true;
    }
    key_discard_text();
}

static void draw_slot(Grid *g, int slot)
{
    const SaveInfo *s = saves_slot(slot);
    Style st = title_row_style(slot == chosen);
    int y = page_top(g) + 2 + slot * 3;
    char line[200];
    const char *tag = !s->used          ? ""
                      : s->incompatible ? tr(S_SV_NEWER_TAG)
                                        : level_name((Level)s->level);
    grid_fill(g, page_left(g) + 2, y, PAGE_W - 4, 2, ' ', st);
    snprintf(line, sizeof line, "%d  %s%s%s", slot + 1, s->used ? s->name : tr(S_SV_EMPTY), s->used ? " · " : "", tag);
    grid_print_n(g, page_left(g) + 4, y, line, 40, st);
    if (!s->used) {
        return;
    }
    if (s->incompatible) {
        grid_print_n(g, page_left(g) + 7, y + 1, tr(S_SV_INCOMPATIBLE), PAGE_W - 12, st);
        return;
    }
    snprintf(line, sizeof line, tr(S_SV_MISSIONS), summaries[slot].passed, trail_count());
    grid_print(g, page_left(g) + PAGE_W - 4 - (int)utf8_length(line), y, line, st);
    char date[40] = "-";
    time_t when = (time_t)s->played_at;
    struct tm *local = localtime(&when);
    if (local != NULL && s->played_at > 0) {
        strftime(date, sizeof date, tr(S_SV_DATE), local);
    }
    int minutes = (int)(s->seconds / 60.0);
    snprintf(line, sizeof line, tr(S_SV_DETAIL), date, minutes / 60, minutes % 60, summaries[slot].units);
    grid_print_n(g, page_left(g) + 7, y + 1, line, PAGE_W - 12, st);
}

void saves_view_draw(App *app)
{
    Grid *g = &app->grid;
    grid_window(g, page_left(g), page_top(g), PAGE_W, PAGE_H, tr(S_TT_LOAD), BOX_SINGLE,
                style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        draw_slot(&app->grid, i);
    }
}

/* --- new game -------------------------------------------------------------------- */

void new_game_open(int slot)
{
    new_slot = slot >= 0 ? slot : saves_free_slot();
    new_name[0] = 0;
    if (new_slot < 0) {
        saves_view_open();
        title_go(PAGE_LOAD);
        title_say(tr(S_SV_FULL));
        return;
    }
    title_go(PAGE_NEW);
}

static void start(App *app)
{
    size_t len = strlen(new_name);
    while (len > 0 && new_name[len - 1] == ' ') {
        new_name[--len] = 0;
    }
    const char *name = new_name[strspn(new_name, " ")] != 0 ? new_name : tr(S_NEW_DEFAULT);
    if (!saves_enabled()) {
        SaveInfo fresh = {0};
        snprintf(fresh.name, sizeof fresh.name, "%s", name);
        *saves_info() = fresh;
    } else if (!saves_create(new_slot, name, (long long)time(NULL))) {
        title_say(tr(S_SV_FAILED));
        return;
    }
    level_set(new_level);
    saves_write((long long)time(NULL));
    beeper_play(&app->beeper, BEEP_BOOT);
    game_begin(app);
}

void new_game_input(App *app)
{
    size_t len = strlen(new_name);
    if (key_hit(KEY_BACKSPACE) && len > 0) {
        do {
            len--;
        } while (len > 0 && ((unsigned char)new_name[len] & 0xC0) == 0x80);
        new_name[len] = 0;
    }
    int ch;
    while ((ch = key_char()) != 0) {
        char piece[8];
        size_t n = utf8_encode((uint32_t)ch, piece);
        bool room = len + n < sizeof new_name && utf8_length(new_name) < SAVE_NAME_MAX;
        if (ch >= 32 && font_has_glyph((uint32_t)ch) && room) {
            memcpy(new_name + len, piece, n);
            len += n;
            new_name[len] = 0;
            beeper_play(&app->beeper, BEEP_KEY);
        }
    }
    int step = (key_hit(KEY_RIGHT) ? 1 : 0) - (key_hit(KEY_LEFT) ? 1 : 0);
    new_level = (Level)(((int)new_level + step + LEVEL_COUNT) % LEVEL_COUNT);
    if (IsKeyPressed(KEY_ESCAPE)) {
        title_go(PAGE_MENU);
    } else if (key_enter()) {
        start(app);
    }
}

void new_game_draw(App *app)
{
    Grid *g = &app->grid;
    Style signal = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    int y = page_top(g) + 3;
    int x = page_left(g) + 4;
    int w = PAGE_W - 8;
    grid_window(g, page_left(g), y, PAGE_W, 17, tr(S_TT_NEW), BOX_SINGLE, style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    grid_print_wrapped(g, x, y + 2, w, 2, tr(S_NEW_ASK), style_of(PAL_AMBER, PAL_BG, ATTR_NONE));
    int at = x + grid_print(g, x, y + 5, tr(S_NEW_NAME), style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    at += grid_print(g, at, y + 5, new_name, signal);
    grid_put(g, at, y + 5, 0x2588, style_of(PAL_SIGNAL, PAL_BG, ATTR_BLINK));
    char level[80];
    snprintf(level, sizeof level, "%s: < %s >", tr(S_LV_LABEL), level_name(new_level));
    grid_print(g, x, y + 7, level, signal);
    grid_print_wrapped(g, x, y + 8, w, 4, level_about(new_level), style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE));
    char hint[200];
    snprintf(hint, sizeof hint, tr(S_NEW_HINT), tr(S_NEW_DEFAULT));
    grid_print_wrapped(g, x, y + 13, w, 3, hint, style_of(PAL_DIM, PAL_BG, ATTR_NONE));
}
