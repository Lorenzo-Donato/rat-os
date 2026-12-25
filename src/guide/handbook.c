#include "guide/handbook.h"

#include <stddef.h>
#include <string.h>

#include "term/utf8.h"

/* Not about one part of the game: they come last. */
static const HandbookPage last_pages[] = {
    {"dificuldade", {"Dificuldade", "Difficulty"},
     {"Escolha ao criar o jogo. Para mudar depois: Configurações, na tela inicial, ou a primeira tela da batalha. Nada se perde ao trocar.\n"
      "# Nas batalhas\n"
      "O programa do rival é o mesmo em todas. Muda quem o opera:\n"
      "  iniciante       erra 25 ordens em 100; metade dos novos\n"
      "                  códigos dele não compila e o para 5 turnos\n"
      "  intermediário   erra 5 em 100; 15 em 100, 3 turnos\n"
      "  avançado        erra 2 em 100; 8 em 100, 2 turnos\n"
      "  purista         nunca erra; só não vê o futuro\n"
      "Ele também demora a perceber que a rodada virou: 10, 6, 3 e 0 turnos, do iniciante ao purista.\n"
      "Retomar uma rodada pelo replay vale 3 vezes por batalha no iniciante, 1 no intermediário e nenhuma nos outros; passou disso, é treino. Na conquista, o setor que venceu você gasta parte do que tinha, menos no purista.\n"
      "No iniciante você também começa com 8 bytes a mais e sabe qual é o próximo evento sem radar; vitórias ali não valem recorde. No avançado, a rodada não sugere uma ideia. No purista, a rodada diz só o nome do evento.\n"
      "# No RatStudio\n"
      "- iniciante: as dicas chegam um degrau antes.\n"
      "- intermediário: pergunta, depois explicação, depois a dica da missão.\n"
      "- avançado: só a pergunta.\n"
      "- purista: só o caso em que o programa falhou.",
      "Choose it when you create the game. To change it later: Settings, on the title screen, or the first battle screen. Nothing is lost by changing.\n"
      "# In battles\n"
      "The rival's program is the same in all of them. What changes is who runs it:\n"
      "  beginner        25 orders in 100 go wrong; half of its new\n"
      "                  code does not build and stops it for 5 turns\n"
      "  intermediate    5 in 100; 15 in 100, 3 turns\n"
      "  advanced        2 in 100; 8 in 100, 2 turns\n"
      "  purist          never slips; it just cannot see the future\n"
      "It also takes a while to notice that the round turned: 10, 6, 3 and 0 turns, from beginner to purist.\n"
      "Taking a round up again from the replay counts 3 times a battle for a beginner, once for an intermediate and never for the others; beyond that it is practice. In the conquest, a sector that beat you spends part of what it had, except for a purist.\n"
      "As a beginner you also start with 8 bytes more and know the next event without a radar; wins there set no record. In advanced, the round suggests no idea. For a purist, a round tells only the event's name.\n"
      "# In RatStudio\n"
      "- beginner: hints come one step sooner.\n"
      "- intermediate: a question, then an explanation, then the mission's hint.\n"
      "- advanced: only the question.\n"
      "- purist: only the case where the program failed."},
     false},
    {"progresso", {"Fazenda, RatBrain e saves", "Farm, RatBrain and saves"},
     {"# Fazenda\n"
      "Cada missão concluída vira uma parcela que produz sozinha, mesmo com o jogo fechado, por até uma semana. Um programa com menos passos rende mais: de 1 a 3 por minuto. Cada parcela também paga 3 rodadas por dia.\n"
      "# RatBrain\n"
      "Em F6. Acompanha o domínio de cada assunto e seu erro mais comum, e sugere o próximo passo. Refazer de outro jeito uma missão que deu trabalho aumenta o domínio; rodar o mesmo programa de novo, não. Ele sugere, nunca tranca.\n"
      "# Saves\n"
      "São 6, na tela inicial (digite menu na mesa, ou ESC). O jogo salva sozinho: ao parar de escrever, ao rodar, ao trocar de tela e ao sair. Cada save tem suas missões, sua fazenda e seu projeto da Arena. Apagar um save é para sempre.",
      "# Farm\n"
      "Each finished mission becomes a plot that produces by itself, even with the game closed, for up to a week. A program with fewer steps yields more: 1 to 3 a minute. Each plot also pays 3 runs a day.\n"
      "# RatBrain\n"
      "In F6. It follows how well you know each subject and your most common mistake, and suggests the next step. Redoing a hard mission in another way raises the mastery; running the same program again does not. It suggests, it never locks.\n"
      "# Saves\n"
      "There are 6, on the title screen (type menu at the desk, or ESC). The game saves by itself: when you stop typing, when you run, when you change screens and when you leave. Each save has its missions, its farm and its Arena project. Deleting a save is forever."},
     false},
};

