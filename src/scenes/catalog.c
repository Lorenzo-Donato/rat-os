#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/catalog.h"
#include "core/i18n.h"
#include "scenes/mentor_view.h"
#include "scenes/scenes.h"
#include "term/split.h"

/* Competitive Programming Catalog ("Catálogo"):
 * Pure algorithmic classics organized by
 * difficulty and tags. Strictly for Achievements — never gates progression. */

static Split cat_split;
static bool show_achievements;
static HintLevel show_hint; /* of the ladder */

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

static SplitRow cat_columns(const Grid *g)
{
    return split_columns(&cat_split, 0, g->cols, 1, 2, (SplitPane[]){{g->cols >= 100 ? 48 : g->cols / 2, 32}, {0, 35}});
}

static int build_filtered(const CatalogProgress *p, int out[CATALOG_PROBLEMS])
{
    int n = 0;
    for (int i = 0; i < catalog_count(); i++) {
        const CatalogProblem *cp = catalog_at(i);
        if (p->filter_diff >= 0 && (int)cp->diff != p->filter_diff) continue;
        if (p->filter_tag >= 0 && (cp->tags & (1u << p->filter_tag)) == 0) continue;
        out[n++] = i;
    }
    return n;
}

static PaletteIndex diff_color(CatalogDiff d)
{
    return d == CAT_EASY ? PAL_SIGNAL : d == CAT_MEDIUM ? PAL_AMBER : PAL_FAULT;
}

static const char *diff_short(CatalogDiff d, Lang lang)
{
    if (lang == LANG_EN) {
        return d == CAT_EASY ? "E" : d == CAT_MEDIUM ? "M" : "H";
    }
    return d == CAT_EASY ? "F" : d == CAT_MEDIUM ? "M" : "D";
}

void catalog_enter(App *app)
{
    (void)app;
    catalog_set_active(-1);
    show_hint = HINT_OFF;
}

/* Back to the first of a new list. */
static void refilter(CatalogProgress *p, int diff, int tag)
{
    p->filter_diff = diff;
    p->filter_tag = tag;
    p->selected = 0;
    show_hint = HINT_OFF;
}

static void select_problem(CatalogProgress *p, int at)
{
    p->selected = at;
    show_hint = HINT_OFF;
}

/* What a key asks of the screen itself. False if it is none of these. */
static bool view_keys(CatalogProgress *p)
{
    if (key_ctrl()) {
        return false;
    }
    if (IsKeyPressed(KEY_A)) {
        show_achievements = !show_achievements;
    } else if (IsKeyPressed(KEY_D)) {
        refilter(p, (p->filter_diff + 2) % (CAT_DIFF_COUNT + 1) - 1, p->filter_tag);
    } else if (IsKeyPressed(KEY_T)) {
        refilter(p, p->filter_diff, (p->filter_tag + 2) % (CATALOG_TAG_COUNT + 1) - 1);
    } else if (IsKeyPressed(KEY_R)) {
        refilter(p, -1, -1);
    } else if (IsKeyPressed(KEY_H)) {
        show_hint = mentor_more((Subject){ACTIVITY_PROBLEM, catalog_shown()}, show_hint);
    } else {
        return false;
    }
    return true;
}

static bool arrow_keys(CatalogProgress *p, int count)
{
    if (key_hit(KEY_UP) && p->selected > 0) {
        select_problem(p, p->selected - 1);
    } else if (key_hit(KEY_DOWN) && p->selected + 1 < count) {
        select_problem(p, p->selected + 1);
    } else {
        return false;
    }
    return true;
}

static void open_problem(App *app, int problem)
{
    beeper_play(&app->beeper, BEEP_TICK);
    studio_open_catalog(app, problem);
}

int catalog_shown(void)
{
    int list[CATALOG_PROBLEMS];
    const CatalogProgress *p = catalog_progress();
    const int count = build_filtered(p, list);
    return p->selected >= 0 && p->selected < count ? list[p->selected] : -1;
}

