#include "scenes/arena/side_panels.h"

#include <stdio.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/bot.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "story/story.h"
#include "guide/trail.h"
#include "scenes/arena/round_view.h"
#include "scenes/arena/run_view.h"
#include "scenes/arena/stock_view.h"
#include "scenes/arena/ui.h"
#include "scenes/code_line.h"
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

static const struct {
    const char *id, *strategy[LANG_COUNT], *algorithm[LANG_COUNT];
} hints[] = {
    {"passo", {"Siga a seta até a marca.", "Follow the arrow to the mark."},
     {"A cada turno, avance uma casa em x.", "Increase x by one tile each turn."}},
    {"curva", {"Observe a casa da frente.", "Inspect the next tile."},
     {"Se a direita estiver livre, avance. Senão, desça.", "Go right if clear. Otherwise go down."}},
    {"entrega", {"Separe coleta e volta.", "Separate gathering from returning."},
     {"Carga cheia? Volte até ficar ao lado do ninho, depois entregue.", "Full load? Return beside the nest, then deliver."}},
    {"dentes", {"O perigo pode vir de qualquer lado.", "Danger can come from any side."},
     {"Examine as quatro direções. Ataque o primeiro inimigo e pare.", "Scan four directions. Attack the first enemy and stop."}},
    {"caminho", {"Use o mesmo guia na ida e na volta.", "Use one guide in both directions."},
     {"Compare x com o destino. Quando forem iguais, compare y.", "Compare x to the target. When equal, compare y."}},
    {"rota", {"Anote cada passo do mapa.", "Write down each step."},
     {"Consulte uma posição por turno. Confira o tamanho do vetor.", "Read one entry per turn. Check the array length."}},
    {"radar", {"A busca precisa devolver duas coordenadas.", "Return both coordinates from the search."},
     {"Ao achar migalhas, escreva x e y nos endereços recebidos.", "When crumbs appear, write x and y at the given addresses."}},
    {"bilhete", {"O fim de um texto tem uma marca.", "The end of a text has a mark."},
     {"Antes de ler a letra, confira se é '\\0'. Se for, comece o próximo bilhete.", "Before reading the letter, check for '\\0'. If it is there, start the next note."}},
    {"migalhas", {"Siga a carga para escolher o destino.", "Choose a target based on cargo."},
     {"Vazio, procure comida. Cheio, volte e descarregue ao lado do ninho.", "Seek food when empty. Return and drop next to the nest when full."}},
    {"desvio", {"Mantenha a mesma parede ao lado.", "Keep the same wall beside you."},
     {"Tente direita, frente, esquerda e volta, nessa ordem.", "Try right, ahead, left and back in that order."}},
    {"fio", {"Desfaça primeiro o último passo.", "Undo the latest step first."},
     {"Leia o topo, reduza a pilha e inverta a direção lida.", "Read the top, shrink the stack and reverse the direction."}},
    {"busca", {"Visite os vizinhos mais próximos antes dos distantes.", "Visit near neighbours before distant ones."},
     {"Marque ao descobrir, insira no fim e retire do início.", "Mark on discovery, append at the tail and take from the head."}},
    {"ordens", {"Cada rato retira uma tarefa.", "Each rat takes one job."},
     {"Leia a próxima ordem e avance o índice comum uma vez.", "Read the next order and advance the shared index once."}},
    {"estados", {"Voltar é uma fase da viagem.", "Returning is a phase of the trip."},
     {"Ao encher, inicie a volta. Só entregue ao chegar ao destino.", "Return on full load. Deliver only at the destination."}},
    {"reflexos", {"O próximo estado é o que a função devolve.", "The next state is what the function returns."},
     {"Chame a função do estado atual e guarde a resposta para o próximo turno.", "Call the function of the current state and keep its answer for the next turn."}},
    {"papeis", {"Escolha a função pelo número do rato.", "Choose the function by the rat's number."},
     {"Um guarda e dois que colhem. O resto da divisão reparte os papéis.", "One guard and two gatherers. The remainder deals out the roles."}},
    {"alarme", {"Um aviso precisa de hora e lugar.", "An alert needs time and place."},
     {"Reserve zero para nunca. Grave o turno mais um, depois x e y.", "Reserve zero for never. Store turn plus one, then x and y."}},
    {"planos", {"Escolha entre colher e proteger.", "Choose between gathering and guarding."},
     {"Procure um inimigo visível antes de selecionar o plano.", "Look for a visible enemy before choosing the plan."}},
    {"forte", {"Observe a integridade da torre.", "Check the tower's integrity."},
     {"Construa, repare até 100% e só então reforce.", "Build, repair to 100%, then reinforce."}},
    {"vigia", {"Abra o caminho antes de equipar.", "Clear the path before equipping."},
     {"Desarme a cola, pegue a mochila e proteja a próxima casa.", "Disarm glue, pick up the bag and guard the next tile."}},
    {"folego", {"Entregar também recupera energia.", "Deliveries also restore energy."},
     {"Se tiver carga e faltar fôlego, entregue antes de colher de novo.", "With cargo and no breath, deliver before gathering again."}},
    {"remessa", {"Planeje o gasto no fim da rodada.", "Plan spending at round end."},
     {"Entregue a carga e confira o estoque antes de recrutar.", "Deliver the load and check stock before recruiting."}},
    {"rodadas", {"Cada rodada muda uma regra: pergunte qual é antes de agir.", "Each round changes a rule: ask which one before acting."},
     {"Compare event() com os nomes de rodada e mude o plano só quando ela virar.", "Compare event() with the round names and change the plan only when it turns."}},
    {"achados", {"Nem todo item tem o mesmo valor.", "Items differ in value."},
     {"Dê a maior nota à mochila e a segunda à lâmpada.", "Rank the bag first and the lamp second."}},
};

