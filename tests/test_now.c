#include "test.h"

#include <string.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "arena/match.h"
#include "arena/scenarios.h"
#include "core/catalog.h"
#include "core/i18n.h"
#include "guide/call_site.h"
#include "guide/coach.h"
#include "guide/live_code.h"
#include "guide/now_fields.h"
#include "memories/memories.h"
#include "story/story.h"
#include "term/font.h"
#include "term/utf8.h"

/* What to do now: every activity says it in both languages, and it follows
 * the player's code, the last run and the match. */

static Match match; /* large */
static CoachTask tasks[COACH_TASKS];
static NowLine now[NOW_LINES];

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

static const char *line_of(int count, NowKind kind)
{
    for (int i = 0; i < count; i++) {
        if (now[i].kind == kind) return now[i].text;
    }
    return "";
}

/* The card of an activity: a task, and at least two things known of it. */
static void check_card(const char *id, int task_count)
{
    const int count = coach_now(tasks, task_count, now);
    if (count < 3) {
        fprintf(stderr, "  %s: %d lines on the card\n", id, count);
    }
    CHECK(count >= 3 && now[0].kind == NOW_TASK);
    for (int i = 0; i < count; i++) {
        CHECK(now[i].text[0] != 0 && drawable(now[i].text));
    }
}

/* --- every activity ------------------------------------------------------------------ */

static LiveCode code_of(const Mission *m, const char *pt, const char *en, VmDiag *mistake, VmFacts *facts)
{
    LiveCode live = {.text = i18n_lang() == LANG_EN ? en : pt, .starter = {pt, en}, .function = m->function != NULL ? m->function : "main", .checked = true};
    if (mission_look(m, live.text, mistake, facts)) {
        live.facts = facts;
    } else {
        live.mistake = mistake;
    }
    return live;
}

static void check_program(const Mission *m, const MemoryExercise *e, const char *pt, const char *en)
{
    static VmDiag mistake;
    static VmFacts facts;
    const LiveCode live = code_of(m, pt, en, &mistake, &facts);
    const ProgramCase c = {.mission = m, .exercise = e, .live = &live};
    check_card(m->id, coach_program_tasks(&c, tasks));
}

static void check_programs(void)
{
    for (int i = 0; i < mission_count(); i++) {
        const Mission *m = mission_at(i);
        check_program(m, NULL, mission_starter(m, LANG_PT), mission_starter(m, LANG_EN));
    }
    for (int i = 0; i < catalog_count(); i++) {
        const CatalogProblem *p = catalog_at(i);
        check_program(&p->mission, NULL, p->starter_lang[LANG_PT], p->starter_lang[LANG_EN]);
    }
    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        const MemoryExercise *e = memories_at(i);
        check_program(&e->mission, e, memories_starter(i, LANG_PT), memories_starter(i, LANG_EN));
    }
}

static void check_note(const char *id)
{
    const FieldNote *note = field_note(id);
    if (note == NULL) {
        fprintf(stderr, "  %s: no reason and no check in now_fields.c\n", id);
    }
    CHECK(note != NULL && note->why[i18n_lang()][0] && note->check[i18n_lang()][0]);
}

static void check_places(void)
{
    for (int i = 0; i < field_count(); i++) {
        const ArenaField *f = field_at(i);
        const char *en = f->starter_en != NULL ? *f->starter_en : *f->starter;
        const LiveCode live = {.text = i18n_lang() == LANG_EN ? en : *f->starter, .starter = {*f->starter, en}, .function = "on_turn_started", .checked = true};
        match_restart(&match, &(MatchStart){.scenario = f->scenario, .seed = ARENA_DEFAULT_SEED}, 1);
        check_note(f->scenario->id);
        check_card(f->scenario->id, coach_match_tasks(&(MatchCase){.match = &match, .live = &live, .field = i, .chapter = -1}, tasks));
    }
    for (int i = 0; i < story_count(); i++) {
        check_note(story_at(i)->id);
    }
    for (int i = 0; i < drill_count(); i++) {
        const Drill *d = drill_at(i);
        char starter[WT_FILE_MAX];
        drill_starter(d, starter, sizeof starter);
        const LiveCode live = {.text = starter, .starter = {starter, starter}, .checked = true};
        check_card(d->id, coach_drill_tasks(&(DrillCase){.drill = d, .live = &live}, tasks));
    }
}

/* --- a TODO follows the code ----------------------------------------------------------- */

static Todo first_todo(const LiveCode *live)
{
    Todo todos[TODO_MOST] = {0};
    CHECK(live_todos(live, todos) == 1);
    return todos[0];
}

