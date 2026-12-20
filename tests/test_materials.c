#include "test.h"

#include <string.h>

#include "arena/api_words.h"
#include "arena/bot.h"
#include "arena/match.h"
#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "arena/word_card.h"
#include "arena/word_help.h"
#include "core/i18n.h"
#include "term/font.h"
#include "term/utf8.h"
#include "stage.h"

/* What a colony lives on: materials, breath, pieces, vocations, the
 * archive, and the ways a battle ends. */

static Colony *home(void)
{
    return &world.colony[SIDE_COLONY];
}

static void act(ActionKind kind, int dir, int what)
{
    input.intents[0] = (Intent){kind, dir, 1, what};
    stage_turn();
}

static void deposit(Tile t, int amount, int x, int y)
{
    world.tile[y][x] = (int8_t)t;
    world.amount[y][x] = (uint8_t)amount;
}

/* --- materials --------------------------------------------------------------------- */

static void test_gathering(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    deposit(TILE_GROVE, 2, 7, 3);
    deposit(TILE_HEAP, 3, 5, 3);
    act(ACT_GATHER, DIR_EAST, 0);
    CHECK(u->cargo == 1 && u->load == MAT_WOOD && stage_told(EV_GATHERED)->other == MAT_WOOD);
    act(ACT_GATHER, DIR_WEST, 0);
    CHECK(stage_refused(REFUSE_MIXED)); /* one material at a time */
    act(ACT_GATHER, DIR_EAST, 0);
    CHECK(world.tile[3][7] == TILE_FLOOR); /* emptied, it is gone */

    u->x = home()->nest_x;
    u->y = home()->nest_y + 1;
    int wood = arena_stock(&world, SIDE_COLONY, MAT_WOOD);
    int bytes = home()->stored;
    act(ACT_DROP, DIR_NORTH, 0);
    CHECK(arena_stock(&world, SIDE_COLONY, MAT_WOOD) == wood + 2 && home()->stored == bytes && u->cargo == 0);

    deposit(TILE_GROVE, 2, 7, 3);
    for (int t = 0; t < 24; t++) {
        stage_turn();
    }
    CHECK(world.amount[3][7] == 4); /* left with something, it grows */
}

static void test_quarry(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    deposit(TILE_WALL, 0, 7, 3);
    for (int t = 0; t < 4; t++) {
        CHECK(world.tile[3][7] == TILE_WALL);
        act(ACT_DIG, DIR_EAST, 0);
    }
    CHECK(world.tile[3][7] == TILE_FLOOR && u->load == MAT_STONE && u->cargo == 3);

    u = stage_open(UNIT_MINER);
    deposit(TILE_WALL, 0, 7, 3);
    act(ACT_DIG, DIR_EAST, 0);
    CHECK(world.tile[3][7] == TILE_FLOOR && u->cargo == 5);
}

static void test_works_cost_materials(void)
{
    stage_open(UNIT_WORKER);
    home()->stored = 100;
    home()->goods[MAT_WOOD - 1] = 3;
    act(ACT_BUILD, DIR_EAST, BUILD_FARM);
    CHECK(stage_refused(REFUSE_POOR)); /* bytes do not stand for wood */
    home()->goods[MAT_WOOD - 1] = 4;
    act(ACT_BUILD, DIR_EAST, BUILD_FARM);
    CHECK(home()->stored == 92 && home()->goods[MAT_WOOD - 1] == 0);

    world.buildings[0].work = 0;
    act(ACT_SALVAGE, DIR_EAST, 0);
    CHECK(stage_told(EV_SALVAGED) != NULL && world.tile[3][7] == TILE_FLOOR && home()->goods[MAT_WOOD - 1] == 2 && home()->stored == 92); /* materials come back, bytes do not */

    stage_open(UNIT_WORKER);
    stage_raise(SIDE_RIVAL, BUILD_FARM, 7, 3);
    act(ACT_SALVAGE, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_NOT_YOURS));
}

