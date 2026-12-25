#include "scenes/arena/side_panels.h"

#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/bot.h"
#include "arena/word_help.h"
#include "core/text.h"
#include "core/i18n.h"
#include "story/story.h"
#include "guide/ladder.h"
#include "guide/trail.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"
#include "scenes/code_line.h"
#include "scenes/mentor_view.h"
#include "scenes/todo_notes.h"
#include "term/utf8.h"

/* --- objective --------------------------------------------------------------------- */

/* Small experiments before showing a solution. */
static const char *experiment(const Arena *a, const char *id, Lang lang, int stage)
{
    bool pt = lang == LANG_PT;
    if (strcmp(id, "passo") == 0)
        return pt ? "F2 abre bot.c. move(EAST); soma 1 a x. Teste com F7."
                  : "F2 opens bot.c. move(EAST); adds 1 to x. Test with F7.";
    if (strcmp(id, "curva") == 0) {
        if (a->units[0].x == 5)
            return pt ? "Há uma parede à direita. Qual ação roda se o if falha?"
                      : "There is a wall on the right. What runs if the test fails?";
        return pt ? "look lê a casa. move anda. Veja o if no 4º turno com F7."
                  : "look reads a tile. move steps. Watch the if on turn 4 with F7.";
    }
    if (strcmp(id, "entrega") == 0)
        return a->units[0].cargo == a->units[0].cargo_max
            ? (pt ? "Carga cheia. Teste a casa a oeste antes de entregar."
                  : "Full load. Check the tile to the west before dropping.")
            : (pt ? "gather(EAST); pega 1. Só drop soma ao placar."
                  : "gather(EAST); takes 1. Only drop adds to your score.");
    if (strcmp(id, "dentes") == 0)
        return pt ? "Teste d de 0 a 3. Após attack(d); use return;"
                  : "Try d from 0 to 3. After attack(d); use return;";
    if (strcmp(id, "busca") == 0)
        return pt ? "Marque a casa ao entrar na fila. Visite por distância."
                  : "Mark a tile when queued. Visit in distance order.";
    if (a->goal_kind == GOAL_FORTIFY)
        return pt ? "Se work_left ainda é positivo, continue a obra."
                  : "If work_left is positive, keep building.";
    if (a->goal_kind == GOAL_GUARD)
        return pt ? "O engenheiro desmonta sem risco. A cola custa 2 sucatas."
                  : "Engineers disarm safely. Glue costs 2 scrap.";
    if (a->goal_kind == GOAL_RECOVER) {
        const Unit *rat = &a->units[0];
        if (!rat->breath && rat->cargo)
            return pt ? "Fôlego zero. Entregue agora, mesmo com só 1 byte."
                      : "No breath. Deliver now, even with just 1 byte.";
        if (rat->cargo == rat->cargo_max)
            return pt ? "Carga cheia. Falta entregar a oeste do rato."
                      : "Full load. Deliver to the west of the rat.";
        return pt ? "Sem fôlego? stay() dá 4. drop no ninho dá 10 e entrega."
                  : "Tired? stay() gives 4. drop at the nest gives 10 and delivers.";
    }
    if (a->goal_kind == GOAL_SUPPLY)
        return pt ? "round_left() vale 1 no último turno. WORKER custa 6."
                  : "round_left() is 1 on the last turn. WORKER costs 6.";
    return trail_idea(stage);
}

/* True if the word appears in the code as a whole name. */
static bool word_used(const char *code, const char *word)
{
    size_t n = strlen(word);
    for (const char *p = strstr(code, word); p != NULL; p = strstr(p + n, word)) {
        char before = p == code ? ' ' : p[-1];
        char after = p[n];
        bool left = !((before >= 'a' && before <= 'z') || (before >= 'A' && before <= 'Z') ||
                      (before >= '0' && before <= '9') || before == '_');
        bool right = !((after >= 'a' && after <= 'z') || (after >= 'A' && after <= 'Z') ||
                       (after >= '0' && after <= '9') || after == '_');
        if (left && right) {
            return true;
        }
    }
    return false;
}

/* The API words the starter already uses, with what each one does: the
 * third level of the training hints. */
/* Measure and draw the same wrapped lines, even across API entries. */
typedef struct {
    Grid *grid;
    int x, y, width, height, top, rows;
} HintPage;

