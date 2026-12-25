#include "test.h"

#include <stdlib.h>
#include <string.h>

#include "arena/match.h"
#include "arena/rewind.h"
#include "arena/rules.h"
#include "arena/run_code.h"
#include "arena/waste.h"
#include "battle/difficulty.h"
#include "core/i18n.h"

/* Lost actions: every one the rules count has a cause and a place, and
 * the places survive a rewrite, a rewind and a saved run. */

static Match match; /* large */
static BotProgram bot;
static BotProgram foe;
static Waste waste;
static Waste other;
static WasteRow rows[WASTE_SITES];

static void begin(uint32_t seed)
{
    const MatchStart s = {.setup = {.size = 12, .terrain = TERRAIN_PLAIN, .run = true, .luck = seed}, .seed = seed,
                          .slips = level_rules(LEVEL_INTERMEDIATE)->slips, .rival = 1};
    bot_free(&foe);
    match_restart(&match, &s, 0);
    waste_start(&waste, &match.arena);
}

static void write_bot(const char *code)
{
    Worktree wt;
    wt_init(&wt);
    run_starter_project(&wt);
    if (code != NULL) {
        CHECK(wt_write(&wt, "bot.c", code) == WT_OK);
    }
    bot_free(&bot);
    CHECK(bot_build(&bot, &wt));
    wt_free(&wt);
}

/* Plays up to a turn, and holds the books to what the rules counted. */
static void play_until(int turn)
{
    const Programs programs = {.colony = &bot, .rival = &foe};
    const Arena *a = &match.arena;
    const ColonyStats *st = &a->colony[SIDE_COLONY].stats;
    while (a->turn < turn && a->outcome == OUTCOME_RUNNING) {
        const int before = st->refused + st->blocked;
        match_play_turn(&match, &programs);
        waste_note(&waste, &match, &bot);
        CHECK(waste.last == a->turn && waste.at[a->turn].lost == st->refused + st->blocked - before);
    }
}

static int counted(const Waste *w, int from, int to)
{
    const int n = waste_rows(w, from, to, rows);
    int lost = 0;
    for (int i = 0; i < n; i++) {
        lost += waste_counts(w->sites[rows[i].site].cause) ? rows[i].count : 0;
        CHECK(i == 0 || !waste_counts(w->sites[rows[i].site].cause) || rows[i].count <= rows[i - 1].count);
    }
    return lost;
}

static void test_totals(void)
{
    for (uint32_t seed = 1; seed <= 4; seed++) {
        begin(seed);
        write_bot(NULL);
        play_until(MATCH_MAX_TURNS);
        const ColonyStats *st = &match.arena.colony[SIDE_COLONY].stats;
        CHECK(match.arena.outcome != OUTCOME_RUNNING && st->refused + st->blocked > 0);
        CHECK(counted(&waste, 1, waste.last) == st->refused + st->blocked);
        CHECK(waste_sum(&waste, 1, waste.last).lost == st->refused + st->blocked);
        CHECK(counted(&waste, 1, 50) + counted(&waste, 51, waste.last) == st->refused + st->blocked);
    }
    /* the same match again comes out the same */
    other = waste;
    begin(4);
    write_bot(NULL);
    play_until(MATCH_MAX_TURNS);
    CHECK(waste.note_count == other.note_count && memcmp(waste.notes, other.notes, sizeof waste.notes[0] * (size_t)waste.note_count) == 0);
    CHECK(waste.site_count == other.site_count);
}

static const WasteSite *site_with(const Waste *w, int cause)
{
    for (int i = 0; i < w->site_count; i++) {
        if (w->sites[i].cause == cause) {
            return &w->sites[i];
        }
    }
    return NULL;
}

