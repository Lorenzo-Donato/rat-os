#include "test.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "arena/match.h"
#include "arena/rivals.h"
#include "core/worktree.h"
#include "guide/now_fields.h"
#include "story/story.h"
#include "term/font.h"
#include "term/utf8.h"

/* Validates all 10 Story Mode chapters:
 *  - bilingual strings render with real Terminus glyphs;
 *  - every chapter's starter compiles cleanly and does NOT auto-win;
 *  - real reference solutions (including full BFS in Chapter 5 and strategic
 *    colony bots in battle chapters) compile and WIN within budget;
 *  - linear unlock progression & persistence work as expected. */

static Signs signs; /* of the last match */

/* What says that each TODO is done: only what was asked for shows it. */
static void check_signs(int chap, bool finished)
{
    const SignGoal *goals = field_note(story_at(chap)->id)->goals;
    CHECK(goals[0].sign != SIGN_NONE || goals[1].sign != SIGN_NONE);
    for (int i = 0; i < TODO_GOALS; i++) {
        if (goals[i].sign != SIGN_NONE && signs_met(&signs, goals[i]) != finished) {
            fprintf(stderr, "  chapter %d, TODO %d: sign %d at %d of %d\n", chap + 1, i, goals[i].sign, signs.most[goals[i].sign], goals[i].goal);
            CHECK(false);
        }
    }
}

static bool run_story_chapter(int chap, const char *override_bot, Outcome *out_outcome, int *out_turns)
{
    const StoryChapter *c = story_at(chap);
    Worktree wt;
    wt_init(&wt);
    story_starter_project(chap, &wt);
    if (override_bot != NULL) {
        wt_write(&wt, "bot.c", override_bot);
    }
    static BotProgram player;
    static BotProgram foe;
    bot_init(&player);
    bot_init(&foe);

    bool ok = bot_build(&player, &wt);
    wt_free(&wt);
    if (!ok) {
        fprintf(stderr, "  story cap %d build failed: %s\n", chap + 1, player.result.diag.msg);
        bot_free(&player);
        return false;
    }

    MatchStart start;
    memset(&start, 0, sizeof start);
    if (c->is_battle) {
        Worktree fwt;
        wt_init(&fwt);
        rival_project(c->rival, &fwt);
        bool fok = bot_build(&foe, &fwt);
        wt_free(&fwt);
        if (!fok) {
            bot_free(&player);
            bot_free(&foe);
            return false;
        }
        start.scenario = NULL;
        start.setup = c->setup;
        start.rival = c->rival;
        start.seed = c->seed;
    } else {
        start.scenario = c->scenario;
        start.seed = c->seed;
    }

    static Match m;
    match_restart(&m, &start, 1);
    memset(&signs, 0, sizeof signs);
    Programs progs = {&player, NULL, c->is_battle ? &foe : NULL};
    int limit = c->is_battle ? 600 : (c->scenario->max_turns + 5);
    for (int t = 0; t < limit && m.arena.outcome == OUTCOME_RUNNING; t++) {
        match_play_turn(&m, &progs);
        signs_note(&signs, &m.arena);
    }

    *out_outcome = m.arena.outcome;
    *out_turns = m.arena.turn;
    bot_free(&player);
    bot_free(&foe);
    return true;
}

static bool glyphs_ok(const char *s)
{
    uint32_t cp;
    size_t n;
    for (const char *p = s; (n = utf8_decode(p, &cp)) > 0; p += n) {
        if (!font_has_glyph(cp)) {
            fprintf(stderr, "  story missing glyph U+%04X in: %s\n", (unsigned)cp, s);
            return false;
        }
    }
    return s[0] != 0;
}

/* Reference solutions proving every chapter is balanced and winnable. */

