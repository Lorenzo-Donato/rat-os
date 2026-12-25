/* The right side of the API training: what the exercise asks and the
 * board of the situation. */
#include <stdio.h>
#include <string.h>

#include "arena/colony.h"
#include "arena/rules.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "core/text.h"
#include "scenes/arena/picture.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"
#include "scenes/drill/state.h"
#include "scenes/mentor_view.h"
#include "scenes/page_view.h"

/* --- the text ------------------------------------------------------------------- */

static char page[12000];

static void add(const char *text)
{
    text_append(page, sizeof page, text);
}

static void add_heading(const char *text)
{
    add(page[0] != 0 ? "\n# " : "# ");
    add(text);
    add("\n");
}

/* Where to cut a line of code that is wider than the page. */
static int cut_code(const char *line, int length, int width)
{
    if (length <= width) {
        return length;
    }
    for (int i = width; i > width / 2; i--) {
        if (line[i - 1] == ' ') {
            return i;
        }
    }
    return width;
}

/* Code is indented by the two spaces that make the page color it. */
static void add_code(const char *code, int width)
{
    char piece[200];
    while (*code != 0) {
        int length = (int)strcspn(code, "\n");
        const bool ended = code[length] == 0;
        const int margin = (int)strspn(code, " ");
        int indent = 0;
        while (length > 0) {
            const int n = cut_code(code, length, width - 2 - indent);
            snprintf(piece, sizeof piece, "  %*s%.*s\n", indent, "", n, code);
            add(piece);
            code += n;
            length -= n;
            indent = margin + 4;
        }
        if (indent == 0) {
            add("  \n");
        }
        code += ended ? 0 : 1;
    }
}

static void add_words(const Drill *d)
{
    char word[32];
    char help[600];
    for (int i = 0; drill_word(d, i, word, sizeof word); i++) {
        const ApiWord *w = api_word(word);
        if (!word_help_basic(word, help, sizeof help)) {
            help[0] = 0;
        }
        char line[720];
        const char *usage = w != NULL && w->usage != NULL && strchr(w->usage, '\n') == NULL ? w->usage : word;
        snprintf(line, sizeof line, "%s%s: %s\n", i > 0 ? "\n" : "", usage, help);
        add(line);
    }
}

static const Unit *first_rat(const Arena *a, Side side)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side == side) {
            return &a->units[i];
        }
    }
    return NULL;
}

/* The places of the board and of the first rat's memory the judge reads. */
static void add_kept(const Drill *d)
{
    char line[64];
    const Unit *rat = first_rat(&drill_desk.end, drill_desk.world.side);
    if (d->board > 0) {
        add_heading(tr(S_DR_BOARD));
    }
    for (int i = 0; i < d->board; i++) {
        snprintf(line, sizeof line, "shared(%d) = %d\n", i, (int)drill_desk.end.colony[drill_desk.world.side].shared[i]);
        add(line);
    }
    if (d->memory > 0 && rat != NULL) {
        snprintf(line, sizeof line, tr(S_DR_MEMORY), rat->id);
        add_heading(line);
    }
    for (int i = 0; i < d->memory && rat != NULL; i++) {
        snprintf(line, sizeof line, "recall(%d) = %d\n", i, (int)rat->memory[i]);
        add(line);
    }
}

/* What happened in the turn, and what the program wrote. */
static void add_turn(void)
{
    char line[200];
    add_heading(tr(S_DR_EVENTS));
    for (int i = 0; i < drill_desk.log.count; i++) {
        arena_event_text(&drill_desk.end, &drill_desk.log.events[i], line, sizeof line);
        add("· ");
        add(line);
        add("\n");
    }
    if (drill_desk.log.count == 0) {
        add(tr(S_DR_NO_EVENTS));
        add("\n");
    }
    if (drill_desk.printed[0] != 0) {
        add_heading(tr(S_DR_PRINTED));
        add(drill_desk.printed);
        add("\n");
    }
}

static void add_facts(void)
{
    const Unit *rat = first_rat(&drill_desk.world.arena, drill_desk.world.side);
    char title[80];
    if (rat != NULL && drill_desk.facts[0] != 0) {
        snprintf(title, sizeof title, tr(S_DR_FACTS), rat->id);
        add_heading(title);
        add(drill_desk.facts);
    }
}

/* What to do now, while the program is being written. */
static void add_now(void)
{
    static MentorBrief brief; /* large */
    char now[1600];
    if (!drill_desk.practicing || drill_desk.after) { /* after a turn, what it did comes first */
        return;
    }
    memset(&brief, 0, sizeof brief);
    drill_brief(&brief);
    coach_now_page(brief.tasks, brief.task_count, true, now, sizeof now);
    add("\n");
    add(now);
}

