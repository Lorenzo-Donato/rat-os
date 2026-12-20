#include "arena/word_card.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "arena/word_help.h"
#include "core/i18n.h"

/* The extra lines a word gets, by hand: an example, how it works inside
 * and what to read next. A word without one still gets its signature and
 * the short help, so the card never comes out empty for a known word. */
typedef struct {
    const char *word;
    const char *example;
    const char *inside[LANG_COUNT];
    const char *related;
} Card;

static const Card cards[] = {
    {"share",
     "share(0, 42);\nint valor = shared(0);",
     {"O mural é um vetor de 256 inteiros guardado na colônia, e todos os ratos leem e escrevem os mesmos lugares. Um ARCHIVE pronto empresta mais pedaços, pedidos com grab(). Ele dura a partida inteira.",
      "The board is a 256-integer array kept by the colony, and every rat reads and writes the same places. A finished ARCHIVE lends more pieces, asked for with grab(). It lasts the whole match."},
     "shared, grab, release"},
    {"shared",
     "if (shared(0) == 0) {\n    share(0, my_id());\n}",
     {"Lê o mesmo mural que share() escreve. Índice fora da faixa para o programa com erro; acima de 255 só o que foi pedido com grab().",
      "Reads the same board that share() writes. An index out of range stops the program with an error; past 255, only what was asked for with grab()."},
     "share, grab"},
    {"remember",
     "remember(0, recall(0) + 1);",
     {"Cada rato tem a sua memória: 8 inteiros, até 24 com um caderno, zerados no começo da partida. Em on_colony_turn não há rato, então remember não grava: use share().",
      "Each rat has its own memory: 8 integers, up to 24 with a notebook, zeroed when the match starts. In on_colony_turn there is no rat, so remember writes nothing: use share()."},
     "recall, memory_slots, shared"},
    {"recall",
     "int fase = recall(0);",
     {"Cada rato vê só a sua memória, e ela dura entre os turnos. Tudo começa em 0.",
      "Each rat sees only its own memory, and it lasts between turns. Everything starts at 0."},
     "remember, memory_slots"},
    {"look",
     "if (look(my_x() + 1, my_y()) == WALL) {\n    move(SOUTH);\n}",
     {"A colônia lembra o que já viu de cada célula, mesmo depois que o rato sai de perto. Um rato enxerga 3 passos (distância de Manhattan).",
      "The colony remembers what it has seen of each cell, even after the rat walks away. A rat sees 3 steps (Manhattan distance)."},
     "crumbs, unit_at, my_x"},
    {"move",
     "move(EAST);",
     {"O pedido é registrado agora e conferido pela simulação: parede, célula disputada ou fôlego curto são recusados com motivo. Nas batalhas custa 1 de fôlego (2 com carga pesada, 0 com botas boas).",
      "The request is recorded now and checked by the simulation: a wall, a contested cell or short breath are refused with a reason. In battles it costs 1 breath (2 with a heavy load, 0 with good boots)."},
     "my_x, my_y, look, breath"},
    {"gather",
     "gather(EAST);",
     {"Só da célula vizinha, com depósito e espaço na carga. Cada rato pede uma ação por turno.",
      "Only from the neighbouring cell, with a deposit and room in the load. Each rat asks for one action per turn."},
     "drop, my_cargo, cargo_max"},
    {"drop",
     "drop(WEST);",
     {"O ninho tem de estar na célula vizinha. Entregar devolve fôlego.",
      "The nest must be in the neighbouring cell. Delivering gives breath back."},
     "gather, stored"},
    {"attack",
     "if (unit_at(my_x() + 1, my_y()) == ENEMY) {\n    attack(EAST);\n}",
     {"O dano depende da classe (my_kind()). Custa 2 de fôlego.",
      "The damage depends on the class (my_kind()). It costs 2 breath."},
     "unit_at, my_kind, aim"},
    {"breath",
     "if (breath() < 2) {\n    return;\n}",
     {"Nas batalhas, cada ação gasta fôlego; um turno parado devolve 4 (mais ao lado de uma estalagem). Nos campos da trilha não há fôlego.",
      "In battles, every action spends breath; an idle turn gives 4 back (more beside an inn). The trail fields have no breath."},
     "breath_max, move, attack"},
};
#define CARD_COUNT ((int)(sizeof cards / sizeof cards[0]))

static const KnownWord *known(const char *word)
{
    int count = 0;
    const KnownWord *words = bot_words(&count);
    for (int i = 0; i < count; i++) {
        if (strcmp(words[i].name, word) == 0) {
            return &words[i];
        }
    }
    return NULL;
}

static const Card *card_of(const char *word)
{
    for (int i = 0; i < CARD_COUNT; i++) {
        if (strcmp(cards[i].word, word) == 0) {
            return &cards[i];
        }
    }
    return NULL;
}

/* Adds one formatted line, keeping the count of what would be written,
 * like snprintf, and never writing past size. */
static size_t add(char *out, size_t size, size_t used, const char *fmt, const char *text)
{
    if (used >= size) {
        return used;
    }
    return used + (size_t)snprintf(out + used, size - used, fmt, text);
}

size_t word_card(const char *word, char *out, size_t size)
{
    if (size == 0) {
        return 0;
    }
    out[0] = 0;
    const KnownWord *w = known(word);
    char help[512];
    bool has_help = word_help_basic(word, help, sizeof help);
    if (w == NULL && !has_help) {
        return 0;
    }
    const Card *card = card_of(word);
    const Lang lang = i18n_lang();
    size_t used = 0;
    char signature[96];
    const char *title = w != NULL && w->usage != NULL ? w->usage : word;
    if (bot_signature(word, signature, sizeof signature)) title = signature;
    used = add(out, size, used, "%s\n", title);
    if (has_help) {
        used = add(out, size, used, "  %s\n", help);
    }
    if (card == NULL) {
        return used;
    }
    const char *example = lang == LANG_EN ? "Example:" : "Exemplo:";
    const char *inside = lang == LANG_EN ? "Inside:" : "Por dentro:";
    const char *related = lang == LANG_EN ? "See also:" : "Veja também:";
    if (card->example != NULL) {
        used = add(out, size, used, "\n  %s\n", example);
        for (const char *p = card->example; *p != 0;) {
            size_t len = strcspn(p, "\n");
            char row[128];
            snprintf(row, sizeof row, "    %.*s", (int)len, p);
            used = add(out, size, used, "%s\n", row);
            p += len + (p[len] == '\n');
        }
    }
    if (card->inside[lang] != NULL) {
        used = add(out, size, used, "\n  %s\n", inside);
        used = add(out, size, used, "  %s\n", card->inside[lang]);
    }
    if (card->related != NULL) {
        if (used < size) {
            used += (size_t)snprintf(out + used, size - used, "\n  %s %s\n", related, card->related);
        }
    }
    return used;
}