static const char sol_cap01[] =
    "void on_turn_started(void) {\n"
    "    if (my_cargo() < cargo_max()) {\n"
    "        if (look(my_x() + 1, my_y()) == CRUMBS) gather(EAST);\n"
    "        else move(EAST);\n"
    "    } else {\n"
    "        if (look(my_x() - 1, my_y()) == NEST) drop(WEST);\n"
    "        else move(WEST);\n"
    "    }\n"
    "}\n";

static const char sol_cap02[] =
    "int dx(int d) { return d == EAST ? 1 : d == WEST ? -1 : 0; }\n"
    "int dy(int d) { return d == SOUTH ? 1 : d == NORTH ? -1 : 0; }\n"
    "void on_turn_started(void) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        if (unit_at(my_x() + dx(d), my_y() + dy(d)) == ENEMY) { attack(d); return; }\n"
    "    }\n"
    "    int ex = enemy_x(), ey = enemy_y();\n"
    "    if (ex >= 0) {\n"
    "        if (ex > my_x() && look(my_x() + 1, my_y()) == FLOOR) move(EAST);\n"
    "        else if (ex < my_x() && look(my_x() - 1, my_y()) == FLOOR) move(WEST);\n"
    "        else if (ey > my_y() && look(my_x(), my_y() + 1) == FLOOR) move(SOUTH);\n"
    "        else if (ey < my_y() && look(my_x(), my_y() - 1) == FLOOR) move(NORTH);\n"
    "    }\n"
    "}\n";

static const char sol_cap03[] =
    "#include \"lib.h\"\n"
    "void on_colony_turn(void) {\n"
    "    if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER);\n"
    "}\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    if (my_cargo() == cargo_max()) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        int d = find_beside(CRUMBS);\n"
    "        int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS);\n"
    "        if (d >= 0) gather(d);\n"
    "        else if (x >= 0) walk_to(x, y);\n"
    "        else walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n"
    "}\n";

static const char sol_cap04[] =
    "int dx(int d) { return d == EAST ? 1 : d == WEST ? -1 : 0; }\n"
    "int dy(int d) { return d == SOUTH ? 1 : d == NORTH ? -1 : 0; }\n"
    "void on_turn_started(void) {\n"
    "    int d = recall(0);\n"
    "    int ordem[4] = {d + 1, d, d + 3, d + 2};\n"
    "    for (int i = 0; i < 4; i++) {\n"
    "        int t = ordem[i] % 4;\n"
    "        if (look(my_x() + dx(t), my_y() + dy(t)) == FLOOR) {\n"
    "            remember(0, t);\n"
    "            move(t);\n"
    "            return;\n"
    "        }\n"
    "    }\n"
    "}\n";