#define LAST_PAGES ((int)(sizeof last_pages / sizeof last_pages[0]))

static const struct {
    const HandbookPage *first;
    int count;
    const HandbookPage *(*list)(void); /* in place of first, for pages made from another module */
} parts[] = {
    {handbook_guide_pages, HANDBOOK_GUIDE_PAGES, NULL},
    {handbook_tool_pages, HANDBOOK_TOOL_PAGES, NULL},
    {handbook_basics_pages, HANDBOOK_BASICS_PAGES, NULL},
    {handbook_memory_pages, HANDBOOK_MEMORY_PAGES, NULL},
    {handbook_advanced_pages, HANDBOOK_ADVANCED_PAGES, NULL},
    {handbook_kernel_pages, HANDBOOK_KERNEL_PAGES, NULL},
    {handbook_arena_pages, HANDBOOK_ARENA_PAGES, NULL},
    {handbook_run_pages, HANDBOOK_RUN_PAGES, NULL},
    {handbook_colony_pages, HANDBOOK_COLONY_PAGES, NULL},
    {handbook_battle_pages, HANDBOOK_BATTLE_PAGES, NULL},
    {handbook_pattern_pages, HANDBOOK_PATTERN_PAGES, NULL},
    {NULL, HANDBOOK_MEMORIES_PAGES, handbook_memories_pages},
    {last_pages, LAST_PAGES, NULL},
};

int handbook_count(void)
{
    int count = 0;
    for (size_t p = 0; p < sizeof parts / sizeof parts[0]; p++) {
        count += parts[p].count;
    }
    return count;
}

const HandbookPage *handbook_page(int i)
{
    int part = 0;
    while (i >= parts[part].count) {
        i -= parts[part++].count;
    }
    return parts[part].list != NULL ? &parts[part].list()[i] : &parts[part].first[i];
}

int handbook_index(const char *id)
{
    for (int i = 0; i < handbook_count(); i++) {
        if (strcmp(handbook_page(i)->id, id) == 0) {
            return i;
        }
    }
    return 0;
}

/* --- search ------------------------------------------------------------------------ */

/* The letter without case or accent: "Ç" and "c" are the same. */
static uint32_t plain_letter(uint32_t cp)
{
    static const char latin1[] = "aaaaaaaceeeeiiiidnooooo*ouuuuyts"; /* from U+00C0 and U+00E0 */
    if (cp >= 0xC0 && cp <= 0xFF) {
        return (uint32_t)latin1[(cp - 0xC0) % 32];
    }
    return cp >= 'A' && cp <= 'Z' ? cp + 32 : cp;
}

static bool starts_with(const char *text, const char *query)
{
    uint32_t a;
    uint32_t b;
    size_t used;
    while ((used = utf8_decode(query, &b)) > 0) {
        size_t step = utf8_decode(text, &a);
        if (step == 0 || plain_letter(a) != plain_letter(b)) {
            return false;
        }
        query += used;
        text += step;
    }
    return true;
}

bool handbook_mentions(const char *text, const char *query)
{
    uint32_t cp;
    for (size_t used; (used = utf8_decode(text, &cp)) > 0; text += used) {
        if (starts_with(text, query)) {
            return true;
        }
    }
    return query[0] == 0;
}

int handbook_find(const char *query, Lang lang, int *out)
{
    int n = 0;
    for (int pass = 0; pass < 2; pass++) { /* titles, then bodies */
        for (int i = 0; i < handbook_count(); i++) {
            bool in_title = handbook_mentions(handbook_page(i)->title[lang], query);
            if (pass == 0 ? in_title : !in_title && handbook_mentions(handbook_page(i)->body[lang], query)) {
                out[n++] = i;
            }
        }
    }
    return n;
}