static void hint_text(HintPage *page, const char *text, Style style)
{
    int start = page->rows - page->top;
    int skip = start < 0 ? -start : 0;
    int offset = start > 0 ? start : 0;
    int length = grid_print_wrapped(NULL, 0, 0, page->width, (int)strlen(text) + 1, text, style);
    if (skip < length && offset < page->height) {
        grid_print_slice(page->grid, page->x, page->y + offset, page->width, skip, page->height - offset, text, style);
    }
    page->rows += length;
}

static void draw_api(const ArenaField *f, HintPage *page, const Style *st)
{
    hint_text(page, tr(S_AR_API_USED), st[ST_WARM]);
    int count = 0;
    const KnownWord *words = bot_words(&count);
    for (int i = 0; i < count; i++) {
        char help[400];
        if (word_used(*f->starter, words[i].name) && word_help_basic(words[i].name, help, sizeof help)) {
            char line[500];
            snprintf(line, sizeof line, "%s: %s", words[i].name, help);
            hint_text(page, line, st[ST_TEXT]);
        }
    }
}

/* The hint asked for, from the ladder every module shares. */
static void draw_ladder(HintPage *page, Subject subject, HintLevel level, const Style *st)
{
    char text[LADDER_TEXT];
    char line[LADDER_TEXT + 40];
    ladder_text(subject, level, text, sizeof text);
    snprintf(line, sizeof line, "%d/%d %s · %s", (int)level, (int)HINT_PARTIAL, ladder_name(level), text);
    hint_text(page, line, st[ST_WARM]);
}

/* The next step, from the code and the match as they are, with the field's
 * idea under how things stand. known is on the panel already, and is not
 * said twice. */
static void draw_now(HintPage *page, const char *known, const char *idea)
{
    static MentorBrief brief; /* large */
    NowLine lines[NOW_LINES];
    memset(&brief, 0, sizeof brief);
    arena_brief(&brief);
    const int count = coach_now(brief.tasks, brief.task_count, lines);
    for (int i = 0; i < count; i++) {
        const size_t said = i == 0 && strncmp(lines[0].text, known, strlen(known)) == 0 ? strlen(known) : 0;
        const char *rest = lines[i].text + said + strspn(lines[i].text + said, " ");
        if (rest[0] == 0) {
            continue;
        }
        char text[sizeof lines[0].text + 16];
        snprintf(text, sizeof text, "%s%s", i == 0 ? tr(S_NW_TITLE) : "", i == 0 ? ": " : "");
        snprintf(text + strlen(text), sizeof text - strlen(text), "%s", rest);
        hint_text(page, text, arena_ink(now_color(lines[i].kind)));
        if (idea != NULL && (i + 1 == count || lines[i + 1].kind > NOW_SEEN)) {
            hint_text(page, idea, arena_styles()[ST_WARM]);
            idea = NULL;
        }
    }
}

/* What to do in a chapter: the next step, its objective and its words. */
static void draw_chapter(HintPage *page, const StoryChapter *c, bool beside, const Style *st)
{
    if (beside) {
        draw_now(page, c->objective[i18n_lang()], NULL);
    }
    hint_text(page, c->objective[i18n_lang()], st[ST_TEXT]);
    if (!beside) {
        draw_now(page, c->objective[i18n_lang()], NULL);
    }
    hint_text(page, c->commands[i18n_lang()], st[ST_WARM]);
}

/* Beside the editor there are few rows: there, the next step comes first. */
static void draw_field(HintPage *page, const ArenaSession *s, bool beside, const Style *st)
{
    const Arena *a = &s->match.arena;
    const ArenaField *f = field_at(s->field);
    const char *brief = f->brief[i18n_lang()];
    char line[300];
    snprintf(line, sizeof line, tr(S_STUDIO_IDEA), experiment(a, f->scenario->id, i18n_lang(), trail_of(STAGE_FIELD, s->field)));
    const char *idea = !a->run && level_rules(level_now())->hints ? line : NULL;
    if (beside) {
        draw_now(page, brief, idea);
    }
    hint_text(page, brief, st[ST_TEXT]);
    if (!beside) {
        draw_now(page, brief, idea);
    }
}

/* After the end of a chapter's match. */
static void draw_ending(HintPage *page, const Arena *a, int chapter, const Style *st)
{
    const StoryDrama *drama = story_drama_at(chapter);
    const bool won = a->outcome == OUTCOME_WON;
    hint_text(page, won ? drama->win_next[i18n_lang()] : drama->fail_next[i18n_lang()], st[won ? ST_WARM : ST_FAULT]);
}