static void test_todo_states(void)
{
    static const char START[] = "int soma(int a, int b) {\n    // TODO: some os dois\n    return 0;\n}\n";
    static const char MINE[] = "int soma(int a, int b) {\n    // TODO: some os dois\n    return a + b;\n}\n";
    char kept[sizeof MINE];
    memcpy(kept, MINE, sizeof MINE);
    LiveCode live = {.text = START, .starter = {START, START}, .function = "soma"};
    Todo todo = first_todo(&live);
    CHECK(todo.state == TODO_OPEN && todo.line == 2 && strcmp(todo.text, "some os dois") == 0);
    CHECK(live_untouched(&live));
    live.text = "int soma(int a, int b) {\n\n  // nada ainda\n    // TODO: some os dois\n  return 0;\n}\n";
    todo = first_todo(&live);
    CHECK(todo.state == TODO_OPEN && todo.line == 4 && live_untouched(&live)); /* spaces and comments are not an answer */
    live.text = MINE;
    CHECK(first_todo(&live).state == TODO_WRITTEN && !live_untouched(&live));
    live.proof = PROOF_FAILED;
    CHECK(first_todo(&live).state == TODO_FAILED);
    live.proof = PROOF_PASSED;
    CHECK(first_todo(&live).state == TODO_DONE);
    CHECK(strcmp(kept, MINE) == 0);
    CHECK(live_uses(MINE, "return") && !live_uses(MINE, "dois") && !live_uses(MINE, "som"));
}

/* --- the card follows the last run -------------------------------------------------------- */

static int program_card(const ProgramCase *c)
{
    return coach_now(tasks, coach_program_tasks(c, tasks), now);
}

static void test_program_follows(void)
{
    static MissionReport report;
    static VmDiag mistake;
    static VmFacts facts;
    static char first[sizeof now[0].text];
    const Mission *m = mission_at(mission_find("ronda"));
    const char *pt = mission_starter(m, LANG_PT), *en = mission_starter(m, LANG_EN);
    LiveCode live = code_of(m, pt, en, &mistake, &facts);
    ProgramCase c = {.mission = m, .live = &live};
    program_card(&c);
    snprintf(first, sizeof first, "%s", now[0].text);
    CHECK(strchr(line_of(NOW_LINES, NOW_WHERE), ':') != NULL);
    /* one that does not compile: the line and the reason of the compiler */
    live.text = "int main(void) {\n    int x = ;\n    return 0;\n}\n";
    CHECK(!mission_look(m, live.text, &mistake, &facts));
    live.mistake = &mistake;
    live.facts = NULL;
    int count = program_card(&c);
    CHECK(strcmp(now[0].text, first) != 0);
    CHECK(strstr(line_of(count, NOW_SEEN), mistake.msg) != NULL || strstr(now[0].text, mistake.msg) != NULL);
    /* one that runs and prints something else: the input and both answers */
    live.text = "int main(void){printf(\"Soma: 10\\n\"); return 0;}";
    CHECK(mission_look(m, live.text, &mistake, &facts));
    live.mistake = NULL;
    live.facts = &facts;
    live.proof = PROOF_FAILED;
    mission_check(m, live.text, &report);
    c.report = c.before = &report;
    count = program_card(&c);
    CHECK(count >= 3 && strstr(line_of(count, NOW_SEEN), "Soma: 10") != NULL);
}

static void test_match_follows(void)
{
    const int field = field_find("migalhas");
    const ArenaField *f = field_at(field);
    const char *en = f->starter_en != NULL ? *f->starter_en : *f->starter;
    LiveCode live = {.text = *f->starter, .starter = {*f->starter, en}, .function = "on_turn_started", .checked = true};
    const MatchCase c = {.match = &match, .live = &live, .field = field, .chapter = -1};
    char before[sizeof now[0].text];
    match_restart(&match, &(MatchStart){.scenario = f->scenario, .seed = ARENA_DEFAULT_SEED}, 1);
    int count = coach_now(tasks, coach_match_tasks(&c, tasks), now);
    snprintf(before, sizeof before, "%s", line_of(count, NOW_SEEN));
    CHECK(before[0] != 0);
    static BotProgram bot;
    Worktree files;
    wt_init(&files);
    CHECK(wt_write(&files, "bot.c", "void on_turn_started(void) { move(EAST); }") == WT_OK);
    CHECK(bot_build(&bot, &files));
    match_play_turn(&match, &(Programs){.colony = &bot});
    count = coach_now(tasks, coach_match_tasks(&c, tasks), now);
    CHECK(strcmp(before, line_of(count, NOW_SEEN)) != 0); /* the rat is elsewhere */
    bot_free(&bot);
    wt_free(&files);
}

/* --- a match shows whether what was written had its turn ------------------------------------ */

static Proved proved;

static const char ORDERS[] = "void on_colony_turn(void) {\n    // TODO: recrute\n}\n\nvoid on_turn_started(void) {\n    stay();\n}\n";

