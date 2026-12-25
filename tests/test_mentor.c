#include "test.h"

#include <string.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "arena/match.h"
#include "arena/run.h"
#include "arena/run_code.h"
#include "arena/scenarios.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "guide/coach.h"
#include "guide/ladder.h"
#include "guide/tier.h"
#include "guide/topics.h"
#include "guide/trail.h"
#include "guide/whys.h"
#include "story/story.h"
#include "term/font.h"
#include "term/utf8.h"

/* What R-07 teaches: every activity has five hints and a reason, no page
 * asks for what was not taught before it, and what a match tells is what
 * happened in it. */

static Match match; /* large */
static Waste waste;
static Ledger ledger;
static Worktree files;

/* --- the texts --------------------------------------------------------------------- */

static bool drawable(const char *s)
{
    uint32_t cp;
    size_t n;
    for (const char *p = s; (n = utf8_decode(p, &cp)) > 0; p += n) {
        if (cp != '\n' && !font_has_glyph(cp)) {
            fprintf(stderr, "  missing glyph U+%04X in: %s\n", (unsigned)cp, s);
            return false;
        }
    }
    return s[0] != 0;
}

/* The characters of the widest line that does not wrap: code and drawings. */
static int widest_code(const char *s)
{
    int most = 0;
    while (*s != 0) {
        const size_t len = strcspn(s, "\n");
        int cells = 0;
        for (size_t i = 0; i < len; i++) {
            cells += ((unsigned char)s[i] & 0xC0) != 0x80;
        }
        if (strncmp(s, "  ", 2) == 0 && cells > most) {
            most = cells;
        }
        s += len + (s[len] == '\n');
    }
    return most;
}

/* Five hints, each one with something of its own to say. */
static void check_ladder(Subject s, const char *name)
{
    static char step[HINT_PARTIAL + 1][LADDER_TEXT];
    for (int l = HINT_CONCEPT; l <= HINT_PARTIAL; l++) {
        ladder_text(s, (HintLevel)l, step[l], sizeof step[l]);
        bool ok = drawable(step[l]);
        for (int before = HINT_CONCEPT; before < l; before++) {
            ok = ok && strcmp(step[l], step[before]) != 0;
        }
        if (!ok) {
            fprintf(stderr, "  %s: hint %d is empty or repeated\n", name, l);
        }
        CHECK(ok);
    }
}

static void check_activity(Activity a)
{
    int found[WHYS_MOST];
    const char *page = topic_page_of(a);
    check_ladder(subject_of(a), activity_id(a));
    if (page == NULL || whys_for(&a, NULL, found) == 0) {
        fprintf(stderr, "  %s: page %s, without a reason\n", activity_id(a), page != NULL ? page : "none");
    }
    CHECK(page != NULL && topic_find(page) >= 0);
    CHECK(whys_for(&a, NULL, found) > 0);
}

static void test_ladders(void)
{
    const Lang before = i18n_lang();
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int kind = 0; kind < ACTIVITY_KINDS; kind++) {
            for (int i = 0; i < activity_count((ActivityKind)kind); i++) {
                check_activity((Activity){(ActivityKind)kind, i});
            }
        }
        for (int k = 0; k < ROUND_KINDS; k++) {
            check_ladder((Subject){SUBJECT_ROUND, k}, round_name((RoundKind)k));
        }
        for (int k = TASK_NONE + 1; k < TASK_KINDS; k++) {
            check_ladder((Subject){SUBJECT_TASK, k}, task_name((TaskKind)k));
        }
        for (int i = 0; i < drill_count(); i++) {
            check_ladder((Subject){SUBJECT_DRILL, i}, drill_at(i)->id);
        }
        for (int i = 0; i < whys_count(); i++) {
            CHECK(drawable(whys_at(i)->question[lang]) && drawable(whys_at(i)->body[lang]));
            CHECK(whys_find(whys_at(i)->id) == i);
            CHECK(strlen(whys_at(i)->question[lang]) <= WHYS_COLS);
            CHECK(widest_code(whys_at(i)->body[lang]) <= WHYS_COLS);
        }
    }
    i18n_set_lang(before);
}

/* The piece of code of a battle's hint builds with the names it assumes, next
 * to the library every run starts with. */