static void objective_text(const ArenaSession *s, HintPage *page, bool beside, const Style *st)
{
    const Arena *a = &s->match.arena;
    const int chapter = story_active();
    const HintLevel level = a->run || session_battle(s) ? HINT_OFF : s->hint_level;
    if (a->outcome != OUTCOME_RUNNING) {
        hint_text(page, tr(S_MN_SUMMARY), st[ST_DIM]);
    }
    if (chapter >= 0 && (a->outcome == OUTCOME_WON || (a->outcome != OUTCOME_RUNNING && level <= HINT_CONCEPT))) {
        draw_ending(page, a, chapter, st);
    } else if (level != HINT_OFF) {
        draw_ladder(page, session_subject(s), level, st);
        if (level == HINT_STRUCTURE && chapter < 0) {
            draw_api(field_at(s->field), page, st);
        }
    } else if (chapter >= 0) {
        draw_chapter(page, story_at(chapter), beside, st);
    } else {
        draw_field(page, s, beside, st);
    }
}

static Style frame_style(const Arena *a, bool chapter, const Style *st)
{
    if (!chapter || a->outcome == OUTCOME_RUNNING) {
        return st[ST_FRAME];
    }
    return st[a->outcome == OUTCOME_WON ? ST_WARM : ST_FAULT];
}

int objective_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h, int scroll, bool *more)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const int chapter = story_active();
    const int row = y + 1, last = y + h - 2;
    char line[300];
    if (chapter >= 0) {
        snprintf(line, sizeof line, "%s", story_at(chapter)->title[i18n_lang()]);
    } else {
        snprintf(line, sizeof line, tr(S_AR_WIN_GOAL), trail_of(STAGE_FIELD, s->field) + 1, trail_count());
    }
    grid_window(g, x, y, w, h, line, BOX_SINGLE, frame_style(a, chapter >= 0, st));
    HintPage page = {g, x + 2, row, w - 4, last - row, scroll > 0 ? scroll : 0, 0};
    objective_text(s, &page, scroll < 0, st);
    const int limit = page.rows > page.height ? page.rows - page.height : 0;
    if (page.top > limit) return objective_draw(s, g, x, y, w, h, limit, more);
    if (more != NULL) {
        *more = limit > 0;
    }
    if (limit) {
        grid_print(g, x + 2, y + h - 1, scroll < 0 ? "F1 PgUp/PgDn" : "PgUp/PgDn", st[ST_WARM]);
        if (page.top) grid_put(g, x + w - 2, row, 0x2191, st[ST_WARM]);
        if (page.top < limit) grid_put(g, x + w - 2, last - 1, 0x2193, st[ST_WARM]);
    }
    if (a->goal_kind == GOAL_RIVAL) {
        snprintf(line, sizeof line, tr(S_NW_SCORE), arena_score(a, SIDE_COLONY), arena_score(a, SIDE_RIVAL), a->turn, a->max_turns);
    } else {
        snprintf(line, sizeof line, tr(S_AR_PROGRESS), arena_progress(a), a->goal, a->turn, a->max_turns);
    }
    grid_print_n(g, x + 2, last, line, w - 4, st[a->outcome == OUTCOME_WON ? ST_TEXT : ST_DIM]);
    return page.top;
}

/* --- battle ------------------------------------------------------------------------- */

static void foe_line(const ArenaSession *s, char *out, size_t size)
{
    const Colony *home = &s->match.arena.colony[SIDE_COLONY];
    const Colony *rival = &s->match.arena.colony[SIDE_RIVAL];
    if (session_over(s) || home->visible[rival->nest_y][rival->nest_x]) {
        snprintf(out, size, tr(S_BT_FOE_SEEN), s->foe_name, rival->nest_hp > 0 ? rival->nest_hp : 0, NEST_HP);
    } else {
        snprintf(out, size, tr(S_BT_FOE_HIDDEN), s->foe_name);
    }
}