static void test_loot(void)
{
    Unit *u = stage_open(UNIT_SOLDIER);
    Unit *foe = &world.units[stage_other()];
    foe->x = u->x + 1;
    foe->y = u->y;
    foe->hp = 1;
    int scrap = home()->goods[MAT_SCRAP - 1];
    act(ACT_ATTACK, DIR_EAST, 0);
    CHECK(!foe->alive && home()->goods[MAT_SCRAP - 1] == scrap + 2 && stage_told(EV_LOOT) != NULL);
}

/* --- breath ------------------------------------------------------------------------- */

static void test_breath(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    u->breath = 1;
    act(ACT_MOVE, DIR_EAST, 0);
    CHECK(u->x == 7 && u->breath == 0);
    act(ACT_MOVE, DIR_EAST, 0);
    CHECK(stage_refused(REFUSE_TIRED) && u->x == 7 && u->breath == 4); /* it rested instead */

    u->cargo = 3;
    u->load = MAT_STONE; /* weighs 6, and a worker's back takes 4 */
    act(ACT_MOVE, DIR_EAST, 0);
    CHECK(u->breath == 2);
    u->item = ITEM_BOOTS;
    act(ACT_MOVE, DIR_WEST, 0);
    CHECK(u->breath == 1);

    stage_raise(SIDE_COLONY, BUILD_INN, 7, 4);
    stage_turn();
    CHECK(u->breath == 13);

    u->breath = 5;
    world.buildings[0].kind = BUILD_KITCHEN;
    home()->stored = 1;
    act(ACT_GATHER, DIR_NORTH, 0); /* refused: but the soup is served all the same */
    CHECK(stage_told(EV_FED) != NULL && home()->stored == 0 && u->breath >= 25);
}

static void test_clinic(void)
{
    Unit *u = stage_open(UNIT_WORKER);
    stage_raise(SIDE_COLONY, BUILD_CLINIC, 7, 3);
    u->hp = 2;
    u->heat = 60;
    stage_turn();
    CHECK(u->hp == 3 && u->heat <= 35);
}

/* A field of the trail knows nothing of all this. */
static void test_fields_stay_simple(void)
{
    static Arena a;
    const ArenaScenario *sc = &scenario_migalhas;
    CHECK(arena_load(&a, sc, 7) && a.goal_kind != GOAL_RIVAL);
    static TurnInput in;
    for (int t = 0; t < 60 && a.outcome == OUTCOME_RUNNING; t++) {
        memset(&in, 0, sizeof in);
        in.intents[0] = (Intent){ACT_MOVE, t % 2 == 0 ? DIR_EAST : DIR_WEST, 1, 0};
        arena_resolve_turn(&a, &in, &events);
        CHECK(!stage_refused(REFUSE_TIRED));
    }
}

/* --- fighters ------------------------------------------------------------------------- */

static void test_slinger(void)
{
    static const struct {
        int distance;
        bool wall, hits;
    } cases[] = {{1, false, true}, {3, false, true}, {4, false, false}, {3, true, false}};
    for (int i = 0; i < 4; i++) {
        Unit *u = stage_open(UNIT_SLINGER);
        Unit *foe = &world.units[stage_other()];
        u->x = 3;
        foe->x = 3 + cases[i].distance;
        foe->y = u->y;
        world.tile[u->y][4] = cases[i].wall ? TILE_WALL : TILE_FLOOR;
        int x;
        int y;
        CHECK(arena_aim(&world, u, DIR_EAST, &x, &y) == cases[i].hits);
        int hp = foe->hp;
        act(ACT_ATTACK, DIR_EAST, 0);
        CHECK((foe->hp < hp) == cases[i].hits);
    }
}

/* --- pieces ------------------------------------------------------------------------------ */

static void order(ColonyOrder o)
{
    o.line = 1;
    input.orders[SIDE_COLONY] = o;
    stage_turn();
}

/* Turns until the bag is ready, with the pieces sorted or not. */
static int make_bag(bool sorted, int steps)
{
    stage_open(UNIT_WORKER);
    stage_raise(SIDE_COLONY, BUILD_WORKSHOP, 4, 6);
    order((ColonyOrder){.craft = ITEM_BAG});
    CHECK(stage_told(EV_CRAFT_STARTED) != NULL && home()->goods[MAT_WOOD - 1] == 5);
    for (int t = 1; t < 60; t++) {
        order((ColonyOrder){.sorted = sorted, .sort_steps = steps});
        if (stage_told(EV_CRAFTED) != NULL) {
            CHECK(home()->items[ITEM_BAG][sorted ? 1 : 0] == 1);
            return t;
        }
    }
    return 60;
}