/* Rats that walk north for ever: the reason, the line and the function. */
static void test_places(void)
{
    begin(2);
    write_bot("void north(void) {\n    move(NORTH);\n}\nvoid on_turn_started(void) {\n    north();\n}\n");
    play_until(20);
    const int n = waste_rows(&waste, 1, 20, rows);
    CHECK(n > 0);
    const WasteSite *s = &waste.sites[rows[0].site];
    CHECK(strcmp(s->path, "bot.c") == 0 && strcmp(s->fn, "north") == 0 && strcmp(s->code, "move(NORTH);") == 0 && s->line == 2);
    CHECK(rows[0].rats >= 1 && rows[0].unit > 0 && rows[0].turn == 20);

    /* the line moved: still the same place, with a new number */
    const int sites = waste.site_count;
    write_bot("// one\n// more\nvoid north(void) {\n    move(NORTH);\n}\nvoid on_turn_started(void) {\n    north();\n}\n");
    play_until(30);
    CHECK(waste.site_count == sites && waste.sites[rows[0].site].line == 4);
    WasteVersion v[4];
    CHECK(waste_versions(&waste, v, 4) == 2 && v[0].version == 2 && v[0].from == 21 && v[0].to == 30 && v[1].from == 1);
    CHECK(waste_line_in(&waste.sites[rows[0].site], "x\nmove(NORTH);\ny\n  move(NORTH);\n") == 4);
    CHECK(waste_line_in(&waste.sites[rows[0].site], "move(SOUTH);\n") == 0);

    /* nothing asked, and an order the colony cannot pay */
    begin(2);
    write_bot("void on_turn_started(void) { }\nvoid on_colony_turn(void) {\n    recruit(SOLDIER);\n}\n");
    play_until(10);
    s = site_with(&waste, REFUSE_LOCKED);
    CHECK(s != NULL && s->order && strcmp(s->path, "bot.c") == 0 && s->line == 3 && strcmp(s->fn, "on_colony_turn") == 0);
    s = site_with(&waste, SPARE_IDLE);
    CHECK(s != NULL && s->path[0] == 0 && waste_sum(&waste, 1, 10).spare >= 10);

    begin(2);
    write_bot("void on_turn_started(void) {\n    while (1) { }\n}\n");
    play_until(1);
    s = site_with(&waste, SPARE_STEPS);
    CHECK(s != NULL && s->line == 2 && strcmp(s->path, "bot.c") == 0);
    CHECK(site_with(&waste, SPARE_FAULT) == NULL);

    /* a step and back, and a fault */
    begin(2);
    write_bot("void on_turn_started(void) {\n    int d = turn() % 2 * 2;\n    move(d);\n}\n");
    play_until(12);
    CHECK(site_with(&waste, SPARE_BACK) != NULL);
    begin(2);
    write_bot("void on_turn_started(void) {\n    int z = 0;\n    move(1 / z);\n}\n");
    play_until(3);
    s = site_with(&waste, SPARE_FAULT);
    CHECK(s != NULL && s->line == 3 && strcmp(s->path, "bot.c") == 0);
}

static void test_recent(void)
{
    RatWindow window = {.last = RECENT_TURNS, .count = RECENT_TURNS};
    for (int i = 0; i < RECENT_TURNS; i++) {
        window.turns[i].x = i % 2;
    }
    CHECK(waste_facts(&window).period == 2);
    for (int i = 0; i < RECENT_TURNS; i++) {
        window.turns[i].y = (i / 2) % 2;
    }
    CHECK(waste_facts(&window).period == 4);
    window.turns[1].y = 9;
    CHECK(waste_facts(&window).period == 0);

    begin(2);
    write_bot("void on_turn_started(void) { stay(); }");
    play_until(15);
    const RatWindow *w = &waste.recent[0];
    RatFacts f = waste_facts(w);
    CHECK(f.count == RECENT_TURNS && f.still == f.count && f.rests == f.count);
    CHECK(!f.idle && !f.refused && !f.period && !f.limits);
    write_bot("void on_turn_started(void) { }");
    play_until(18);
    f = waste_facts(w);
    CHECK(f.idle == 3 && f.rests == RECENT_TURNS - 3);
    write_bot("void on_turn_started(void) { move(99); }");
    play_until(20);
    f = waste_facts(w);
    CHECK(f.refused == 2 && f.idle == 0);
    waste_cut(&waste, &match.arena);
    CHECK(!w->count);
}

