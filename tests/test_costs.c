/* What the editor and the API say of words and costs. */
#include <string.h>

#include "arena/api_words.h"
#include "arena/bot.h"
#include "arena/word_card.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "stage.h"
#include "term/font.h"
#include "term/utf8.h"
#include "test.h"
#include "materials_tests.h"

/* --- what the editor says ------------------------------------------------------------------------- */

void test_words(void)
{
    stage_open(UNIT_WORKER);
    int count;
    const KnownWord *words = bot_words(&count);
    for (int i = 0; i < count; i++) {
        char said[LANG_COUNT][400];
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            i18n_set_lang((Lang)lang);
            CHECK(word_help(&world, words[i].name, said[lang], sizeof said[lang]) && said[lang][0] != 0);
            uint32_t cp;
            for (size_t used, at = 0; (used = utf8_decode(said[lang] + at, &cp)) > 0; at += used) {
                CHECK(cp == '\n' || font_has_glyph(cp));
            }
        }
        if (strcmp(said[0], said[1]) == 0) {
            fprintf(stderr, "  %s says the same in both languages\n", words[i].name);
            CHECK(false);
        }
    }
    i18n_set_lang(LANG_PT);
    char said[400];
    CHECK(word_help(&world, "on_craft", said, sizeof said) && !word_help(&world, "on_turn_start", said, sizeof said));
    CHECK(word_help(&world, "FARM", said, sizeof said) && strstr(said, "madeira") != NULL);
}

/* --- the costs the API tells are the costs of the code ------------------------------- */

/* The number as a whole token, not as part of another. */
static bool says_number(const char *text, int n)
{
    char want[16];
    const int len = snprintf(want, sizeof want, "%d", n);
    for (const char *p = strstr(text, want); p != NULL; p = strstr(p + 1, want)) {
        const bool left = p == text || p[-1] < '0' || p[-1] > '9';
        const bool right = p[len] < '0' || p[len] > '9';
        if (left && right) {
            return true;
        }
    }
    return false;
}

/* Every material of a price, with its amount, is written in the help. */
static void says_price(const char *help, const Price *p)
{
    for (int m = 0; m < MAT_COUNT; m++) {
        if (p->of[m] <= 0) {
            continue;
        }
        char want[64];
        snprintf(want, sizeof want, "%d %s", p->of[m], material_name((Matter)m));
        if (strstr(help, want) == NULL) {
            fprintf(stderr, "  \"%s\" does not say \"%s\"\n", help, want);
        }
        CHECK(strstr(help, want) != NULL);
    }
}

static const char *card_of(const char *word)
{
    static char card[1024];
    CHECK(word_card(word, card, sizeof card) > 0);
    return card;
}

/* The prices of the words that have one come from the functions of the
 * arena: change a cost and F4 changes with it. Change a help to a typed
 * number and this fails. */
void test_api_costs(void)
{
    stage_open(UNIT_WORKER);
    int count;
    const ApiWord *words = api_words(&count);
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < count; i++) {
            const ApiWord *w = &words[i];
            char help[600];
            if (!word_help(&world, w->name, help, sizeof help)) {
                continue;
            }
            switch (w->help_kind) {
            case HELP_KIND: {
                const Price p = arena_cost(&world, SIDE_COLONY, (Kind)w->value);
                says_price(help, &p);
                break;
            }
            case HELP_ITEM:
                if (item_made((Item)w->value)) {
                    const Price p = arena_item_cost(&world, SIDE_COLONY, (Item)w->value);
                    says_price(help, &p);
                }
                break;
            case HELP_TRAP:
                CHECK(says_number(help, trap_cost((TrapKind)w->value)) &&
                      strstr(help, material_name(MAT_SCRAP)) != NULL);
                break;
            case HELP_SPELL:
                CHECK(says_number(help, spell_price(&world, SIDE_COLONY, (Spell)w->value)));
                break;
            case HELP_TECH:
                CHECK(says_number(help, arena_research_cost(&world, SIDE_COLONY, (Tech)w->value)));
                break;
            case HELP_STATIC:
            case HELP_VOCATION:
            case HELP_ROUND:
                break;
            }
        }
    }
    i18n_set_lang(LANG_PT);
}

/* Every example a card shows is code the Arena accepts. */
void test_examples(void)
{
    int count;
    const ApiWord *words = api_words(&count);
    static BotProgram bot;
    Worktree wt;
    wt_init(&wt);
    char code[2048];
    for (int i = 0; i < count; i++) {
        const ApiWord *w = &words[i];
        if (w->example == NULL) {
            continue;
        }
        snprintf(code, sizeof code, "void on_turn_started(void) {\n%s\n}\n", w->example);
        CHECK(wt_write(&wt, "bot.c", code) == WT_OK);
        const bool built = bot_build(&bot, &wt);
        if (!built) {
            fprintf(stderr, "  %s: line %d: %s\n", w->name, bot.result.diag.line, bot.result.diag.msg);
        }
        CHECK(built);
        bot_free(&bot);
    }
    wt_free(&wt);
}