static void test_crafting(void)
{
    stage_open(UNIT_WORKER);
    order((ColonyOrder){.craft = ITEM_BAG});
    CHECK(stage_told(EV_ORDER_REFUSED)->value == REFUSE_NEEDS_WORKSHOP);
    int plain = make_bag(false, 0);
    CHECK(make_bag(true, 400) == plain);
    CHECK(make_bag(true, 2600) == plain + 5); /* sorting badly takes longer */

    Unit *u = &world.units[0];
    u->x = home()->nest_x;
    u->y = home()->nest_y + 1;
    act(ACT_EQUIP, DIR_NORTH, ITEM_BLADE);
    CHECK(stage_refused(REFUSE_NO_ITEM));
    act(ACT_EQUIP, DIR_NORTH, ITEM_BAG);
    CHECK(u->item == ITEM_BAG && u->cargo_max == 3 + item_effect(ITEM_BAG, 1) && home()->items[ITEM_BAG][1] == 0);
    home()->items[ITEM_LAMP][0] = 1;
    act(ACT_EQUIP, DIR_NORTH, ITEM_LAMP);
    CHECK(u->item == ITEM_LAMP && u->cargo_max == 3 && home()->items[ITEM_BAG][1] == 1); /* the bag goes back */
}

static void test_piles(void)
{
    unsigned piles = 0;
    for (uint32_t seed = 1; seed < 4000; seed += 97) {
        for (int level = 1; level <= BUILD_LEVELS; level++) {
            const Job j = {.item = ITEM_BAG, .level = level, .seed = seed};
            int32_t p[CRAFT_PIECES_MAX];
            const int n = craft_pieces(&j, p);
            int falls = 0;
            for (int i = 0; i < n; i++) {
                CHECK(p[i] >= 1 && p[i] <= 99);
                falls += i > 0 && p[i - 1] > p[i];
            }
            Pile pile = craft_pile(&j);
            piles |= 1u << pile;
            CHECK(pile != PILE_NEARLY || (falls > 0 && falls <= n / 5));
            CHECK(pile != PILE_REVERSED || falls == n - 1);
        }
    }
    CHECK(piles == (1u << PILE_COUNT) - 1u);
}

/* --- vocations ------------------------------------------------------------------------------ */

static void test_vocations(void)
{
    stage_open(UNIT_WORKER);
    order((ColonyOrder){.adopt = VOCATION_MASONS});
    const Price tower = arena_cost(&world, SIDE_COLONY, BUILD_TOWER);
    CHECK(home()->vocation == VOCATION_MASONS && tower.of[MAT_STONE] == 3);
    CHECK(arena_price(&world, SIDE_COLONY, UNIT_WORKER) == 7 && arena_price(&world, SIDE_RIVAL, UNIT_WORKER) == 6);
    order((ColonyOrder){.adopt = VOCATION_MASONS});
    CHECK(stage_told(EV_ORDER_REFUSED) == NULL);
    order((ColonyOrder){.adopt = VOCATION_RAIDERS});
    CHECK(home()->vocation == VOCATION_MASONS && stage_told(EV_ORDER_REFUSED)->value == REFUSE_LATE);

    stage_open(UNIT_WORKER);
    world.turn = VOCATION_UNTIL + 1;
    order((ColonyOrder){.adopt = VOCATION_MASONS});
    CHECK(home()->vocation == VOCATION_NONE);

    Unit *u = stage_open(UNIT_WORKER);
    home()->vocation = VOCATION_FORESTERS;
    deposit(TILE_GROVE, 8, 7, 3);
    act(ACT_GATHER, DIR_EAST, 0);
    CHECK(u->cargo == 2 && world.amount[3][7] == 6);
}

/* --- the archive ------------------------------------------------------------------------------- */