/* The first row that keeps the selected one in the middle. */
static int first_shown(int selected, int count, int rows)
{
    int first = selected - rows / 2;
    if (first > count - rows) first = count - rows;
    return first < 0 ? 0 : first;
}

/* The wheel walks the list; a click selects, and another one opens. */
static bool pointer_opens(App *app, CatalogProgress *p, int count, int list_width)
{
    const Grid *g = &app->grid;
    const GridPointer m = app->pointer;
    if (count == 0 || m.x < 1 || m.x >= list_width - 1 || m.y < 4 || m.y >= g->rows - 2) {
        return false;
    }
    if (m.wheel > 0 && p->selected > 0) p->selected--;
    if (m.wheel < 0 && p->selected + 1 < count) p->selected++;
    const int at = first_shown(p->selected, count, g->rows - 6) + (m.y - 4);
    if (!m.pressed || at >= count) {
        return false;
    }
    if (at == p->selected && !show_achievements) {
        return true;
    }
    select_problem(p, at);
    show_achievements = false;
    beeper_play(&app->beeper, BEEP_KEY);
    return false;
}

static void leave_or_close(App *app)
{
    if (show_achievements) {
        show_achievements = false;
        beeper_play(&app->beeper, BEEP_KEY);
    } else {
        app->next_scene = SCENE_DESK;
    }
}

void catalog_update(App *app, double dt)
{
    (void)dt;
    CatalogProgress *p = catalog_progress();
    int list[CATALOG_PROBLEMS];
    const int count = build_filtered(p, list);
    if (p->selected < 0) p->selected = 0;
    if (count > 0 && p->selected >= count) p->selected = count - 1;

    if (IsKeyPressed(KEY_ESCAPE)) {
        leave_or_close(app);
        return;
    }
    if (view_keys(p) || arrow_keys(p, count)) {
        beeper_play(&app->beeper, BEEP_KEY);
    } else if ((key_enter() || IsKeyPressed(KEY_SPACE)) && count > 0 && !show_achievements) {
        open_problem(app, list[p->selected]);
        return;
    }
    const SplitRow columns = cat_columns(&app->grid);
    if (pointer_opens(app, p, count, columns.size[0])) {
        open_problem(app, list[p->selected]);
        return;
    }
    key_discard_text();
}

static void draw_achievements_pane(Grid *g, const CatalogProgress *p, int rx, int rw, int win_h, Lang lang)
{
    int ry = 4;
    grid_print_n(g, rx, ry++, tr(S_CAT_ACH_HDR), rw, ink(PAL_AMBER));
    grid_print_n(g, rx, ry++, tr(S_CAT_ACH_NOTE), rw, ink(PAL_DIM));
    /* a line of air when every achievement still fits, two lines each */
    const int air = win_h >= 9 + 2 * catalog_achievement_count() ? 1 : 0;
    ry += air;

    char sums[128];
    snprintf(sums, sizeof sums,
             lang == LANG_EN ? "Easy %d/%d · Med %d/%d · Hard %d/%d"
                             : "Fácil %d/%d · Médio %d/%d · Difícil %d/%d",
             catalog_solved_count(p, CAT_EASY), catalog_total(CAT_EASY),
             catalog_solved_count(p, CAT_MEDIUM), catalog_total(CAT_MEDIUM),
             catalog_solved_count(p, CAT_HARD), catalog_total(CAT_HARD));
    grid_print_n(g, rx, ry++, sums, rw, ink(PAL_SIGNAL));
    ry += air;

    for (int i = 0; i < catalog_achievement_count() && ry + 1 < win_h + 2; i++) {
        const CatalogAchievement *a = catalog_achievement_at(i);
        bool got = (p->unlocked_mask & (1u << i)) != 0;
        const char *mark = got ? "\xe2\x99\xa6" /* ♦ */ : "\xe2\x97\x8b" /* ○ */;
        char line[128];
        snprintf(line, sizeof line, "%s %s", mark, a->title[lang]);
        grid_print_n(g, rx, ry++, line, rw, ink(got ? PAL_SIGNAL : PAL_DIM));
        grid_print_n(g, rx + 2, ry++, a->desc[lang], rw - 2, ink(got ? PAL_PHOSPHOR : PAL_DIM));
    }
}