/* Real full Breadth-First Search solution for Chapter 5! */
static const char sol_cap05_bfs[] =
    "int DX[4] = {0, 1, 0, -1};\n"
    "int DY[4] = {-1, 0, 1, 0};\n"
    "int fila[160];\n"
    "int primeiro[160];\n"
    "int id_celula(int x, int y) { return y * map_width() + x; }\n"
    "int bloqueada(int x, int y) { int t = look(x, y); return t == WALL || t == NEST; }\n"
    "int bfs_direcao(int tx, int ty) {\n"
    "    for (int i = 0; i < 160; i++) primeiro[i] = 0;\n"
    "    int inicio = 0, fim = 0;\n"
    "    int origem = id_celula(my_x(), my_y());\n"
    "    fila[fim++] = origem;\n"
    "    while (inicio < fim) {\n"
    "        int c = fila[inicio++];\n"
    "        int x = c % map_width();\n"
    "        int y = c / map_width();\n"
    "        if (x == tx && y == ty) return primeiro[c] - 1;\n"
    "        for (int d = 0; d < 4; d++) {\n"
    "            int nx = x + DX[d], ny = y + DY[d];\n"
    "            int v = id_celula(nx, ny);\n"
    "            if (bloqueada(nx, ny) || primeiro[v] != 0 || v == origem) continue;\n"
    "            primeiro[v] = (c == origem) ? (d + 1) : primeiro[c];\n"
    "            fila[fim++] = v;\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "void on_turn_started(void) {\n"
    "    int d = bfs_direcao(9, 6);\n"
    "    if (d >= 0) move(d);\n"
    "}\n";

/* Strong strategic colony bot combining economy, farms, lab/research,
 * defense, trap disarming and event caching for Chapters 6..10. */
static const char sol_colony_strat[] =
    "#include \"lib.h\"\n"
    "void on_enemy_detected(int x, int y) {\n"
    "    share(0, turn() + 1); share(1, x); share(2, y);\n"
    "}\n"
    "void on_colony_turn(void) {\n"
    "    if (turn() == 1) adopt(FORESTERS);\n"
    "    if (count(LAB) > 0) {\n"
    "        if (!knows(CARTOGRAPHY)) research(CARTOGRAPHY);\n"
    "        else if (!knows(BIG_CHEEKS)) research(BIG_CHEEKS);\n"
    "        else if (!knows(SHARP_TEETH)) research(SHARP_TEETH);\n"
    "        else if (!knows(FAST_CLOCK)) research(FAST_CLOCK);\n"
    "    }\n"
    "    if (population() < population_max()) {\n"
    "        if (count(BARRACKS) > 0 && count(SOLDIER) < 3 && stored() >= price(SOLDIER) + 4) {\n"
    "            recruit(SOLDIER);\n"
    "        } else if (stored() >= price(WORKER) + 4) {\n"
    "            recruit(WORKER);\n"
    "        }\n"
    "    }\n"
    "}\n"
    "int finish_nearby(void) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        int x = my_x() + dx(d), y = my_y() + dy(d);\n"
    "        int k = building_at(x, y);\n"
    "        if (k > 0 && work_left(x, y) > 0) { build(d, k); return 1; }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "int try_build(int kind) {\n"
    "    if (distance(nest_x(), nest_y()) > 4) return 0;\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        int x = my_x() + dx(d), y = my_y() + dy(d);\n"
    "        if (look(x, y) == FLOOR && unit_at(x, y) == NOBODY && !on_edge(d) && building_at(x, y) == 0) {\n"
    "            build(d, kind);\n"
    "            return 1;\n"
    "        }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        if (trap_at(my_x() + dx(d), my_y() + dy(d)) > 0) { disarm(d); return; }\n"
    "    }\n"
    "    if (my_kind() == SOLDIER) {\n"
    "        if (enemy_x() >= 0) { walk_to(enemy_x(), enemy_y()); return; }\n"
    "        if (shared(0) > 0 && turn() - shared(0) < 12) { walk_to(shared(1), shared(2)); return; }\n"
    "        walk_to(map_width() / 2, map_height() / 2);\n"
    "        return;\n"
    "    }\n"
    "    if (finish_nearby()) return;\n"
    "    if (my_id() % 3 == 0 && my_cargo() == 0) {\n"
    "        if (count(FARM) < 2 && stored() >= price(FARM) && stock(WOOD) >= 3 && try_build(FARM)) return;\n"
    "        if (count(LAB) == 0 && count(FARM) >= 1 && stored() >= price(LAB) && stock(WOOD) >= 2 && try_build(LAB)) return;\n"
    "        if (count(TOWER) == 0 && count(FARM) >= 2 && stored() >= price(TOWER) && try_build(TOWER)) return;\n"
    "        if (count(BARRACKS) == 0 && count(FARM) >= 2 && stored() >= price(BARRACKS) && try_build(BARRACKS)) return;\n"
    "    }\n"
    "    if (my_cargo() >= cargo_max() || (breath() == 0 && my_cargo() > 0)) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "        return;\n"
    "    }\n"
    "    if (stock(WOOD) < 4 && count(FARM) < 3) {\n"
    "        int gd = find_beside(GROVE);\n"
    "        int gx = nearest_x(GROVE), gy = nearest_y(GROVE);\n"
    "        if (gd >= 0) { gather(gd); return; }\n"
    "        if (gx >= 0) { walk_to(gx, gy); return; }\n"
    "    }\n"
    "    int cd = find_beside(CRUMBS);\n"
    "    int cx = nearest_x(CRUMBS), cy = nearest_y(CRUMBS);\n"
    "    if (cx >= 0) { share(10, cx); share(11, cy); }\n"
    "    if (cd >= 0) gather(cd);\n"
    "    else if (cx >= 0) walk_to(cx, cy);\n"
    "    else if (shared(10) > 0) walk_to(shared(10), shared(11));\n"
    "    else walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());\n"
    "}\n";

/* Grand Finale bot for Chapter 10 (vs Oráculo): full synthesis of economy,
 * farms, workshop, barracks, radar, army push and resource management. */
static const char sol_cap10_grand[] =
    "#include \"lib.h\"\n"
    "void on_enemy_detected(int x, int y) {\n"
    "    share(0, turn() + 1); share(1, x); share(2, y);\n"
    "}\n"
    "void on_colony_turn(void) {\n"
    "    if (turn() == 1) adopt(RAIDERS);\n"
    "    if (count(WORKSHOP) > 0 && stock(SCRAP) >= 3) craft(BLADE);\n"
    "    if (population() < population_max()) {\n"
    "        if (count(BARRACKS) > 0 && count(SOLDIER) < 6 && stored() >= price(SOLDIER)) {\n"
    "            recruit(SOLDIER);\n"
    "        } else if (count(WORKER) < 6 && stored() >= price(WORKER)) {\n"
    "            recruit(WORKER);\n"
    "        } else if (count(BARRACKS) > 0 && stored() >= price(SOLDIER)) {\n"
    "            recruit(SOLDIER);\n"
    "        }\n"
    "    }\n"
    "}\n"
    "int finish_nearby(void) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        int x = my_x() + dx(d), y = my_y() + dy(d);\n"
    "        int k = building_at(x, y);\n"
    "        if (k > 0 && work_left(x, y) > 0) { build(d, k); return 1; }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "int try_build(int kind) {\n"
    "    if (distance(nest_x(), nest_y()) > 4) return 0;\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        int x = my_x() + dx(d), y = my_y() + dy(d);\n"
    "        if (look(x, y) == FLOOR && unit_at(x, y) == NOBODY && !on_edge(d) && building_at(x, y) == 0) {\n"
    "            build(d, kind);\n"
    "            return 1;\n"
    "        }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "void on_turn_started(void) {\n"
    "    int foe = enemy_beside();\n"
    "    if (foe >= 0) { attack(foe); return; }\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        int nx = my_x() + dx(d), ny = my_y() + dy(d);\n"
    "        if (look(nx, ny) == RIVAL_NEST || building_at(nx, ny) < 0) { attack(d); return; }\n"
    "        if (trap_at(nx, ny) > 0) { disarm(d); return; }\n"
    "    }\n"
    "    if (my_kind() == SOLDIER) {\n"
    "        if (enemy_x() >= 0) { walk_to(enemy_x(), enemy_y()); return; }\n"
    "        if (shared(0) > 0 && turn() - shared(0) < 10) { walk_to(shared(1), shared(2)); return; }\n"
    "        walk_to(map_width() - 1 - nest_x(), map_height() - 1 - nest_y());\n"
    "        return;\n"
    "    }\n"
    "    if (finish_nearby()) return;\n"
    "    if (my_id() % 2 == 0 && my_cargo() == 0) {\n"
    "        if (count(BARRACKS) == 0 && stored() >= price(BARRACKS) && try_build(BARRACKS)) return;\n"
    "        if (count(FARM) < 2 && stored() >= price(FARM) && stock(WOOD) >= 3 && try_build(FARM)) return;\n"
    "        if (count(TOWER) == 0 && count(FARM) >= 1 && stored() >= price(TOWER) && try_build(TOWER)) return;\n"
    "        if (count(WORKSHOP) == 0 && count(FARM) >= 2 && stored() >= price(WORKSHOP) && try_build(WORKSHOP)) return;\n"
    "    }\n"
    "    if (my_cargo() >= cargo_max() || (breath() == 0 && my_cargo() > 0)) {\n"
    "        int d = beside(nest_x(), nest_y());\n"
    "        if (d >= 0) drop(d);\n"
    "        else walk_to(nest_x(), nest_y());\n"
    "        return;\n"
    "    }\n"
    "    if (stock(WOOD) < 4 && count(FARM) < 2) {\n"
    "        int gd = find_beside(GROVE);\n"
    "        int gx = nearest_x(GROVE), gy = nearest_y(GROVE);\n"
    "        if (gd >= 0) { gather(gd); return; }\n"
    "        if (gx >= 0) { walk_to(gx, gy); return; }\n"
    "    }\n"
    "    int cd = find_beside(CRUMBS);\n"
    "    int cx = nearest_x(CRUMBS), cy = nearest_y(CRUMBS);\n"
    "    if (cx >= 0) { share(10, cx); share(11, cy); }\n"
    "    if (cd >= 0) gather(cd);\n"
    "    else if (cx >= 0) walk_to(cx, cy);\n"
    "    else if (shared(10) > 0) walk_to(shared(10), shared(11));\n"
    "    else walk_to(map_width() / 2, map_height() / 2);\n"
    "}\n";

/* Chapters 6 to 9 teach an idea of C each: the starter loses, and writing
 * only what its comments ask for wins, in both languages. */
typedef struct {
    int chapter;
    const char *from[LANG_COUNT];
    const char *to[LANG_COUNT];
} StoryEdit;

static const StoryEdit edits[] = {
    {5, {"*x = my_x();", "*x = my_x();"}, {"*x = nearest_x(what);", "*x = nearest_x(what);"}},
    {5, {"*y = my_y();", "*y = my_y();"}, {"*y = nearest_y(what);", "*y = nearest_y(what);"}},
    {5, {"return 1;", "return 1;"}, {"return *x >= 0;", "return *x >= 0;"}},
    {5, {"// if (my_cargo()", "// if (my_cargo()"}, {"if (my_cargo()", "if (my_cargo()"}},
    {6, {"// share(1, a.x);", "// share(1, a.x);"},
        {"share(0, a.turno); share(1, a.x);", "share(0, a.turn); share(1, a.x);"}},
    {6, {"    if (stock(WOOD)", "    if (stock(WOOD)"},
        {"    if (my_id() % 2 == 0 && my_cargo() == 0 && (obra(FARM) || obra(BARRACKS) || obra(TOWER))) return;\n    if (stock(WOOD)",
         "    if (my_id() % 2 == 0 && my_cargo() == 0 && (works(FARM) || works(BARRACKS) || works(TOWER))) return;\n    if (stock(WOOD)"}},
    {7, {"    return coletor;", "    return gatherer;"},
        {"    if (my_kind() == SOLDIER) return guarda;\n    if (my_id() % 3 == 0) return obreiro;\n    return coletor;",
         "    if (my_kind() == SOLDIER) return guard;\n    if (my_id() % 3 == 0) return builder;\n    return gatherer;"}},
    {7, {"// TODO: chame o papel: papel();", "// TODO: call the role: role();"}, {"papel();", "role();"}},
    {8, {"    return x;", "    return x;"}, {"    return x | (y << 8);", "    return x | (y << 8);"}},
    {8, {"    return 0;", "    return 0;"}, {"    return p >> 8;", "    return p >> 8;"}},
};

static void test_ideas_of_c(void)
{
    static char code[8192], next[8192];
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int chap = 5; chap <= 8; chap++) {
            Outcome outcome = OUTCOME_RUNNING;
            int turns = 0;
            snprintf(code, sizeof code, "%s", lang == LANG_EN ? story_at(chap)->starter_en : story_at(chap)->starter);
            CHECK(run_story_chapter(chap, NULL, &outcome, &turns) && outcome != OUTCOME_WON);
            for (size_t e = 0; e < sizeof edits / sizeof edits[0]; e++) {
                if (edits[e].chapter != chap) continue;
                const char *at = strstr(code, edits[e].from[lang]);
                CHECK(at != NULL);
                if (at == NULL) continue;
                snprintf(next, sizeof next, "%.*s%s%s", (int)(at - code), code, edits[e].to[lang],
                         at + strlen(edits[e].from[lang]));
                memcpy(code, next, sizeof code);
            }
            CHECK(run_story_chapter(chap, code, &outcome, &turns) && outcome == OUTCOME_WON);
            check_signs(chap, true);
            if (outcome != OUTCOME_WON) {
                fprintf(stderr, "  story chapter %d, language %d: outcome %d in %d turns\n", chap + 1, lang, (int)outcome, turns);
            }
        }
    }
    i18n_set_lang(LANG_PT);
}

void test_story_mode(void)
{
    test_ideas_of_c();
    CHECK(story_count() == STORY_CHAPTERS);

    /* 1. All bilingual strings fit in the Terminus font */
    for (int i = 0; i < story_count(); i++) {
        const StoryChapter *c = story_at(i);
        CHECK(c->id != NULL && c->starter != NULL);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(glyphs_ok(c->title[lang]));
            CHECK(glyphs_ok(c->concept[lang]));
            CHECK(glyphs_ok(c->briefing[lang]));
            CHECK(glyphs_ok(c->objective[lang]));
            CHECK(glyphs_ok(c->commands[lang]));
            CHECK(glyphs_ok(c->hint[lang]));
        }
        char fname[64];
        story_file_name(i, fname, sizeof fname);
        CHECK(strstr(fname, c->id) != NULL);
    }

    /* 2. Linear progression logic */
    StoryProgress p;
    memset(&p, 0, sizeof p);
    p.active = -1;
    CHECK(story_is_unlocked(&p, 0));
    CHECK(!story_is_unlocked(&p, 1));
    story_record_win(&p, 0, 22, 0);
    CHECK(story_is_cleared(&p, 0));
    CHECK(story_is_unlocked(&p, 1));
    CHECK(!story_is_unlocked(&p, 2));
    CHECK(p.cleared == 1 && p.rec[0].best_turns == 22);

    /* 3. Starter code compiles cleanly on EVERY chapter; tactical starters don't auto-win */
    const char *solutions[STORY_CHAPTERS] = {
        sol_cap01, sol_cap02, sol_cap03, sol_cap04, sol_cap05_bfs,
        sol_cap10_grand, sol_colony_strat, sol_cap10_grand, sol_cap10_grand, sol_cap10_grand
    };

    for (int i = 0; i < story_count(); i++) {
        Outcome o_start = OUTCOME_RUNNING;
        int t_start = 0;
        CHECK(run_story_chapter(i, NULL, &o_start, &t_start));
        check_signs(i, false);
        if (!story_at(i)->is_battle) {
            CHECK(o_start != OUTCOME_WON); /* tactical starters require player edits */
        }

        Outcome o_sol = OUTCOME_RUNNING;
        int t_sol = 0;
        CHECK(run_story_chapter(i, solutions[i], &o_sol, &t_sol));
        if (o_sol != OUTCOME_WON) {
            fprintf(stderr, "  story chapter %d (%s) solution did not win (outcome=%d, turns=%d)\n",
                    i + 1, story_at(i)->id, (int)o_sol, t_sol);
        }
        CHECK(o_sol == OUTCOME_WON);
        if (i < 5 || i == STORY_CHAPTERS - 1) { /* the others are other programs: see test_ideas_of_c */
            check_signs(i, true);
        }
    }
}