/* The numbers written out in the cards are the ones the code uses. */
void test_written_costs(void)
{
    char want[96];

    /* memory: ARENA_MEMORY slots, ARENA_MEMORY_MAX with the best notebook */
    const char *card = card_of("remember");
    snprintf(want, sizeof want, "0 a %d", ARENA_MEMORY - 1);
    CHECK(strstr(card, want) != NULL);
    snprintf(want, sizeof want, "%d inteiros, até %d", ARENA_MEMORY, ARENA_MEMORY_MAX);
    CHECK(strstr(card, want) != NULL);
    card = card_of("MEMORY_SLOTS");
    snprintf(want, sizeof want, "%d, de 0 a %d", ARENA_MEMORY, ARENA_MEMORY - 1);
    CHECK(strstr(card, want) != NULL);

    /* the shared board: ARENA_SHARED ints for free, the archives after */
    snprintf(want, sizeof want, "As %d primeiras", ARENA_SHARED);
    CHECK(strstr(card_of("share"), want) != NULL);
    snprintf(want, sizeof want, "acima de %d", ARENA_SHARED - 1);
    CHECK(strstr(card_of("shared"), want) != NULL);

    /* heat and the nest */
    snprintf(want, sizeof want, "0 a %d", HEAT_MAX);
    CHECK(strstr(card_of("heat"), want) != NULL);
    snprintf(want, sizeof want, "%d de dano", NEST_HP);
    CHECK(strstr(card_of("RIVAL_NEST"), want) != NULL);

    /* grades, directions and species: one for each of the code's */
    snprintf(want, sizeof want, "comum, a %d", QUALITIES - 1);
    CHECK(strstr(card_of("find_grade"), want) != NULL);
    snprintf(want, sizeof want, "0 a %d", DIR_COUNT - 1);
    CHECK(strstr(card_of("NORTH"), want) != NULL);
    snprintf(want, sizeof want, "0 a %d", BUG_COUNT - 1);
    CHECK(strstr(card_of("components"), want) != NULL);

    /* the archive in use: ARCHIVE ints, one byte of upkeep */
    world.colony[SIDE_COLONY].held = 0;
    const int due = arena_upkeep(&world, SIDE_COLONY);
    world.colony[SIDE_COLONY].held = 32;
    CHECK(arena_upkeep(&world, SIDE_COLONY) == due + 1);
    CHECK(says_number(card_of("grab"), 32));
    world.colony[SIDE_COLONY].held = 0;

    /* a cast makes the next dearer by the same amount the card says */
    world.colony[SIDE_COLONY].casts[SPELL_FLOW] = 0;
    const int before = spell_price(&world, SIDE_COLONY, SPELL_FLOW);
    world.colony[SIDE_COLONY].casts[SPELL_FLOW] = 1;
    const int raise = spell_price(&world, SIDE_COLONY, SPELL_FLOW) - before;
    CHECK(raise > 0 && says_number(card_of("spell_price"), raise));
    world.colony[SIDE_COLONY].casts[SPELL_FLOW] = 0;

    /* upkeep is charged every UPKEEP_EVERY turns */
    CHECK(says_number(card_of("recruit"), UPKEEP_EVERY));

    /* a repair of a work takes one wood, as the card says, and gives health */
    Unit *u = stage_open(UNIT_WORKER);
    Building *b = stage_raise(SIDE_COLONY, BUILD_FARM, 7, 3);
    b->hp = 1;
    b->work = 0;
    battle_home()->goods[MAT_WOOD - 1] = 5;
    battle_act(ACT_REPAIR, DIR_EAST, 0);
    CHECK(battle_home()->goods[MAT_WOOD - 1] == 4 && b->hp > 1);
    snprintf(want, sizeof want, "1 %s", material_name(MAT_WOOD));
    CHECK(strstr(card_of("repair"), want) != NULL);

    /* a turn standing still gives back what the card says, more beside an inn */
    u = stage_open(UNIT_WORKER);
    u->breath = 0;
    stage_turn();
    const int rests = u->breath;
    CHECK(rests > 0);
    stage_raise(SIDE_COLONY, BUILD_INN, 7, 3);
    u->breath = 0;
    stage_turn();
    CHECK(u->breath > rests);
    card = card_of("breath");
    CHECK(says_number(card, rests) && says_number(card, u->breath));
}