static void check_piece(Subject s, const char *name)
{
    static BotProgram bot;
    char piece[LADDER_TEXT];
    char code[LADDER_TEXT + 600];
    Worktree wt;
    ladder_text(s, HINT_PARTIAL, piece, sizeof piece);
    snprintf(code, sizeof code,
             "#include \"lib.h\"\nint perigo(int x, int y, int t) { return x + y + t < 0; }\nint danger(int x, int y, int t) { return perigo(x, y, t); }\n"
             "void piece(int i, int j, int best) {\n    int soma = 3, sum = 3, a = 0, b = 0;\n    for (int d = 0; d < 1; d++) {\n%s\n    }\n}\n"
             "void on_turn_started(void) { piece(0, 1, -1); }\n", piece);
    wt_init(&wt);
    run_starter_project(&wt);
    CHECK(wt_write(&wt, "bot.c", code) == WT_OK);
    const bool ok = bot_build(&bot, &wt);
    if (!ok) {
        fprintf(stderr, "  %s, line %d: %s\n%s\n", name, bot.result.diag.line, bot.result.diag.msg, piece);
    }
    CHECK(ok);
    bot_free(&bot);
    wt_free(&wt);
}

static void test_pieces(void)
{
    for (int k = 0; k < ROUND_KINDS; k++) {
        check_piece((Subject){SUBJECT_ROUND, k}, round_name((RoundKind)k));
    }
    for (int k = TASK_NONE + 1; k < TASK_KINDS; k++) {
        check_piece((Subject){SUBJECT_TASK, k}, task_name((TaskKind)k));
    }
}

/* "kind:id kind:id": every one of them exists. */
static bool named_activities(const char *list)
{
    static const char *const kinds[ACTIVITY_KINDS] = {"mission", "field", "chapter", "problem", "exercise"};
    char text[600];
    snprintf(text, sizeof text, "%s", list != NULL ? list : "");
    for (char *word = strtok(text, " "); word != NULL; word = strtok(NULL, " ")) {
        char *id = strchr(word, ':');
        int kind = 0;
        if (id == NULL) return false;
        *id++ = 0;
        while (kind < ACTIVITY_KINDS && strcmp(kinds[kind], word) != 0) kind++;
        if (kind == ACTIVITY_KINDS || activity_find((ActivityKind)kind, id) < 0) {
            fprintf(stderr, "  no activity %s:%s\n", word, id);
            return false;
        }
    }
    return true;
}

static void test_whys(void)
{
    char line[200];
    int found[WHYS_MOST];
    for (int i = 0; i < whys_count(); i++) {
        CHECK(named_activities(whys_at(i)->activities));
    }
    /* what the player asked for: the width, and one more or one less */
    const Activity first = {ACTIVITY_FIELD, field_find("entrega")};
    const char *code = "int w = map_width(); // my_y() + 1\nif (look(my_x() + 1, my_y()) == CRUMBS) { gather(EAST); }\n";
    const int n = whys_for(&first, code, found);
    bool beside = false;
    bool width = false;
    for (int i = 0; i < n; i++) {
        const int at = whys_line(whys_at(found[i]), code, line, sizeof line);
        beside = beside || (at == 2 && strstr(line, "my_x() + 1") != NULL);
        width = width || (at == 1 && strstr(line, "map_width()") != NULL);
    }
    CHECK(beside && width);
}

/* --- what comes before what ---------------------------------------------------------- */

/* The first place of the trail that teaches a page, or -1: another module does. */
static int first_taught(const char *page)
{
    const int topic = topic_find(page);
    for (int i = 0; topic >= 0 && i < trail_count(); i++) {
        const Stage s = trail_at(i);
        const Activity a = {s.kind == STAGE_FIELD ? ACTIVITY_FIELD : ACTIVITY_MISSION, s.index};
        if (topic_teaches(topic, a)) {
            return i;
        }
    }
    return -1;
}

/* How many pages are under this one; more than there are means a circle. */
static int depth_of(const char *page, int limit)
{
    const char *needs[TOPIC_NEEDS_MOST];
    const int n = topic_needs(page, needs);
    int most = 0;
    for (int i = 0; i < n && limit > 0; i++) {
        const int d = 1 + depth_of(needs[i], limit - 1);
        most = d > most ? d : most;
    }
    return limit > 0 ? most : 1000;
}