static void write_page(int width)
{
    static char answer[DRILL_CODE_BYTES];
    const Drill *d = desk_drill();
    page[0] = 0;
    add_heading(tr(S_DR_TASK));
    add(d->task[i18n_lang()]);
    add("\n");
    if (drill_desk.help == SHOW_TASK) {
        add_now(); /* a hint just asked for comes right under the task */
    }
    if (drill_desk.help >= SHOW_HINT) {
        add_heading(tr(S_DR_HINT));
        add(d->hint[i18n_lang()]);
        add("\n");
    }
    if (drill_desk.help >= SHOW_ANSWER) {
        add_heading(tr(S_DR_ANSWER));
        drill_answer(d, answer, sizeof answer);
        add_code(answer, width);
    }
    if (drill_desk.after) {
        add_kept(d);
        add_turn();
    } else {
        add_facts();
    }
    add_heading(tr(S_DR_WORDS));
    add_words(d);
}

/* --- the board ------------------------------------------------------------------- */

/* The player's side in the colors of the Arena, whichever it is. */
static Side seen_side(Side side)
{
    return side == SIDE_BUGS || drill_desk.world.side == SIDE_COLONY ? side : side_other(side);
}

static void swap_colors(Arena *a)
{
    for (int i = 0; i < a->unit_count; i++) {
        a->units[i].side = seen_side(a->units[i].side);
    }
    for (int i = 0; i < a->building_count; i++) {
        a->buildings[i].side = seen_side(a->buildings[i].side);
    }
}

static void paint_nests(const Arena *a, Picture *p)
{
    for (int s = SIDE_COLONY; s <= SIDE_RIVAL; s++) {
        const Colony *c = &a->colony[s];
        if (c->playing && c->nest_hp > 0) {
            p->cells[c->nest_y][c->nest_x].style = arena_ink(seen_side((Side)s) == SIDE_COLONY ? PAL_SIGNAL : PAL_FAULT);
        }
    }
}

static void paint_traps(const Arena *a, Picture *p)
{
    for (int i = 0; i < a->trap_count; i++) {
        const Trap *t = &a->traps[i];
        if (t->known[drill_desk.world.side]) {
            const bool ours = t->owner == (int)drill_desk.world.side + 1;
            p->cells[t->y][t->x] = (CellLook){'^', '^', arena_ink(ours ? PAL_AMBER : PAL_FAULT), WEIGHT_THING};
        }
    }
}

/* What the colony never saw is there, but dim. */
static void paint_fog(const Arena *a, Picture *p)
{
    const Colony *c = &a->colony[drill_desk.world.side];
    for (int y = 0; y < a->h && drill_desk.world.fog; y++) {
        for (int x = 0; x < a->w; x++) {
            if (c->seen[y][x] == TILE_UNKNOWN) {
                p->cells[y][x].style = arena_ink(PAL_DIM);
            }
        }
    }
}

static void paint_board(const Arena *world, Picture *p)
{
    static Arena a;
    a = *world;
    swap_colors(&a);
    picture_map(&a, p);
    paint_nests(&a, p);
    if (a.run) {
        picture_marks(&a, p);
    }
    paint_traps(&a, p);
    const Unit *rat = first_rat(world, drill_desk.world.side);
    for (int i = 0; i < a.unit_count; i++) {
        const Unit *u = &a.units[i];
        if (u->alive) {
            p->cells[u->y][u->x] = picture_unit(u, rat == &world->units[i], false);
        }
    }
    paint_fog(&a, p);
}

/* The rulers hold the numbers that look() takes. */
static void draw_cells(Grid *g, const Arena *a, const Picture *p, int x, int y)
{
    char n[16];
    for (int cx = 0; cx < a->w; cx++) {
        snprintf(n, sizeof n, "%d", cx);
        grid_print(g, x + cx * 2, y - 1, n, arena_ink(cx % 2 == 0 ? PAL_PHOSPHOR : PAL_DIM));
    }
    for (int cy = 0; cy < a->h; cy++) {
        snprintf(n, sizeof n, "%2d", cy);
        grid_print(g, x - 3, y + cy, n, arena_ink(PAL_DIM));
        for (int cx = 0; cx < a->w; cx++) {
            const CellLook *c = &p->cells[cy][cx];
            grid_put(g, x + cx * 2, y + cy, c->left, c->style);
            grid_put(g, x + cx * 2 + 1, y + cy, c->right, c->style);
        }
    }
}

typedef struct {
    Grid *g;
    int x, y, last;
} Legend;

static void explain_as(Legend *l, uint32_t left, uint32_t right, PaletteIndex color, const char *name)
{
    if (l->y <= l->last) {
        grid_put(l->g, l->x, l->y, left, arena_ink(color));
        grid_put(l->g, l->x + 1, l->y, right, arena_ink(color));
        grid_print(l->g, l->x + 3, l->y++, name, arena_ink(PAL_DIM));
    }
}

static void explain(Legend *l, bool there, uint32_t left, uint32_t right, PaletteIndex color, StrId name)
{
    if (there) {
        explain_as(l, left, right, color, tr(name));
    }
}