void battle_small_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    char line[200];
    snprintf(line, sizeof line, tr(S_BT_SMALL_TITLE), a->turn, a->max_turns);
    grid_pane(g, x, y, w, h, line, BOX_SINGLE, st[ST_FRAME]);
    snprintf(line, sizeof line, tr(S_BT_SMALL_1), c->stored, arena_score(a, SIDE_COLONY));
    grid_print_n(g, x + 2, y + 1, line, w - 3, st[ST_WARM]);
    snprintf(line, sizeof line, tr(S_ST_SMALL), c->goods[MAT_WOOD - 1], c->goods[MAT_STONE - 1], c->goods[MAT_SCRAP - 1]);
    grid_print_n(g, x + 2, y + 2, line, w - 3, st[ST_WARM]);
    snprintf(line, sizeof line, tr(S_BT_SMALL_2), c->nest_hp > 0 ? c->nest_hp : 0, NEST_HP, arena_population(a, SIDE_COLONY),
             arena_population_max(a, SIDE_COLONY));
    grid_print_n(g, x + 2, y + 3, line, w - 3, st[ST_TEXT]);
    snprintf(line, sizeof line, tr(S_BT_SMALL_3), arena_upkeep(a, SIDE_COLONY), c->debt);
    grid_print_n(g, x + 2, y + 4, line, w - 3, st[c->debt > 0 ? ST_FAULT : ST_DIM]);
    if (a->round_every > 0) {
        snprintf(line, sizeof line, tr(S_RD_SMALL), a->run ? task_name(a->task.kind) : round_name(a->now), arena_round_left(a));
        grid_print_n(g, x + 2, y + 5, line, w - 3, st[ST_WARM]);
    }
    foe_line(s, line, sizeof line);
    grid_print_wrapped(g, x + 2, y + 6, w - 3, h - 7, line, st[ST_DIM]);
}

void battle_advice(char *out, size_t size)
{
    static MentorBrief brief; /* large */
    memset(&brief, 0, sizeof brief);
    arena_brief(&brief);
    const CoachTask *t = coach_next(brief.tasks, brief.task_count);
    const char *more = t == NULL ? "" : t->how[0] != 0 ? t->how : t->seen;
    out[0] = 0;
    if (t != NULL) {
        text_append(out, size, tr(S_NW_TITLE));
        text_append(out, size, ": ");
        text_append(out, size, t->text);
        text_append(out, size, " ");
        text_append(out, size, more);
    }
}

void battle_state_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    const Colony *c = &a->colony[SIDE_COLONY];
    char line[200];
    snprintf(line, sizeof line, tr(S_BT_WIN_STATE), a->turn, a->max_turns);
    grid_pane(g, x, y, w, h, line, BOX_SINGLE, st[ST_FRAME]);
    stock_line(a, line, sizeof line);
    grid_print_n(g, x + 2, y + 1, line, w - 4, st[ST_WARM]);
    snprintf(line, sizeof line, tr(S_BT_STATE_2), arena_population(a, SIDE_COLONY), arena_population_max(a, SIDE_COLONY),
             arena_upkeep(a, SIDE_COLONY), UPKEEP_EVERY, bot_budget(a, SIDE_COLONY), c->debt);
    grid_print_n(g, x + 2, y + 2, line, w - 4, st[c->debt > 0 ? ST_FAULT : ST_TEXT]);
    bool danger = stock_plans(a, line, sizeof line);
    grid_print_n(g, x + 2, y + 3, line, w - 4, st[danger ? ST_FAULT : ST_DIM]);
    foe_line(s, line, sizeof line);
    grid_print_n(g, x + 2, y + 4, line, w - 4, st[ST_DIM]);
    a->run ? run_line(s, line, sizeof line) : round_line(s, line, sizeof line);
    grid_print_n(g, x + 2, y + 5, line, w - 4, st[ST_WARM]);
    if (h > 7) {
        int none = snprintf(line, sizeof line, "%s", tr(S_BT_WORKS));
        int n = none;
        for (int k = BUILD_STORE; k < BUILD_END && n < (int)sizeof line - 40; k++) {
            int count = arena_count(a, SIDE_COLONY, (Kind)k);
            n += count > 0 ? snprintf(line + n, sizeof line - (size_t)n, "  %s %d", kind_name((Kind)k), count) : 0;
        }
        if (n > none) {
            grid_print_n(g, x + 2, y + 6, line, w - 4, st[ST_DIM]);
        }
    }
    if (h > 8) {
        char advice[900];
        battle_advice(advice, sizeof advice);
        grid_print_wrapped(g, x + 2, y + 7, w - 4, h - 8, advice, st[ST_TEXT]);
    }
}

/* --- lens --------------------------------------------------------------------------- */