static void test_needs(void)
{
    for (int t = 0; t < topic_count(); t++) {
        const char *needs[TOPIC_NEEDS_MOST];
        const char *page = topic_page(t);
        const int n = topic_needs(page, needs);
        const int here = first_taught(page);
        CHECK(depth_of(page, 20) < 20);
        for (int i = 0; i < n; i++) {
            const int before = first_taught(needs[i]);
            if (here >= 0 && (before < 0 || before >= here)) {
                fprintf(stderr, "  %s (stage %d) asks for %s (stage %d)\n", page, here + 1, needs[i], before + 1);
            }
            CHECK(here < 0 || (before >= 0 && before < here));
        }
    }
}

/* Every activity has a tier, all five are in use, and the first steps of the
 * trail are the easy ones. */
static void test_tiers(void)
{
    int count[TIER_COUNT] = {0};
    for (int kind = 0; kind < ACTIVITY_KINDS; kind++) {
        for (int i = 0; i < activity_count((ActivityKind)kind); i++) {
            const Tier t = tier_of((Activity){(ActivityKind)kind, i});
            CHECK(t >= TIER_INTRO && t < TIER_COUNT);
            count[t]++;
        }
    }
    for (int t = 0; t < TIER_COUNT; t++) {
        CHECK(count[t] > 0 && tier_name((Tier)t)[0] != 0);
    }
    CHECK(tier_of((Activity){ACTIVITY_FIELD, field_find("passo")}) == TIER_INTRO);
    CHECK(tier_of((Activity){ACTIVITY_FIELD, field_find("busca")}) == TIER_GUIDED);
}

/* --- what a match tells -------------------------------------------------------------- */

static Outcome play(const MatchStart *start, const char *code, int turns)
{
    static BotProgram bot;
    static BotProgram foe;
    wt_free(&files);
    wt_init(&files);
    CHECK(wt_write(&files, "bot.c", code) == WT_OK);
    bot_free(&bot);
    if (!bot_build(&bot, &files)) {
        fprintf(stderr, "  %d: %s\n", bot.result.diag.line, bot.result.diag.msg);
    }
    CHECK(bot.result.ok);
    match_restart(&match, start, 1);
    waste_start(&waste, &match.arena);
    ledger_start(&ledger, &match.arena);
    while (match.arena.outcome == OUTCOME_RUNNING && match.arena.turn < turns) {
        match_play_turn(&match, &(Programs){.colony = &bot, .rival = &foe});
        waste_note(&waste, &match, &bot);
        ledger_note(&ledger, &match);
    }
    return match.arena.outcome;
}

static Outcome play_field(const char *id, const char *code)
{
    return play(&(MatchStart){.scenario = field_at(field_find(id))->scenario, .seed = ARENA_DEFAULT_SEED}, code, 1000);
}

static MatchCase case_of(const char *id)
{
    return (MatchCase){.match = &match, .waste = &waste, .ledger = &ledger, .files = &files, .field = id != NULL ? field_find(id) : 0, .chapter = -1};
}

static bool any_with(const Finding *f, int n, FoundKind kind, const char *text)
{
    for (int i = 0; i < n; i++) {
        if (f[i].kind == kind && (strstr(f[i].what, text) != NULL || strstr(f[i].where, text) != NULL)) {
            return true;
        }
    }
    return false;
}

static int undone(const CoachTask *t, int n, Duty duty)
{
    int left = 0;
    for (int i = 0; i < n; i++) {
        left += t[i].duty == duty && !t[i].done;
    }
    return left;
}

static void test_findings(void)
{
    static Finding f[COACH_FINDINGS];
    static CoachTask t[COACH_TASKS];
    /* a rat against the wall: the line, the count and the consequence */
    CHECK(play_field("passo", "void on_turn_started(void) {\n    move(WEST);\n}\n") != OUTCOME_WON);
    MatchCase c = case_of("passo");
    int n = coach_match_findings(&c, f);
    CHECK(n > 0 && any_with(f, n, FOUND_FACT, "bot.c") && !any_with(f, n, FOUND_GOOD, "turno"));
    CHECK(coach_next(t, coach_match_tasks(&c, t))->duty == DUTY_REQUIRED);
    for (int i = 0; i < n; i++) {
        CHECK(f[i].why == NULL || whys_find(f[i].why) >= 0);
        CHECK(drawable(f[i].what));
    }
    /* and the way out: what was required is done, and the code is the player's */
    const char *code = "void on_turn_started(void) {\n    move(EAST);\n}\n";
    CHECK(play_field("passo", code) == OUTCOME_WON);
    n = coach_match_findings(&c, f);
    CHECK(n > 0 && f[0].kind == FOUND_GOOD);
    CHECK(undone(t, coach_match_tasks(&c, t), DUTY_REQUIRED) == 0);
    CHECK(strcmp(wt_read(&files, "bot.c"), code) == 0);
    /* nothing ran: nothing is claimed */
    match_restart(&match, &(MatchStart){.scenario = field_at(0)->scenario, .seed = 1}, 1);
    waste_start(&waste, &match.arena);
    ledger_start(&ledger, &match.arena);
    CHECK(coach_match_findings(&c, f) == 0);
}