/* The TODO after three turns with this program. */
static Todo todo_after(const char *code, int turns)
{
    static const SignGoal goals[TODO_GOALS] = {{SIGN_RATS, 4}};
    static BotProgram bot;
    static RunTrace trace;
    LiveCode live = {.text = code, .starter = {ORDERS, ORDERS}, .checked = true, .trace = &trace, .goals = goals, .proved = &proved};
    Worktree files;
    wt_init(&files);
    CHECK(wt_write(&files, "bot.c", code) == WT_OK && bot_build(&bot, &files));
    CHECK(bot_source(&bot, "bot.c", &live.file) != NULL);
    match_restart(&match, &(MatchStart){.setup = story_at(2)->setup, .seed = 10}, 1);
    memset(&trace, 0, sizeof trace);
    CHECK(strcmp(code, ORDERS) == 0 || proved.count > 0 || first_todo(&live).state == TODO_WRITTEN);
    for (int i = 0; i < turns; i++) {
        match_play_turn(&match, &(Programs){.colony = &bot});
        trace_note(&trace, &match, &bot);
    }
    const Todo todo = first_todo(&live);
    coach_match_tasks(&(MatchCase){.match = &match, .live = &live, .files = &files, .chapter = 2}, tasks);
    bot_free(&bot);
    wt_free(&files);
    return todo;
}

/* The TODO of this program, as the match shows it after a while. */
static Todo first_done(const char *code)
{
    return todo_after(code, 40);
}

static void test_trace(void)
{
    static const char HEAD[] = "void on_colony_turn(void) {\n    // TODO: recrute\n";
    static const char TAIL[] = "}\n\nvoid on_turn_started(void) {\n    stay();\n}\n";
    char code[400];
    CHECK(todo_after(ORDERS, 3).state == TODO_OPEN);
    snprintf(code, sizeof code, "%s    if (stored() >= price(WORKER)) {\n        recruit(WORKER);\n    }\n%s", HEAD, TAIL);
    const Todo ran = todo_after(code, 1);
    CHECK((ran.state == TODO_RAN || ran.state == TODO_DONE) && ran.goal == 4 && ran.now >= 3);
    CHECK(todo_after(code, 40).state == TODO_DONE); /* a rat was born */
    CHECK(coach_next(tasks, COACH_TASKS)->text[0] != 0 && strstr(coach_next(tasks, COACH_TASKS)->text, "TODO") == NULL);
    const Todo kept = first_done(code);
    CHECK(live_prove(&proved, &kept, 1) && !live_prove(&proved, &kept, 1));
    CHECK(todo_after(code, 0).state == TODO_DONE); /* it stays so in the next match */
    snprintf(code, sizeof code, "%s    if (stored() > 9999) {\n        recruit(WORKER);\n    }\n%s", HEAD, TAIL);
    const Todo todo = todo_after(code, 3);
    CHECK(todo.state == TODO_PARTLY && todo.idle == 4);
    CHECK(strstr(coach_next(tasks, COACH_TASKS)->text, "4") != NULL && coach_next(tasks, COACH_TASKS)->how[0] != 0);
    snprintf(code, sizeof code, "%s    return;\n    recruit(WORKER);\n%s", HEAD, TAIL);
    CHECK(todo_after(code, 3).state != TODO_WRITTEN);
}

/* A refusal inside a ready-made file is told where bot.c asked for it. */
static void test_call_site(void)
{
    CallSite from;
    Worktree files;
    wt_init(&files);
    CHECK(wt_write(&files, "lib.c", "static void step(int d) {\n    move(d);\n}\n\nvoid walk(int x) {\n    step(x);\n}\n") == WT_OK);
    CHECK(wt_write(&files, "bot.c", "// walk(0)\nvoid on_turn_started(void) {\n    walk(1);\n    walk(2);\n}\n") == WT_OK);
    CHECK(call_site_of(&files, "lib.c", 2, &from) && strcmp(from.function, "walk") == 0);
    CHECK(from.count == 2 && from.lines[0] == 3 && from.lines[1] == 4);
    CHECK(!call_site_of(&files, "bot.c", 3, &from) && !call_site_of(&files, "outro.c", 1, &from));
    wt_free(&files);
}

/* Every cause of a lost turn has something to do about it. */
static void check_advice(void)
{
    for (int cause = REFUSE_NONE + 1; cause < WASTE_CAUSES; cause++) {
        CHECK(drawable(waste_advice(cause)));
    }
    for (int sign = SIGN_NONE + 1; sign < SIGNS; sign++) {
        char text[80];
        todo_count(&(Todo){.sign = (Sign)sign, .now = 1, .goal = 2}, text, sizeof text);
        CHECK(drawable(text));
    }
}

void test_now(void)
{
    const Lang before = i18n_lang();
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        check_programs();
        check_places();
        check_advice();
    }
    i18n_set_lang(before);
    test_todo_states();
    test_program_follows();
    test_match_follows();
    test_trace();
    test_call_site();
}