/* The title, and how much is solved. */
static void draw_catalog_bar(Grid *g, const CatalogProgress *p)
{
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_CAT_TITLE), bar);
    char stats[80];
    snprintf(stats, sizeof stats, tr(S_CAT_STATS),
             catalog_solved_count(p, -1), catalog_count(),
             catalog_achievement_unlocked_count(p), catalog_achievement_count());
    grid_print(g, g->cols - (int)strlen(stats) - 2, 0, stats, style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE));
}

static void draw_filters(Grid *g, const CatalogProgress *p, Lang lang)
{
    char filters[160], all[32];
    snprintf(all, sizeof all, lang == LANG_EN ? "All (%dE/%dM/%dH)" : "Todas (%dF/%dM/%dD)",
             catalog_total(CAT_EASY), catalog_total(CAT_MEDIUM), catalog_total(CAT_HARD));
    const char *dname = p->filter_diff < 0
        ? all
        : catalog_diff_name((CatalogDiff)p->filter_diff, lang);
    const char *tname = p->filter_tag < 0
        ? (lang == LANG_EN ? "All" : "Todas")
        : catalog_tag_name(p->filter_tag, lang);
    snprintf(filters, sizeof filters,
             lang == LANG_EN ? " [D] Diff: %-17s  [T] Tag: %-14s  [A] Achievements  [R] Reset"
                             : " [D] Dif: %-19s  [T] Tag: %-14s  [A] Conquistas    [R] Limpar",
             dname, tname);
    grid_print_n(g, 0, 1, filters, g->cols - 1, ink(PAL_AMBER));
}

/* A problem in the list: solved or not, how hard, and its title. */
static void draw_catalog_row(Grid *g, const CatalogProgress *p, int idx, bool sel, int y, int lw, Lang lang)
{
    const CatalogProblem *cp = catalog_at(idx);
    const CatalogEntry *e = &p->entry[idx];
    const char *mark = (e->solved && e->under_par) ? "\xe2\x99\xa6" /* ♦ */
                     : e->solved                   ? "\xe2\x97\x8f" /* ● */
                                                   : "\xc2\xb7";    /* · */
    Style row_st = sel ? style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE)
                 : e->solved ? ink(PAL_SIGNAL)
                             : ink(PAL_PHOSPHOR);
    grid_hline(g, 2, y, lw - 4, ' ', row_st);
    char tag_c[8];
    snprintf(tag_c, sizeof tag_c, "[%s]", diff_short(cp->diff, lang));
    grid_print(g, 2, y, mark, row_st);
    grid_print(g, 4, y, tag_c, sel ? row_st : ink(diff_color(cp->diff)));
    char title_line[96];
    snprintf(title_line, sizeof title_line, "%2d. %s", idx + 1, cp->mission.title[lang]);
    grid_print_n(g, 8, y, title_line, lw - 11, row_st);
}

static void draw_catalog_list(Grid *g, const CatalogProgress *p, const int *list, int count, int lw, int win_h, Lang lang)
{
    char list_title[64];
    snprintf(list_title, sizeof list_title, tr(S_CAT_LIST), count);
    grid_window(g, 0, 2, lw, win_h, list_title, BOX_SINGLE, ink(PAL_PHOSPHOR));

    int rows = win_h - 3;
    if (rows < 1) rows = 1;
    const int first = first_shown(p->selected, count, rows);

    if (count == 0) {
        grid_print_wrapped(g, 2, 4, lw - 4, 3, tr(S_CAT_EMPTY), ink(PAL_DIM));
    }
    for (int i = first; i < count && i < first + rows; i++) {
        draw_catalog_row(g, p, list[i], i == p->selected, 4 + (i - first), lw, lang);
    }
}