static void draw_rehearsal(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    char title[64];
    snprintf(title, sizeof title, tr(S_AR_WIN_HAND), s->match.arena.units[s->rat].id);
    grid_pane(g, x, y, w, h, title, BOX_SINGLE, st[ST_WARM]);
    int rows = h - 2;
    if (s->hand_count == 0) {
        grid_print_wrapped(g, x + 2, y + 1, w - 4, rows, tr(S_AR_HAND_HELP), st[ST_TEXT]);
        return;
    }
    int shown = s->hand_count < HAND_CALLS ? s->hand_count : HAND_CALLS;
    shown = shown < rows ? shown : rows;
    for (int i = 0; i < shown; i++) {
        const Intent *in = &s->hand[(s->hand_count - shown + i) % HAND_CALLS];
        char call[40];
        char line[48];
        arena_intent_text(in, call, sizeof call);
        snprintf(line, sizeof line, "%s;", call);
        bool newest = i == shown - 1;
        int n = grid_print(g, x + 2, y + 1 + i, line, newest ? arena_stamp(arena_op_color(in->kind)) : arena_ink(arena_op_color(in->kind)));
        if (newest) {
            grid_print_n(g, x + 4 + n, y + 1 + i, tr(S_AR_HAND_THIS), w - 6 - n, st[ST_DIM]);
        }
    }
}

static const char *next_line(const char *p)
{
    p = strchr(p, '\n');
    return p != NULL ? p + 1 : NULL;
}

void lens_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    if (s->by_hand) {
        draw_rehearsal(s, g, x, y, w, h);
        return;
    }
    const Style *st = arena_styles();
    const BotReport *r = &s->match.reports[s->rat];
    int action = r->failed ? r->error.line : r->intent.line;
    int file = r->acted_in;
    const char *path = r->error.file;
    const char *text = r->failed ? bot_source(session_program(s), path, &file) : bot_source_at(session_program(s), file, &path);
    char title[96 + WT_PATH_BYTES];
    char call[40];
    arena_intent_text(&r->intent, call, sizeof call);
    bool acted = text != NULL && action > 0;
    snprintf(title, sizeof title, tr(S_AR_WIN_LENS), s->match.arena.units[s->rat].id, r->failed ? tr(S_AR_ERR) : call,
             acted ? " · " : "", acted ? path : "");
    grid_pane(g, x, y, w, h, title, BOX_SINGLE, st[ST_FRAME]);
    if (!acted) {
        bool played = s->match.arena.turn > 0 && r->ran;
        grid_print_wrapped(g, x + 2, y + 1, w - 4, h - 2, tr(played ? S_AR_LENS_IDLE : S_AR_LENS_EMPTY), st[ST_DIM]);
        return;
    }
    int rows = h - 2;
    if (!r->failed && r->seen[0] != 0) { /* the values that led to the action */
        const int used = (int)utf8_length(r->seen) > w - 4 ? 2 : 1; /* a value is never cut in half */
        rows -= used;
        grid_print_wrapped(g, x + 2, y + h - 1 - used, w - 4, used, r->seen, st[ST_WARM]);
    }
    int first = action - rows / 2 > 1 ? action - rows / 2 : 1;
    int count;
    const KnownWord *words = bot_words(&count);
    bool in_comment = false;
    unsigned char kinds[BUFFER_LINE_BYTES];
    const char *p = text;
    for (int n = 1; p != NULL && *p != 0 && n < first + rows; n++, p = next_line(p)) {
        char line[BUFFER_LINE_BYTES];
        snprintf(line, sizeof line, "%.*s", (int)strcspn(p, "\n"), p);
        memset(kinds, 0, sizeof kinds);
        highlight_line(line, kinds, &in_comment, words, count);
        if (n < first) {
            continue;
        }
        int sy = y + 1 + n - first;
        bool here = n == action;
        bool ran = vm_line_ran(&r->lines, file, n);
        PaletteIndex bg = here ? PAL_CIRCUIT : PAL_BG;
        PaletteIndex color = r->failed ? PAL_FAULT : arena_op_color(r->intent.kind);
        char number[16];
        snprintf(number, sizeof number, "%3d", n);
        grid_hline(g, x + 1, sy, w - 2, ' ', style_of(PAL_SIGNAL, bg, ATTR_NONE));
        grid_print(g, x + 1, sy, number, style_of(here ? color : ran ? PAL_SIGNAL : PAL_DIM, bg, ATTR_NONE));
        grid_put(g, x + 5, sy, here ? 0x25B8 : ran ? 0x2502 : ' ', style_of(here ? color : PAL_PHOSPHOR, bg, ATTR_NONE));
        code_line_draw(g, x + 7, sy, 0, w - 9, line, kinds, bg);
        code_turns_draw(g, x + w - 2, sy, vm_line_turns(&r->lines, file, n), bg);
    }
}