/* Each round asks for something else, and none of them touches the code. */
static void test_new_round(void)
{
    static CoachTask t[COACH_TASKS];
    const char *code = "void on_turn_started(void) { stay(); }\n";
    const MatchStart start = {.setup = {.size = 32, .pace = PACE_NORMAL}, .seed = 5};
    const MatchCase c = case_of(NULL);
    char last[320] = "";
    int changes = 0;
    CHECK(play(&start, code, 1) == OUTCOME_RUNNING);
    const int every = match.arena.round_every;
    CHECK(every > 0);
    for (int r = 1; r <= 4 && every > 0; r++) {
        if (play(&start, code, every * r + 1) != OUTCOME_RUNNING) {
            break;
        }
        const int n = coach_match_tasks(&c, t);
        const char *name = round_name(match.arena.now);
        const char *told = "";
        for (int i = 0; i < n; i++) {
            told = strstr(t[i].text, name) != NULL && told[0] == 0 ? t[i].text : told;
        }
        CHECK(told[0] != 0 && undone(t, n, DUTY_REQUIRED) > 0);
        changes += strcmp(last, told) != 0;
        snprintf(last, sizeof last, "%s", told);
        CHECK(strcmp(wt_read(&files, "bot.c"), code) == 0);
    }
    CHECK(changes >= 2);
}

/* --- five players ---------------------------------------------------------------------- */

/* The starter with the first piece replaced. */
static const char *edited(const char *id, const char *from, const char *to)
{
    static char out[8000];
    const char *s = *field_at(field_find(id))->starter;
    const char *at = strstr(s, from);
    CHECK(at != NULL);
    if (at != NULL) {
        snprintf(out, sizeof out, "%.*s%s%s", (int)(at - s), s, to, at + strlen(from));
    }
    return out;
}

/* One word, and the first field is done. */
static void absolute_beginner(void)
{
    CHECK(play_field("passo", *field_at(field_find("passo"))->starter) != OUTCOME_WON);
    CHECK(play_field("passo", edited("passo", "WEST", "EAST")) == OUTCOME_WON);
}

/* if, else and comparisons: the first fields need no queue, array or loop. */
static void knows_basic_c(void)
{
    CHECK(play_field("curva", "void on_turn_started(void) {\n    if (look(my_x() + 1, my_y()) != WALL) { move(EAST); }\n"
                              "    else { move(SOUTH); }\n}\n") == OUTCOME_WON);
    CHECK(play_field("entrega", "void on_turn_started(void) {\n    if (my_cargo() < cargo_max()) {\n"
                                "        if (look(my_x() + 1, my_y()) == CRUMBS) { gather(EAST); } else { move(EAST); }\n"
                                "    } else if (look(my_x() - 1, my_y()) == NEST) { drop(WEST); } else { move(WEST); }\n}\n") == OUTCOME_WON);
    /* the first open field: the TODO of the starter is one if, with the functions it brings */
    CHECK(play_field("migalhas", edited("migalhas", "    // TODO: com a carga cheia, isto é, quando\n",
                                        "    if (my_cargo() == cargo_max()) {\n        int n = neighbor(NEST);\n"
                                        "        if (n >= 0) { drop(n); return; }\n        int h = step_toward(nest_x(), nest_y());\n"
                                        "        if (h >= 0) { move(h); }\n        return;\n    }\n")) == OUTCOME_WON);
}

/* Rats that never look at each other jam: R-07 names the line, counts the
 * turns, and does not say which algorithm to write. */