static void test_archive(void)
{
    stage_open(UNIT_WORKER);
    CHECK(archive_size(&world, SIDE_COLONY) == ARENA_SHARED && archive_grab(&world, SIDE_COLONY, 1) == -1);
    stage_raise(SIDE_COLONY, BUILD_ARCHIVE, 4, 6);
    int a = archive_grab(&world, SIDE_COLONY, 100);
    int b = archive_grab(&world, SIDE_COLONY, 100);
    CHECK(a == ARENA_SHARED && b == a + 100 && archive_grab(&world, SIDE_COLONY, 100) == -1);
    CHECK(archive_holds(&world, SIDE_COLONY, b + 99) && !archive_holds(&world, SIDE_COLONY, b + 100));
    int due = arena_upkeep(&world, SIDE_COLONY);
    CHECK(archive_release(&world, SIDE_COLONY, a) && !archive_release(&world, SIDE_COLONY, a) && !archive_release(&world, SIDE_COLONY, b + 1));
    CHECK(arena_upkeep(&world, SIDE_COLONY) < due);
    CHECK(archive_grab(&world, SIDE_COLONY, 60) == a); /* the first hole where it fits */
}

/* --- the ways to win ------------------------------------------------------------------------------ */

static void test_ways(void)
{
    stage_open(UNIT_WORKER);
    Building *m = stage_raise(SIDE_COLONY, BUILD_MONUMENT, 4, 6);
    stage_turn();
    CHECK(stage_told(EV_MONUMENT) != NULL && arena_monument_left(&world, SIDE_COLONY) == MONUMENT_HOLDS);
    m->kind = KIND_NONE; /* it falls... */
    world.tile[6][4] = TILE_FLOOR;
    stage_turn();
    CHECK(arena_monument_left(&world, SIDE_COLONY) == -1);
    *m = (Building){.kind = BUILD_MONUMENT, .side = SIDE_COLONY, .x = 4, .y = 6, .hp = 1, .level = 1};
    world.tile[6][4] = TILE_BUILDING;
    int turns = 0;
    while (world.outcome == OUTCOME_RUNNING) { /* ...and the count begins again */
        stage_turn();
        turns++;
    }
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_MONUMENT && turns == MONUMENT_HOLDS + 1);

    stage_open(UNIT_WORKER);
    for (int t = 0; t < TECH_COUNT; t++) {
        home()->tech[t] = true;
    }
    home()->stats.mastered = 1u << ITEM_BAG | 1u << ITEM_LAMP;
    stage_turn();
    CHECK(world.outcome == OUTCOME_RUNNING);
    home()->stats.mastered |= 1u << ITEM_BOOTS;
    stage_turn();
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_KNOWLEDGE);

    stage_open(UNIT_WORKER);
    world.colony[SIDE_RIVAL].nest_hp = 0;
    stage_turn();
    CHECK(world.outcome == OUTCOME_WON && world.way == WAY_FORCE);
}

/* --- from the program ------------------------------------------------------------------------------- */

static Match match;

static void build(BotProgram *bot, const char *code)
{
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", code);
    bot_init(bot);
    CHECK(bot_build(bot, &wt));
    wt_free(&wt);
}

/* Both sides run the same code with an on_craft: what it did there is
 * what the piece comes out as, and the replay tells the same. */
