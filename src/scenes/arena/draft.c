#include "scenes/arena/draft.h"

#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "scenes/arena/draft_art.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"

enum { CARD_W = 32, CARD_H = 18, GAP = 1,
       TABLE_W = 100, TABLE_H = 30 }; /* what the cards and the task are laid out for */
#define DEAL_SECONDS 0.16    /* from one card to the next */
#define TURN_SECONDS 0.14    /* to turn one over */

/* Where the cards begin: in a larger window the table stays in the middle. */
static int left = 1, top = 5;

static bool still; /* reduced motion: everything is already on the table */

bool draft_is_open(const ArenaSession *s)
{
    return s->desk.page != DESK_CLOSED;
}

/* --- input ------------------------------------------------------------------------ */

static int cards_dealt(const ArenaSession *s)
{
    const int *offer = s->match.arena.colony[SIDE_COLONY].run.offer;
    int n = 0;
    while (n < RUN_CARDS && offer[n] != MOD_NONE) {
        n++;
    }
    return n;
}

/* The bytes come after the last card there is. */
static int moved(const ArenaSession *s, int dir)
{
    const int dealt = cards_dealt(s);
    const int at = s->desk.card == CARD_BYTES ? dealt : s->desk.card - 1;
    const int to = (at + dir + dealt + 1) % (dealt + 1);
    return to == dealt ? CARD_BYTES : to + 1;
}

static void take(ArenaSession *s, App *app, int card)
{
    beeper_play(&app->beeper, desk_take(s, card) ? BEEP_CARD : BEEP_FAULT);
}

static void cards_input(ArenaSession *s, App *app)
{
    const int dir = key_hit(KEY_RIGHT) - key_hit(KEY_LEFT);
    if (dir != 0) {
        s->desk.card = moved(s, dir);
        beeper_play(&app->beeper, BEEP_KEY);
    }
    if (key_hit(KEY_DOWN)) {
        s->desk.card = CARD_BYTES;
    } else if (key_hit(KEY_UP) && s->desk.card == CARD_BYTES) {
        s->desk.card = 1;
    }
    int ch;
    while ((ch = key_char()) != 0) {
        if (ch >= '1' && ch < '1' + CARD_BYTES) {
            const int card = ch - '0';
            s->desk.card = card == CARD_BYTES || card <= cards_dealt(s) ? card : s->desk.card;
        }
    }
    if (key_enter()) {
        take(s, app, s->desk.card);
    }
}

DraftEnd draft_input(ArenaSession *s, App *app)
{
    still = app->settings.reduce_motion;
    if (IsKeyPressed(KEY_ESCAPE)) {
        s->desk.page = DESK_CLOSED;
        session_say(s, "%s", tr(S_RN_LOOKING));
        return DRAFT_LOOK;
    }
    if (s->desk.page == DESK_CARDS) {
        cards_input(s, app);
        return DRAFT_STAYS;
    }
    key_discard_text();
    if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        desk_read(s);
        beeper_play(&app->beeper, BEEP_TICK);
        return DRAFT_WRITE;
    }
    return DRAFT_STAYS;
}

/* --- pieces ------------------------------------------------------------------------- */

static void draw_art(Grid *g, const char *const *art, int x, int y, Style st)
{
    for (int i = 0; i < ART_ROWS; i++) {
        grid_print(g, x, y + i, art[i], st);
    }
}

/* "♦6  ♣6  ▓2": what comes with a module, in the marks of the map. */
static void draw_kit(Grid *g, Module m, int x, int y, int w)
{
    const Style *st = arena_styles();
    const Price *kit = module_kit(m);
    char line[40];
    int at = x + grid_print(g, x, y, tr(S_RN_KIT), st[ST_DIM]) + 1;
    for (int k = 0; k <= GOODS; k++) {
        if (kit->of[k] > 0 && at < x + w - 4) {
            grid_put(g, at, y, stock_mark((Matter)k), st[ST_WARM]);
            snprintf(line, sizeof line, "%d", kit->of[k]);
            at += 3 + grid_print(g, at + 1, y, line, st[ST_WARM]);
        }
    }
    if (module_charge(m) > 0) {
        snprintf(line, sizeof line, "%d %s", module_charge(m), tr(S_RN_CHARGE));
        grid_print_n(g, at, y, line, x + w - at, st[ST_WARM]);
    }
}