/* What the chosen problem asks, and how it went. */
static void draw_problem(Grid *g, const CatalogProgress *p, int idx, int right_x, int right_w, int win_h, Lang lang)
{
    const CatalogProblem *cp = catalog_at(idx);
    const CatalogEntry *e = &p->entry[idx];
    grid_window(g, right_x, 2, right_w, win_h, cp->mission.title[lang], BOX_SINGLE, ink(PAL_PHOSPHOR));
    int rx = right_x + 2;
    int rw = right_w - 4;
    int ry = 4;

    char meta[128];
    snprintf(meta, sizeof meta, "%s  \xc2\xb7  %s  \xc2\xb7  Par: %d",
             catalog_diff_name(cp->diff, lang), cp->complexity, cp->mission.par);
    grid_print_n(g, rx, ry++, meta, rw, ink(diff_color(cp->diff)));

    char tags_buf[128];
    catalog_format_tags(cp->tags, lang, tags_buf, sizeof tags_buf);
    grid_print_n(g, rx, ry++, tags_buf, rw, ink(PAL_NOTE));
    ry++;

    /* the hint takes the place of what can wait: a small grid has no room for all */
    if (!show_hint) ry += grid_print_wrapped(g, rx, ry, rw, 2, tr(S_CAT_ACH_NOTE), ink(PAL_DIM)) + 1;

    ry += grid_print_wrapped(g, rx, ry, rw, 9, cp->mission.brief[lang], ink(PAL_PHOSPHOR)) + 1;

    grid_print_n(g, rx, ry++, tr(S_CAT_EXAMPLE), rw, ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 2, cp->example[lang], ink(PAL_SIGNAL)) + 1;

    if (e->solved && !show_hint) {
        char rec[128];
        snprintf(rec, sizeof rec, tr(e->under_par ? S_CAT_SOLVED_PAR : S_CAT_SOLVED),
                 e->best_steps, cp->mission.par);
        grid_print_n(g, rx, ry++, rec, rw, ink(PAL_SIGNAL));
        ry++;
    }

    const int cta_y = g->rows - 3;
    if (show_hint && ry + 1 < cta_y) {
        char hint[LADDER_TEXT], heading[80];
        ladder_text((Subject){ACTIVITY_PROBLEM, idx}, show_hint, hint, sizeof hint);
        snprintf(heading, sizeof heading, tr(S_CAT_HINT_HDR), (int)show_hint, (int)HINT_PARTIAL, ladder_name(show_hint));
        grid_print_n(g, rx, ry++, heading, rw, ink(PAL_AMBER));
        grid_print_wrapped(g, rx, ry, rw, cta_y - ry, hint, ink(PAL_NOTE));
    }

    Style cta = style_of(PAL_BG, PAL_AMBER, ATTR_NONE);
    grid_hline(g, rx, cta_y, rw, ' ', cta);
    grid_print_n(g, rx + 2, cta_y, tr(S_CAT_OPEN_CTA), rw - 3, cta);
}

void catalog_draw(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    const CatalogProgress *p = catalog_progress();
    grid_clear(g, ink(PAL_PHOSPHOR));

    draw_catalog_bar(g, p);
    draw_filters(g, p, lang);

    const SplitRow columns = cat_columns(g);
    const int lw = columns.size[0], right_x = columns.at[1], right_w = columns.size[1];
    int win_h = g->rows - 3;

    int list[CATALOG_PROBLEMS];
    int count = build_filtered(p, list);

    draw_catalog_list(g, p, list, count, lw, win_h, lang);

    /* Right pane: problem details OR achievements */
    if (show_achievements || count == 0) {
        grid_window(g, right_x, 2, right_w, win_h, tr(S_CAT_ACH_WIN), BOX_SINGLE, ink(PAL_AMBER));
        draw_achievements_pane(g, p, right_x + 2, right_w - 4, win_h, lang);
    } else {
        draw_problem(g, p, list[p->selected], right_x, right_w, win_h, lang);
    }

    const Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    split_show(g, &columns, 2, g->rows - 2);

    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar_dim);
    grid_print_n(g, 1, g->rows - 1, tr(S_CAT_HELP), g->cols - 2, bar_dim);
}