static const char *field_guidance(const ArenaField *f, FieldHint level, Lang lang, int stage)
{
    if (level == HINT_CODE) return f->hint[lang];
    for (size_t i = 0; i < sizeof hints / sizeof hints[0]; i++) {
        if (strcmp(f->scenario->id, hints[i].id)) continue;
        if (level == HINT_STRATEGY) return hints[i].strategy[lang];
        if (level == HINT_ALGORITHM) return hints[i].algorithm[lang];
    }
    return trail_idea(stage);
}

int objective_draw(const ArenaSession *s, Grid *g, int x, int y, int w, int h, int scroll)
{
    const Style *st = arena_styles();
    const Arena *a = &s->match.arena;
    Lang lang = i18n_lang();
    char line[300];
    int last = y + h - 2;
    int row = y + 1;
    int chap = story_active();
    if (chap >= 0) {
        const StoryChapter *c = story_at(chap);
        const StoryDrama *dr = story_drama_at(chap);
        snprintf(line, sizeof line, "%s", c->title[lang]);
        grid_window(g, x, y, w, h, line, BOX_SINGLE,
                    a->outcome == OUTCOME_WON ? st[ST_WARM] : a->outcome != OUTCOME_RUNNING ? st[ST_FAULT] : st[ST_FRAME]);
        if (a->outcome == OUTCOME_WON) {
            row += grid_print_wrapped(g, x + 2, row, w - 4, last - row, dr->win_next[lang], st[ST_WARM]);
        } else if (a->outcome != OUTCOME_RUNNING) {
            row += grid_print_wrapped(g, x + 2, row, w - 4, last - row, dr->fail_next[lang], st[ST_FAULT]);
        } else if (s->hint_level != HINT_OFF) {
            row += grid_print_wrapped(g, x + 2, row, w - 4, last - row, c->hint[lang], st[ST_WARM]);
        } else {
            row += grid_print_wrapped(g, x + 2, row, w - 4, last - row, c->objective[lang], st[ST_TEXT]);
            if (row < last) {
                grid_print_wrapped(g, x + 2, row, w - 4, last - row, c->commands[lang], st[ST_WARM]);
            }
        }
        snprintf(line, sizeof line, tr(S_AR_PROGRESS), arena_progress(a), a->goal, a->turn, a->max_turns);
        grid_print_n(g, x + 2, last, line, w - 4, st[a->outcome == OUTCOME_WON ? ST_TEXT : ST_DIM]);
        return 0;
    }
    const ArenaField *f = field_at(s->field);
    int stage = trail_of(STAGE_FIELD, s->field);
    snprintf(line, sizeof line, tr(S_AR_WIN_GOAL), stage + 1, trail_count());
    grid_window(g, x, y, w, h, line, BOX_SINGLE, st[ST_FRAME]);
    FieldHint level = a->run || session_battle(s) ? HINT_OFF : s->hint_level;
    HintPage page = {g, x + 2, row, w - 4, last - row, scroll > 0 && level ? scroll : 0, 0};
    if (level && level != HINT_API) {
        static const char *const titles[][LANG_COUNT] = {
            {"", ""}, {"Conceito", "Concept"}, {"Estratégia", "Strategy"}, {"API", "API"},
            {"Algoritmo", "Algorithm"}, {"Implementação", "Implementation"}
        };
        snprintf(line, sizeof line, "%d/5 %s · %s", (int)level, titles[level][lang],
                 field_guidance(f, level, lang, stage));
        hint_text(&page, line, st[ST_WARM]);
    } else if (level == HINT_API) {
        draw_api(f, &page, st);
    } else {
        row += grid_print_wrapped(g, x + 2, row, w - 4, last - row, f->brief[lang], st[ST_TEXT]);
        if (row < last && !a->run && level_rules(level_now())->hints) {
            snprintf(line, sizeof line, tr(S_STUDIO_IDEA), experiment(a, f->scenario->id, lang, stage));
            grid_print_wrapped(g, x + 2, row, w - 4, last - row, line, st[ST_WARM]);
        }
    }
    int limit = page.rows > page.height ? page.rows - page.height : 0;
    if (page.top > limit) return objective_draw(s, g, x, y, w, h, limit);
    if (limit) {
        grid_print(g, x + 2, y + h - 1, scroll < 0 ? "F1 PgUp/PgDn" : "PgUp/PgDn", st[ST_WARM]);
        if (page.top) grid_put(g, x + w - 2, row, 0x2191, st[ST_WARM]);
        if (page.top < limit) grid_put(g, x + w - 2, last - 1, 0x2193, st[ST_WARM]);
    }
    snprintf(line, sizeof line, tr(S_AR_PROGRESS), arena_progress(a), a->goal, a->turn, a->max_turns);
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