static void test_memory_history(void)
{
    begin(2);
    write_bot("void on_turn_started(void) {\n remember(0, recall(0) + 1);\n share(4, recall(0));\n}\n"
              "void on_turn_ended(void) { shared(4); }");
    MemoryHistory *h = &waste.memory;
    bot.history = h;
    h->turn = 1;
    play_until(1);
    const int id = match.arena.units[0].id;
    const MemoryEvent *ev = bot_access(h, id, 0);
    CHECK(ev && ev->shared && !ev->access.write && ev->access.slot == 4 && ev->turn == 1 && ev->line == 5);
    for (int i = 0; i < h->count; i++) {
        ev = bot_access(h, -1, i);
        CHECK(!ev || ev->shared);
    }
    bool wrote = false;
    for (int i = 0; i < h->count; i++) {
        ev = bot_access(h, id, i);
        if (!ev || ev->shared || !ev->access.write) continue;
        CHECK(ev->unit == id && ev->line == 2 && strcmp(ev->path, "bot.c") == 0);
        CHECK(ev->access.before == 0 && ev->access.after == 1 && ev->revision == bot.revision);
        wrote = true;
    }
    CHECK(wrote && !h->truncated);
    const uint32_t hash = arena_hash(&match.arena);
    begin(2);
    write_bot("void on_turn_started(void) {\n remember(0, recall(0) + 1);\n share(4, recall(0));\n}\n"
              "void on_turn_ended(void) { shared(4); }");
    play_until(1);
    CHECK(arena_hash(&match.arena) == hash && h->count == 0);
    write_bot("void on_turn_started(void) { for(int i=0; i<270; i++) share(0, i); }");
    bot.history = h;
    h->turn = 2;
    play_until(2);
    CHECK(h->count == MEMORY_HISTORY && h->truncated && !bot_access(h, id, MEMORY_HISTORY));
    ev = bot_access(h, id, 0);
    CHECK(ev && ev->access.before == 268 && ev->access.after == 269);
    ev = bot_access(h, id, MEMORY_HISTORY - 1);
    CHECK(ev && ev->access.after == 14);
    bot.history = NULL;
    waste_cut(&waste, &match.arena);
    CHECK(!h->count && !h->truncated);
}

static void test_cut_and_text(void)
{
    static uint32_t hashes[81];
    begin(3);
    write_bot(NULL);
    play_until(40);
    const int at_40 = waste.note_count;
    hashes[40] = arena_hash(&match.arena);
    play_until(80);
    const size_t size = waste_save(&waste, NULL, 0) + 1;
    char *text = malloc(size);
    CHECK(text != NULL && waste_save(&waste, text, size) == size - 1);
    waste_start(&other, &match.arena);
    CHECK(!waste_load(&other, text)); /* of another match: the turns are not the same */
    other.last = waste.last;
    CHECK(waste_load(&other, text) && other.note_count == waste.note_count && other.site_count == waste.site_count);
    CHECK(other.revision == waste.revision && counted(&other, 1, 80) == counted(&waste, 1, 80));
    for (int i = 0; i < waste.site_count; i++) {
        CHECK(memcmp(&other.sites[i].cause, &waste.sites[i].cause, sizeof(int)) == 0 && strcmp(other.sites[i].code, waste.sites[i].code) == 0);
    }
    const int sites = other.site_count;
    text[size / 2] = 0; /* cut short: refused, with nothing touched */
    CHECK(!waste_load(&other, text) && other.site_count == sites && !waste_load(&other, "") && !waste_load(&other, NULL));
    free(text);

    static Arena back;
    match_state_at(&match, 40, &back);
    CHECK(arena_hash(&back) == hashes[40]);
    waste_cut(&waste, &back);
    CHECK(waste.last == 40 && waste.note_count == at_40);
}

static void test_words(void)
{
    const Lang lang = i18n_lang();
    for (int l = 0; l < LANG_COUNT; l++) {
        i18n_set_lang((Lang)l);
        for (int c = 1; c < WASTE_CAUSES; c++) {
            int columns = 0;
            for (const char *p = waste_name(c); *p != 0; p++) {
                columns += ((unsigned char)*p & 0xC0) != 0x80;
            }
            CHECK(strcmp(waste_name(c), tr(S_WC_OTHER)) != 0);
            CHECK(columns > 0 && columns <= 25 && strlen(waste_question(c)) > 40 && waste_words(c)[0] != 0);
        }
    }
    i18n_set_lang(lang);
}

void test_waste(void)
{
    bot_init(&bot);
    bot_init(&foe);
    test_totals();
    test_places();
    test_recent();
    test_memory_history();
    test_cut_and_text();
    test_words();
    bot_free(&bot);
    bot_free(&foe);
}