static void finds_the_jam(void)
{
    static Finding f[COACH_FINDINGS];
    CHECK(play_field("migalhas",
                     "int far(int a, int b) { return a > b ? a - b : b - a; }\n"
                     "int toward(int x, int y) {\n    if (x > my_x() && look(my_x() + 1, my_y()) != WALL) { return EAST; }\n"
                     "    if (x < my_x() && look(my_x() - 1, my_y()) != WALL) { return WEST; }\n"
                     "    return y > my_y() ? SOUTH : NORTH;\n}\n"
                     "void on_turn_started(void) {\n    int full = my_cargo() == cargo_max();\n"
                     "    int x = full ? nest_x() : nearest_x(CRUMBS);\n    int y = full ? nest_y() : nearest_y(CRUMBS);\n"
                     "    int d = toward(x, y);\n    if (far(x, my_x()) + far(y, my_y()) > 1) { move(d); }\n"
                     "    else if (full) { drop(d); }\n    else { gather(d); }\n}\n") == OUTCOME_LOST_TIME);
    const MatchCase c = case_of("migalhas");
    const int n = coach_match_findings(&c, f);
    CHECK(any_with(f, n, FOUND_FACT, "bot.c:12") && !any_with(f, n, FOUND_GOOD, ""));
    for (int i = 0; i < n; i++) {
        CHECK(strstr(f[i].how, "BFS") == NULL && f[i].how[0] != 0);
    }
}

/* The queue, where it is taught. */
static void studies_structures(void)
{
    CHECK(play_field("busca", edited("busca", "// TODO: quem foi visto agora entra\n            // no fim da fila.",
                                     "fila[fim] = v; fim++;")) == OUTCOME_WON);
}

/* The maze by hand: an array of steps gets there without a search. */
static void goes_another_way(void)
{
    const int maze = 4;
    const StoryChapter *c = story_at(maze);
    CHECK(strcmp(c->id, "cap05") == 0);
    const char *code = "char way[] = \"SSSEENEESEENNNEESSS\";\nvoid on_turn_started(void) {\n    char c = way[turn() - 1];\n"
                       "    if (c == 'S') move(SOUTH);\n    if (c == 'N') move(NORTH);\n    if (c == 'E') move(EAST);\n}\n";
    if (play(&(MatchStart){.scenario = c->scenario, .seed = c->seed}, code, 100) != OUTCOME_WON) {
        fprintf(stderr, "  maze: rat at %d,%d on turn %d\n", match.arena.units[0].x, match.arena.units[0].y, match.arena.turn);
    }
    CHECK(match.arena.outcome == OUTCOME_WON);
}

/* Who needs no help is shown none, and nothing waits for it. */
static void needs_no_hints(void)
{
    ladder_forget();
    CHECK(play_field("passo", "void on_turn_started(void) { move(EAST); }\n") == OUTCOME_WON);
    for (int i = 0; i < field_count(); i++) {
        CHECK(ladder_seen((Subject){ACTIVITY_FIELD, i}) == HINT_OFF);
    }
    CHECK(hint_next(HINT_OFF, LEVEL_PURIST) != HINT_PARTIAL && hint_next(HINT_STRUCTURE, LEVEL_ADVANCED) == HINT_OFF);
}

/* Asking for one goes one step, and going back keeps the way open. */
static void test_asking(void)
{
    const Subject s = {ACTIVITY_FIELD, 2};
    HintLevel l = HINT_OFF;
    int steps = 0;
    ladder_forget();
    while ((l = hint_next(l, LEVEL_BEGINNER)) != HINT_OFF && steps < 9) {
        CHECK((int)l == ++steps);
        ladder_see(s, l);
    }
    CHECK(steps == HINT_PARTIAL);
    CHECK(hint_before(HINT_PARTIAL, LEVEL_BEGINNER) == HINT_PSEUDOCODE);
    CHECK(ladder_seen(s) == HINT_PARTIAL);
    ladder_see(s, HINT_CONCEPT);
    CHECK(ladder_seen(s) == HINT_PARTIAL);
    ladder_forget();
    CHECK(ladder_seen(s) == HINT_OFF);
}

static bool task_done(const ProgramCase *c, StrId id)
{
    CoachTask tasks[COACH_TASKS];
    int count = coach_program_tasks(c, tasks);
    for (int i = 0; i < count; i++) {
        if (strcmp(tasks[i].text, tr(id)) == 0) return tasks[i].done;
    }
    CHECK(false);
    return false;
}