/* Rounds as boxes: solved, left undone, still to come. */
static void draw_seals(const Arena *a, Side side, Grid *g, int x, int y)
{
    const RunSide *r = &a->colony[side].run;
    const PaletteIndex color = side == SIDE_COLONY ? PAL_AMBER : PAL_FAULT;
    for (int k = 0; k < RUN_ROUNDS; k++) {
        const bool won = (r->rounds & (1u << k)) != 0;
        grid_put(g, x + 2 * k, y, won ? 0x2588 : k < a->round ? 'x' : 0xB7, arena_ink(won ? color : PAL_DIM));
    }
}

/* Who is ahead, and how the last task went. */
static void draw_standings(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int mine = arena_score(a, SIDE_COLONY);
    const int theirs = arena_score(a, SIDE_RIVAL);
    char line[200];
    snprintf(line, sizeof line, tr(S_RN_TITLE), a->round + 1, RUN_ROUNDS);
    grid_print(g, left + 1, top - 3, line, st[ST_WARM]);
    if (a->round > 0) {
        const unsigned last = 1u << (a->round - 1);
        const bool us = (a->colony[SIDE_COLONY].run.rounds & last) != 0;
        const bool them = (a->colony[SIDE_RIVAL].run.rounds & last) != 0;
        grid_print_n(g, left + 1, top - 2, tr(us && them ? S_RN_BOTH_DID : us ? S_RN_ONLY_YOU : them ? S_RN_ONLY_THEY : S_RN_NOBODY_DID), 60, st[us ? ST_TEXT : ST_FAULT]);
    } else {
        grid_print_n(g, left + 1, top - 2, tr(S_RN_FIRST), 60, st[ST_TEXT]);
    }
    snprintf(line, sizeof line, "%14s", tr(S_RP_YOU));
    grid_print(g, left + 61, top - 3, line, st[ST_TEXT]);
    draw_seals(a, SIDE_COLONY, g, left + 77, top - 3);
    snprintf(line, sizeof line, "%4d", mine);
    grid_print(g, left + 88, top - 3, line, st[mine >= theirs ? ST_WARM : ST_TEXT]);
    snprintf(line, sizeof line, "%14.14s", s->foe_name);
    grid_print(g, left + 61, top - 2, line, st[ST_TEXT]);
    draw_seals(a, SIDE_RIVAL, g, left + 77, top - 2);
    snprintf(line, sizeof line, "%4d", theirs);
    grid_print(g, left + 88, top - 2, line, st[theirs > mine ? ST_FAULT : ST_TEXT]);
    grid_print(g, left + 93, top - 3, tr(S_RN_POINTS), st[ST_DIM]);
}

/* --- cards --------------------------------------------------------------------------- */

static void draw_back(Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    grid_window(g, x, y, w, CARD_H, "", BOX_SINGLE, st[ST_DIM]);
    for (int r = 1; r < CARD_H - 1; r++) {
        for (int c = 1; c < w - 1; c++) {
            grid_put(g, x + c, y + r, (r + c) % 2 == 0 ? 0x2591 : ' ', st[ST_DIM]);
        }
    }
}