/* A rat of each other class the colony has. */
static void explain_classes(Legend *l, const Arena *a, const Unit *first)
{
    unsigned told = 1u << first->kind;
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->side == first->side && (told >> u->kind & 1u) == 0) {
            told |= 1u << u->kind;
            explain_as(l, (uint32_t)kind_letter(u->kind), (uint32_t)('0' + u->id % 10), PAL_SIGNAL, kind_word(u->kind));
        }
    }
}

/* The buildings, one of each kind. */
static void explain_works(Legend *l, const Arena *a)
{
    unsigned told = 0;
    for (int i = 0; i < a->building_count; i++) {
        const Building *b = &a->buildings[i];
        if ((told >> b->kind & 1u) == 0) {
            told |= 1u << b->kind;
            explain_as(l, (uint32_t)kind_letter(b->kind), ' ', b->side == drill_desk.world.side ? PAL_AMBER : PAL_FAULT,
                       kind_word(b->kind));
        }
    }
}

static bool has_tile(const Arena *a, Tile tile)
{
    for (int i = 0; i < a->w * a->h; i++) {
        if (a->tile[i / a->w][i % a->w] == tile) {
            return true;
        }
    }
    return false;
}

/* Beside the board, what each mark on it is. */
static void draw_legend(Grid *g, const Arena *a, int x, int y, int last)
{
    Legend l = {g, x, y, last};
    const Side mine = drill_desk.world.side;
    const Unit *rat = first_rat(a, mine);
    const Unit *rival = first_rat(a, side_other(mine));
    if (rat != NULL) {
        explain(&l, true, (uint32_t)kind_letter(rat->kind), (uint32_t)('0' + rat->id % 10), PAL_SIGNAL, S_DR_L_RAT);
        explain_classes(&l, a, rat);
    }
    if (rival != NULL) {
        explain(&l, true, (uint32_t)kind_letter(rival->kind), (uint32_t)('0' + rival->id % 10), PAL_FAULT, S_DR_L_RIVAL);
    }
    explain(&l, first_rat(a, SIDE_BUGS) != NULL, 0x0436 /* ж */, ' ', PAL_FAULT, S_MO_BUG);
    explain(&l, true, 0x2302, 0x2302, PAL_SIGNAL, S_DR_L_NEST);
    explain_works(&l, a);
    explain(&l, has_tile(a, TILE_CRUMBS), stock_mark(MAT_BYTES), ' ', PAL_AMBER, S_DR_L_CRUMBS);
    explain(&l, has_tile(a, TILE_GROVE), stock_mark(MAT_WOOD), ' ', PAL_SIGNAL, S_MAT_WOOD);
    explain(&l, has_tile(a, TILE_HEAP), stock_mark(MAT_SCRAP), ' ', PAL_AMBER, S_MAT_SCRAP);
    explain(&l, a->find_count > 0, 0xA4 /* ¤ */, ' ', PAL_AMBER, S_DR_L_ITEM);
    explain(&l, a->trap_count > 0, '^', '^', PAL_AMBER, S_DR_L_TRAP);
}

static void draw_board(Grid *g, int x, int y, int w, int h)
{
    static Picture picture;
    const Arena *a = drill_desk.after ? &drill_desk.end : &drill_desk.world.arena;
    char title[80];
    snprintf(title, sizeof title, tr(drill_desk.after ? S_DR_AFTER : S_DR_SITUATION), drill_desk.world.number + 1, DRILL_CASES);
    grid_pane(g, x, y, w, h, title, BOX_SINGLE, arena_ink(drill_desk.after ? PAL_AMBER : PAL_PHOSPHOR));
    paint_board(a, &picture);
    draw_cells(g, a, &picture, x + 4, y + 2);
    const int beside = x + 4 + a->w * 2 + 1;
    if (x + w - 1 - beside >= 12) {
        draw_legend(g, a, beside, y + 2, y + h - 2);
    }
    grid_unclip(g);
}

/* --- together ---------------------------------------------------------------------- */

static int board_h(void)
{
    return drill_desk.world.arena.h + 3;
}

bool desk_panel_text_holds(const Grid *g, int x, int y)
{
    const SplitRow columns = desk_columns(g);
    return x >= columns.at[1] && y >= DESK_Y && y < g->rows - DESK_FOOT - board_h();
}

void desk_panel_draw(Grid *g, int x, int y, int w, int h)
{
    const Drill *d = desk_drill();
    char title[96];
    const int text_h = h - board_h();
    snprintf(title, sizeof title, "%s%s", drill_solved(drill_desk.at) ? "● " : "", d->words);
    grid_pane(g, x, y, w, text_h, title, BOX_SINGLE, arena_ink(PAL_PHOSPHOR));
    grid_unclip(g);
    write_page(w - 4);
    page_view_draw(g, x + 2, y + 1, w - 4, text_h - 2, page, &drill_desk.scroll);
    draw_board(g, x, y + text_h, w, board_h());
}