static void test_program_evidence(void)
{
    static MissionReport report;
    ProgramCase c = {.mission = mission_at(mission_find("acordar")), .report = &report};
    mission_check(c.mission, c.mission->starter, &report);
    CHECK(task_done(&c, S_MN_T_BUILD) && !task_done(&c, S_MN_T_OUTPUT) && report.demonstrated);
    mission_check(c.mission, "int main(void){printf(\"Terminal restaurado: 4 ratos.\\n\"); return 0;}", &report);
    CHECK(report.status == MISSION_MISSING_CONCEPT && task_done(&c, S_MN_T_OUTPUT) && !report.demonstrated);
    c.mission = mission_at(mission_find("soma_v"));
    mission_check(c.mission, c.mission->starter, &report);
    CHECK(task_done(&c, S_MN_T_ARRAY) && !task_done(&c, S_MN_T_OUTPUT));
    c.mission = mission_at(mission_find("ronda"));
    mission_check(c.mission, "int main(", &report);
    CHECK(!task_done(&c, S_MN_T_BUILD) && !task_done(&c, S_MN_T_FIRST));
    mission_check(c.mission, "int main(void){printf(\"Soma: 10\\n\"); return 0;}", &report);
    CHECK(task_done(&c, S_MN_T_FIRST) && !task_done(&c, S_MN_T_EMPTY) && !task_done(&c, S_MN_T_OUTPUT));
    mission_check(c.mission, "int main(void){printf(\"Soma: %d\\n\",ler()?10:0); return 0;}", &report);
    CHECK(task_done(&c, S_MN_T_EMPTY) && !task_done(&c, S_MN_T_OUTPUT));
    c.report = NULL;
    CHECK(!task_done(&c, S_MN_T_EMPTY) && !task_done(&c, S_MN_T_BUILD));
}

static void test_memory_evidence(void)
{
    static MissionReport report;
    Finding found[COACH_FINDINGS];
    Lang before = i18n_lang();
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < MEMORIES_EXERCISES; i++) {
            const MemoryExercise *e = memories_at(i);
            const char *source = memories_starter(i, (Lang)lang);
            ProgramCase c = {.mission = &e->mission, .exercise = e, .report = &report};
            if (e->mode == MEM_PREDICT) {
                c.verdict = memories_predict(e, source, "-98765", &report);
                CHECK(c.verdict == VERDICT_OTHER_GUESS && coach_program_findings(&c, found) == 1);
                CHECK(strcmp(found[0].what, tr(S_MN_F_PREDICT)) == 0 && found[0].how[0]);
                char answer[VM_OUTPUT_BYTES];
                memories_answer(e, &report, answer, sizeof answer);
                c.verdict = memories_predict(e, source, answer, &report);
                CHECK(c.verdict == VERDICT_DONE && coach_program_findings(&c, found) == 1);
                CHECK(found[0].kind == FOUND_GOOD && task_done(&c, S_MN_T_PREDICT));
            } else if (e->mode == MEM_OPTIMIZE || e->mode == MEM_LEARN) {
                c.verdict = memories_check(e, source, &report);
                CHECK(coach_program_findings(&c, found) == 1 && found[0].kind == FOUND_FACT);
                if (e->mode == MEM_OPTIMIZE) {
                    char expected[240];
                    snprintf(expected, sizeof expected, tr(e->max_steps ? S_MR_EXPENSIVE_STEPS : S_MR_EXPENSIVE_TEXT),
                             memories_cost(e, &report), memories_limit(e));
                    CHECK(strcmp(found[0].what, expected) == 0 && found[0].effect[0] && found[0].how[0]);
                    CHECK(task_done(&c, S_MN_T_OUTPUT));
                } else {
                    CHECK(!task_done(&c, S_MN_T_WALK) && strcmp(found[0].how, tr(S_MR_WALK_TEXT)) == 0);
                }
            }
        }
    }
    i18n_set_lang(before);
}

void test_mentor(void)
{
    test_program_evidence();
    test_memory_evidence();
    wt_init(&files);
    test_ladders();
    test_pieces();
    test_whys();
    test_needs();
    test_tiers();
    test_findings();
    test_new_round();
    absolute_beginner();
    knows_basic_c();
    finds_the_jam();
    studies_structures();
    goes_another_way();
    needs_no_hints();
    test_asking();
    wt_free(&files);
}