static void draw_card(Grid *g, Module m, int number, int x, int y, bool chosen)
{
    const Style *st = arena_styles();
    const int in = x + 2;
    const int w = CARD_W - 4;
    char title[60];
    char line[300];
    snprintf(title, sizeof title, "%d · %s", number, module_name(m));
    grid_window(g, x, y, CARD_W, CARD_H, title, chosen ? BOX_DOUBLE : BOX_SINGLE, st[chosen ? ST_WARM : ST_FRAME]);
    draw_art(g, module_art(m), x + (CARD_W - ART_COLS) / 2, y + 1, st[chosen ? ST_WARM : ST_FRAME]);
    grid_print_wrapped(g, in, y + 7, w, 4, module_about(m), st[chosen ? ST_TEXT : ST_FRAME]);
    grid_print_wrapped(g, in, y + 11, w, 3, module_gives_up(m), st[ST_FAULT]);
    draw_kit(g, m, in, y + 14, w);
    module_words(m, line, sizeof line);
    grid_print_wrapped(g, in, y + 15, w, 2, line, st[ST_DIM]);
}

/* The card comes, face down, and turns. */
static void draw_dealt(const ArenaSession *s, Grid *g, int i)
{
    const Module m = (Module)s->match.arena.colony[SIDE_COLONY].run.offer[i];
    const int x = left + i * (CARD_W + GAP);
    const bool chosen = s->desk.card == i + 1;
    const double age = still ? 100.0 : s->desk.age - i * DEAL_SECONDS;
    if (age < 0.0) {
        return;
    }
    if (age < TURN_SECONDS) {
        const int thin = (int)((double)CARD_W * (1.0 - age / TURN_SECONDS));
        const int w = thin > 4 ? thin : 4;
        draw_back(g, x + (CARD_W - w) / 2, top, w);
        return;
    }
    if (m == MOD_NONE) { /* the seal would have bought it */
        draw_back(g, x, top, CARD_W);
        grid_print_wrapped(g, x + 3, top + 7, CARD_W - 6, 4, tr(S_RN_NO_CARD), arena_styles()[ST_FAULT]);
        return;
    }
    draw_card(g, m, i + 1, x, top, chosen);
}

static void draw_cards(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    char rule[400];
    char line[500];
    for (int i = 0; i < RUN_CARDS; i++) {
        draw_dealt(s, g, i);
    }
    const bool bytes = s->desk.card == CARD_BYTES;
    snprintf(line, sizeof line, tr(S_RN_BYTES), CARD_BYTES, BYTES_INSTEAD);
    grid_print_n(g, left + 1, top + CARD_H, line, TABLE_W - 4, st[bytes ? ST_SEL : ST_TEXT]);
    task_rule(a, rule, sizeof rule);
    snprintf(line, sizeof line, tr(S_RN_TASK_NEXT), task_name(a->task.kind), rule);
    grid_print_wrapped(g, left + 1, top + CARD_H + 1, TABLE_W - 4, 3, line, st[ST_WARM]);
}

/* --- the task ------------------------------------------------------------------------- */

static void draw_rival(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const bool chose = a->round >= 1 && a->round <= RUN_OFFERS;
    const Module m = (Module)a->colony[SIDE_RIVAL].run.took[a->round];
    char line[400];
    snprintf(line, sizeof line, tr(S_RN_RIVAL_TITLE), s->foe_name);
    grid_window(g, x, y, w, h, line, BOX_SINGLE, st[ST_FAULT]);
    if (!chose) {
        grid_print_wrapped(g, x + 2, y + 2, w - 4, h - 3, tr(a->round == 0 ? S_RN_RIVAL_START : S_RN_RIVAL_LAST), st[ST_TEXT]);
        return;
    }
    draw_art(g, module_art(m), x + (w - ART_COLS) / 2, y + 1, st[ST_FAULT]);
    snprintf(line, sizeof line, tr(S_RN_RIVAL_TOOK), module_name(m));
    grid_print_n(g, x + 2, y + 7, line, w - 4, st[ST_WARM]);
    if (m != MOD_NONE) {
        grid_print_wrapped(g, x + 2, y + 8, w - 4, 4, module_about(m), st[ST_TEXT]);
        grid_print_wrapped(g, x + 2, y + 12, w - 4, h - 13, run_answer(m), st[ST_WARM]);
    }
}