static void test_craft_program(void)
{
    static const char *const bodies[] = {
        "for (int i = 1; i < n; i++) { int h = p[i]; int k = i - 1;\n"
        "  while (k >= 0 && p[k] > h) { p[k + 1] = p[k]; k--; } p[k + 1] = h; }",
        "int *aux = malloc(n * sizeof(int)); for (int i = 0; i < n; i++) { aux[i] = p[i]; }\n"
        "for (int i = 0; i < n; i++) { int low = 0; for (int k = 1; k < n; k++) { if (aux[k] < aux[low]) { low = k; } }\n"
        "  p[i] = aux[low]; aux[low] = 1000; } free(aux);",
        "for (int i = 0; i < n; i++) { p[i] = i; }", /* in order, but not the same pieces */
        "p[n] = 0;",
    };
    static BotProgram bot;
    static Arena again;
    for (int i = 0; i < 4; i++) {
        char code[900];
        snprintf(code, sizeof code, "void on_craft(int *p, int n) { %s }\nvoid on_colony_turn(void) { craft(BAG); }\nvoid on_turn_started(void) { }\n", bodies[i]);
        build(&bot, code);
        match_restart(&match, &(MatchStart){.setup = {.size = 12}, .seed = 5}, 1);
        for (int s = 0; s < COLONIES; s++) { /* a workshop for each, at once */
            const int x = s == 0 ? 5 : 6;
            match.arena.tile[5][x] = TILE_BUILDING;
            match.arena.buildings[match.arena.building_count++] = (Building){.kind = BUILD_WORKSHOP, .side = (Side)s, .x = x, .y = 5, .hp = 10, .level = 1};
        }
        for (int t = 0; t < 20; t++) {
            match_play_turn(&match, &(Programs){.colony = &bot});
        }
        const ColonyStats *st = &match.arena.colony[SIDE_COLONY].stats;
        CHECK(st->crafted == 1 && st->fine == (i < 2));
        bot_free(&bot);
    }

    build(&bot, "int kept(int *v) { return v[0]; }\n"
                "int aim(void) { return 7; }\n" /* a name the game took later */
                "void on_colony_turn(void) { adopt(TINKERS); if (turn() == 3) { recruit(WORKER); } share(0, aim()); }\n"
                "void on_turn_started(void) { if (shared(0) != 7) { move(EAST); } gather(turn() % 4); }\n");
    match_restart(&match, &(MatchStart){.setup = {.size = 12, .pace = PACE_WILD}, .seed = 9}, 1);
    while (match.arena.outcome == OUTCOME_RUNNING) {
        match_play_turn(&match, &(Programs){.colony = &bot, .rival = NULL});
    }
    CHECK(match.arena.colony[SIDE_COLONY].stats.walked == 0 && match.arena.colony[SIDE_COLONY].vocation == VOCATION_TINKERS);
    match_state_at(&match, match.arena.turn, &again);
    CHECK(arena_hash(&again) == arena_hash(&match.arena));
    bot_free(&bot);
}

/* A whole battle between two rivals that gather, craft and raise works:
 * the record gives the same battle back. */
static void test_rich_replay(void)
{
    static BotProgram bots[2];
    static Arena again;
    for (int pair = 1; pair < rival_count(); pair++) {
        for (int i = 0; i < 2; i++) {
            Worktree wt;
            wt_init(&wt);
            rival_project(i == 0 ? pair : 1, &wt);
            bot_init(&bots[i]);
            CHECK(bot_build(&bots[i], &wt));
            wt_free(&wt);
        }
        match_restart(&match, &(MatchStart){.setup = {.size = 32, .pace = PACE_NORMAL}, .seed = 3}, 1);
        while (match.arena.outcome == OUTCOME_RUNNING) {
            match_play_turn(&match, &(Programs){.colony = &bots[0], .rival = &bots[1]});
            CHECK(!match.minds[0].failed && !match.minds[1].failed);
        }
        const ColonyStats *st = &match.arena.colony[SIDE_COLONY].stats;
        CHECK(st->hauled[MAT_WOOD] + st->hauled[MAT_STONE] > 0);
        match_state_at(&match, match.arena.turn, &again);
        CHECK(arena_hash(&again) == arena_hash(&match.arena));
        bot_free(&bots[0]);
        bot_free(&bots[1]);
    }
}

/* --- what the editor says ------------------------------------------------------------------------- */

static void test_words(void)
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
static void test_api_costs(void)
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
static void test_examples(void)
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
static void test_written_costs(void)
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
    home()->goods[MAT_WOOD - 1] = 5;
    act(ACT_REPAIR, DIR_EAST, 0);
    CHECK(home()->goods[MAT_WOOD - 1] == 4 && b->hp > 1);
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

void test_materials(void)
{
    test_words();
    test_api_costs();
    test_examples();
    test_written_costs();
    test_gathering();
    test_quarry();
    test_works_cost_materials();
    test_loot();
    test_breath();
    test_clinic();
    test_fields_stay_simple();
    test_slinger();
    test_crafting();
    test_piles();
    test_vocations();
    test_archive();
    test_ways();
    test_craft_program();
    test_rich_replay();
}