/* What there is to write, and where. */
static void draw_to_write(const ArenaSession *s, Grid *g, int x, int y, int w)
{
    const Style *st = arena_styles();
    DeskTodo files[DESK_FILES];
    char line[160];
    const int n = desk_pending(s, files);
    grid_print_n(g, x, y, tr(n > 0 ? S_RN_TO_WRITE : S_RN_ALL_WRITTEN), w, st[ST_DIM]);
    for (int i = 0; i < n && i < 3; i++) {
        snprintf(line, sizeof line, "[ ] %-14s", files[i].path);
        int at = x + grid_print(g, x, y + 1 + i, line, st[ST_WARM]);
        const StrId what = strcmp(files[i].path, RUN_TASK_FILE) == 0 ? S_RN_FILE_TASK : strcmp(files[i].path, "bot.c") == 0 ? S_RN_FILE_BOT : S_RN_FILE_MODULE;
        grid_print_n(g, at + 1, y + 1 + i, tr(what), x + w - at - 1, st[ST_TEXT]);
    }
}

/* How much of the rule a program can know. */
static const char *not_told(TaskKind k)
{
    switch (k) {
    case TASK_RAIN: return tr(S_RN_NOT_TOLD_RAIN);
    case TASK_PAIR: return tr(S_RN_NOT_TOLD_SUM);
    case TASK_WATCH: return tr(S_RN_NOT_TOLD_WATCH);
    case TASK_MODULE: return tr(S_RN_NOT_TOLD_MODULE);
    default: return tr(S_RN_NOT_TOLD);
    }
}

static void draw_task(const ArenaSession *s, Grid *g)
{
    enum { TASK_W = 60 };
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Task *t = &a->task;
    const int x = left;
    const int y = top;
    const int w = TASK_W;
    const int h = TABLE_H - 7;
    char text[400];
    snprintf(text, sizeof text, tr(S_RN_TASK_TITLE), task_name(t->kind));
    grid_window(g, x, y, w, h, text, BOX_DOUBLE, st[ST_WARM]);
    draw_art(g, task_art(t->kind), x + 3, y + 2, st[ST_WARM]);
    const int side = x + ART_COLS + 6;
    const int side_w = x + w - 2 - side;
    snprintf(text, sizeof text, tr(S_RN_PRIZE), t->prize, SEAL_WORTH, t->prize / 2);
    grid_print_wrapped(g, side, y + 2, side_w, 4, text, st[ST_TEXT]);
    grid_print_wrapped(g, side, y + 6, side_w, 2, task_risk(t->kind), st[ST_FAULT]);
    int row = y + 9;
    task_rule(a, text, sizeof text);
    row += grid_print_wrapped(g, x + 3, row, w - 6, 5, text, st[ST_TEXT]);
    grid_print_wrapped(g, x + 3, row + 1, w - 6, 3, not_told(t->kind), st[ST_DIM]);
    draw_to_write(s, g, x + 3, y + h - 6, w - 6);
    grid_print_n(g, x + 3, y + h - 2, tr(S_RN_ENTER_WRITES), w - 6, st[ST_SEL]);
    draw_rival(s, g, x + w + 1, y, TABLE_W - w - 3, h);
}

void draft_draw(const ArenaSession *s, Grid *g)
{
    const Style *st = arena_styles();
    grid_fill(g, 0, 1, g->cols, g->rows - 3, ' ', st[ST_FRAME]);
    left = 1 + (g->cols - TABLE_W) / 2;
    top = 5 + (g->rows - TABLE_H) / 2;
    draw_standings(s, g);
    if (s->desk.page == DESK_CARDS) {
        draw_cards(s, g);
    } else {
        draw_task(s, g);
    }
}

StrId draft_help(const ArenaSession *s)
{
    return s->desk.page == DESK_CARDS ? S_RN_HELP_CARDS : S_RN_HELP_TASK;
}
