#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena/fields.h"
#include "arena/match.h"
#include "arena/rivals.h"
#include "arena/scenarios.h"
#include "core/code_text.h"
#include "core/starters.h"
#include "guide/now_fields.h"
#include "guide/trail.h"
#include "memories/memories.h"
#include "term/font.h"
#include "term/utf8.h"

/* The path through the game, and the Arena's fields: each starts from a
 * program that does not win and is won by finishing what it asks. */

static Match match;
static Signs signs; /* of the last field played */

/* Plays a field with a program, to the end. */
static Outcome play(int field, const char *source)
{
    static BotProgram bot;
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", source);
    bot_init(&bot);
    Outcome end = OUTCOME_LOST_COLONY;
    if (bot_build(&bot, &wt)) {
        memset(&match, 0, sizeof match);
        memset(&signs, 0, sizeof signs);
        match_restart(&match, &(MatchStart){.scenario = field_at(field)->scenario, .seed = ARENA_DEFAULT_SEED}, 1);
        while (match.arena.outcome == OUTCOME_RUNNING) {
            match_play_turn(&match, &(Programs){.colony = &bot});
            signs_note(&signs, &match.arena);
        }
        end = match.arena.outcome;
    } else {
        fprintf(stderr, "  %s:%d: %s\n", bot.result.diag.file, bot.result.diag.line, bot.result.diag.msg);
    }
    bot_free(&bot);
    wt_free(&wt);
    return end;
}

/* The starter with one piece replaced, as the hint says. */
static char *finished(const char *s, const char *from, const char *to)
{
    const char *at = strstr(s, from);
    char *out = malloc(strlen(s) + strlen(to) + 1);
    if (at == NULL || out == NULL) {
        free(out);
        return NULL;
    }
    size_t head = (size_t)(at - s);
    memcpy(out, s, head);
    strcpy(out + head, to);
    strcat(out, at + strlen(from));
    return out;
}

/* What says that each TODO is done: the program that comes with the field
 * never shows it, and the finished one always does. */
static void check_signs(int field, bool finished)
{
    const char *id = field_at(field)->scenario->id;
    const SignGoal *goals = field_note(id)->goals;
    const char *next = *field_at(field)->starter;
    int todos = 0;
    while ((next = strstr(next, "// TODO")) != NULL) {
        next++;
        todos++;
    }
    CHECK(goals[0].sign != SIGN_NONE && todos <= TODO_GOALS && (todos < 2 || goals[1].sign != SIGN_NONE));
    for (int i = 0; i < TODO_GOALS; i++) {
        if (goals[i].sign != SIGN_NONE && signs_met(&signs, goals[i]) != finished) {
            fprintf(stderr, "  field %s, TODO %d: sign %d at %d of %d\n", id, i, goals[i].sign, signs.most[goals[i].sign], goals[i].goal);
            CHECK(false);
        }
    }
}

static void test_lessons(void)
{
    /* the field, and each piece of the starter with what takes its place */
    static const char *const answers[][5] = {
        {"passo", "WEST", "EAST"},
        {"curva", "// TODO: e senão? O corredor vira para o sul.", "else { move(SOUTH); }"},
        {"entrega",
         "// TODO: bochecha cheia.\n        // O ninho fica a oeste. Ao lado dele,\n        // drop(WEST); longe dele, ande.",
         "if (look(my_x() - 1, my_y()) == NEST) { drop(WEST); } else { move(WEST); }"},
        {"dentes", "int d = EAST;\n    if (", "for (int d = 0; d < 4; d++) if ("},
        {"caminho", "return NORTH;",
         "if (tx < my_x()) { return WEST; } if (ty > my_y()) { return SOUTH; } return NORTH;"},
        {"rota", "int rota[4] = {EAST, EAST, SOUTH, SOUTH};",
         "int rota[11] = {EAST, EAST, SOUTH, SOUTH, WEST, WEST, SOUTH, SOUTH, EAST, EAST, EAST};"},
        {"radar", "// TODO: entregue x e y\n                // a quem chamou.", "*px = x; *py = y;"},
        {"bilhete", "// TODO: e quando o bilhete acaba?", "if (bilhetes[b][i] == '\\0') { b++; i = 0; }"},
        {"desvio", "{d, d + 1, d + 3, d + 2}", "{d + 1, d, d + 3, d + 2}"},
        {"fio", "return NORTH;\n}\n\nvoid explora", "int d = shared(topo); share(0, topo - 1); return (d + 2) % 4;\n}\n\nvoid explora"},
        {"busca", "// TODO: quem foi visto agora entra\n            // no fim da fila.", "fila[fim] = v; fim++;"},
        {"ordens", "// TODO: o rato que pegar agora precisa deixar\n    // a fila pronta para o rato seguinte.", "share(0, proxima + 1);"},
        {"estados", "        estado = ENTREGA;\n    }\n    if (estado == ENTREGA &&", "        estado = VOLTA;\n    }\n    if (estado == VOLTA && estou(5, 5)) { estado = ENTREGA; }\n    if (estado == ENTREGA &&", "        case ENTREGA:\n", "        case VOLTA: anda(5, 5); break;\n        case ENTREGA:\n"},
        {"reflexos", "    reflexos[estado]();", "    remember(0, reflexos[estado]());"},
        {"papeis", "papeis[0]()", "papeis[my_id() % 3]()"},
        {"alarme", "// TODO: escreva no mural. Em 0, quando foi:\n    // turn() + 1, porque 0 quer dizer nunca.\n    // Em 1 e 2, onde foi: x e y.", "share(0, turn() + 1); share(1, x); share(2, y);"},
        {"planos", "// TODO: quando vale a pena parar de colher?", "if (enemy_x() >= 0) { return DEFENDE; }"},
        {"forte", "// TODO: reparar / repair", "repair(EAST);", "// TODO: reforçar / reinforce", "reinforce(EAST);"},
        {"vigia", "// TODO: desarmar / disarm", "disarm(EAST);", "// TODO: pôr cola / set glue", "set_trap(EAST, GLUE);"},
        {"folego", "// TODO: sem fôlego / out of breath", "if (breath() == 0 && my_cargo()) { drop(WEST); return; }"},
        {"remessa", "// TODO: recrutar / recruit", "recruit(WORKER);", "// TODO: entregar / deliver", "drop(WEST);"},
        {"achados", "    return 1;\n}\n\nint dx", "    if (item == BAG) { return 3; }\n    if (item == LAMP) { return 2; }\n    return 0;\n}\n\nint dx"},
        {"rodadas", "anda(nearest_x(NEST), nearest_y(NEST));", "anda(nest_x(), nest_y());",
         "anda(x, y);", "anda(recall(0), recall(1));"},
    };
    int lessons = 0;
    for (int i = 0; i < field_count(); i++) {
        lessons += field_at(i)->lesson;
        CHECK(play(i, *field_at(i)->starter) != OUTCOME_WON);
        check_signs(i, false);
    }
    CHECK(lessons == (int)(sizeof answers / sizeof answers[0]));
    for (size_t i = 0; i < sizeof answers / sizeof answers[0]; i++) {
        int field = field_find(answers[i][0]);
        char *source = field >= 0 ? finished(*field_at(field)->starter, answers[i][1], answers[i][2]) : NULL;
        if (source != NULL && answers[i][3] != NULL) {
            char *half = source;
            source = finished(half, answers[i][3], answers[i][4]);
            free(half);
        }
        CHECK(source != NULL);
        Outcome end = source != NULL ? play(field, source) : OUTCOME_RUNNING;
        if (end != OUTCOME_WON) {
            fprintf(stderr, "  field %s: outcome %d, %d of %d at turn %d\n", answers[i][0], (int)end,
                    arena_progress(&match.arena), match.arena.goal, match.arena.turn);
        } else {
            printf("  field %-8s %2d turns of %d, %d bites taken\n", answers[i][0], match.arena.turn,
                   match.arena.max_turns, match.arena.units[0].damage_taken);
        }
        if (end == OUTCOME_WON && arena_colony_rules(&match.arena)) {
            static Arena replay;
            match_state_at(&match, match.arena.turn, &replay);
            CHECK(arena_hash(&replay) == arena_hash(&match.arena));
            CHECK(replay.outcome == OUTCOME_WON && arena_progress(&replay) == replay.goal);
        }
        CHECK(end == OUTCOME_WON);
        check_signs(field, true);
        free(source);
    }
}

static void test_drills(void)
{
    static Arena a;
    CHECK(arena_load(&a, field_at(field_find("forte"))->scenario, 7));
    CHECK(arena_check(&a, 0, &(Intent){ACT_REINFORCE, DIR_EAST, 1, 0}) == REFUSE_NOT_YOURS);
    CHECK(arena_load(&a, field_at(field_find("vigia"))->scenario, 7));
    CHECK(arena_check(&a, 0, &(Intent){ACT_SET_TRAP, DIR_EAST, 1, TRAP_GLUE}) == REFUSE_OCCUPIED);
    CHECK(arena_check(&a, 0, &(Intent){ACT_DISARM, DIR_EAST, 1, 0}) == REFUSE_NONE);
    CHECK(arena_load(&a, field_at(field_find("folego"))->scenario, 7));
    CHECK(a.units[0].breath == 1 && a.max_turns == 6);
    CHECK(play(field_find("folego"),
        "void on_turn_started(void) { if (my_cargo()==cargo_max() || (my_cargo() && !breath()))"
        " drop(WEST); else gather(EAST); }") == OUTCOME_WON);
    CHECK(match.arena.turn == 6 && match.arena.units[0].invalid == 0);
    char won[256];
    arena_event_text(&match.arena, &(ArenaEvent){.kind = EV_OUTCOME, .value = OUTCOME_WON}, won, sizeof won);
    CHECK(strcmp(won, tr(S_EV_DRILL)) == 0);
    CHECK(play(field_find("folego"),
        "void on_turn_started(void) { if (!breath()) stay(); else if (my_cargo()==3)"
        " drop(WEST); else gather(EAST); }") == OUTCOME_LOST_TIME);
    CHECK(arena_load(&a, field_at(field_find("remessa"))->scenario, 7));
    CHECK(arena_round_left(&a) == a.max_turns);
    CHECK(play(field_find("remessa"),
        "void on_colony_turn(void) { if (stored() >= 6) recruit(WORKER); }"
        "void on_turn_started(void) { if (my_cargo()) drop(WEST); else gather(EAST); }") == OUTCOME_WON);
}

static bool drawable(const char *s)
{
    uint32_t cp;
    for (size_t used; (used = utf8_decode(s, &cp)) > 0; s += used) {
        if (!font_has_glyph(cp)) {
            return false;
        }
    }
    return true;
}

/* The first codes fit the editor, with comments on lines of their own,
 * and none is a version already replaced. */
static bool easy_to_read(const char *code)
{
    bool ok = !starter_outdated(code) && strstr(code, "/*") == NULL;
    for (; *code != 0; code += strcspn(code, "\n"), code += *code == '\n') {
        char line[256];
        snprintf(line, sizeof line, "%.*s", (int)strcspn(code, "\n"), code);
        const char *slashes = strstr(line, "//");
        if (utf8_length(line) > 52 || (slashes != NULL && (size_t)(slashes - line) != strspn(line, " "))) {
            fprintf(stderr, "  hard to read: %s\n", line);
            ok = false;
        }
    }
    return ok;
}

static void test_starters(void)
{
    for (int i = 0; i < mission_count(); i++) {
        CHECK(easy_to_read(mission_at(i)->starter));
    }
    for (int i = 0; i < field_count(); i++) {
        CHECK(easy_to_read(*field_at(i)->starter));
    }
    CHECK(starter_outdated("void troca(int *a, int *b) {\n    /* Isto troca os endereços, não os valores. */\n"
                           "    int *t = a;\n    a = b;\n    b = t;\n}\n\n"));
    CHECK(!starter_outdated(""));
}

static bool ascii(const char *s)
{
    for (; *s != 0; s++) {
        if ((unsigned char)*s >= 0x80) {
            return false;
        }
    }
    return true;
}

/* The next line that is not only a comment; its length goes to len. */
static const char *code_line(const char *s, size_t *len)
{
    while (*s != 0) {
        *len = strcspn(s, "\n");
        const size_t gap = strspn(s, " ");
        if (strncmp(s + gap, "//", 2) != 0) {
            return s;
        }
        s += *len + (s[*len] == '\n');
    }
    *len = 0;
    return s;
}

/* Equal, but for the lines that are only comments. */
static bool same_code(const char *a, const char *b)
{
    for (;;) {
        size_t n;
        size_t m;
        a = code_line(a, &n);
        b = code_line(b, &m);
        if (n != m || memcmp(a, b, n) != 0) {
            return false;
        }
        a += n;
        b += m;
        if (*a == 0 || *b == 0) {
            return *a == *b;
        }
        a++;
        b++;
    }
}

/* Every comment says it in both languages: "TODO: reparar / repair". */
static bool side_by_side(const char *code)
{
    for (const char *p = code; (p = strstr(p, "//")) != NULL; p += 2) {
        const char *slash = strstr(p, " / ");
        if (slash == NULL || slash > p + strcspn(p, "\n")) {
            return false;
        }
    }
    return true;
}

/* A player in English reads no code with comments in Portuguese. */
static void test_english(void)
{
    for (int i = 0; i < field_count(); i++) {
        const ArenaField *f = field_at(i);
        const bool ok = f->starter_en == NULL ? side_by_side(*f->starter)
            : ascii(*f->starter_en) && easy_to_read(*f->starter_en) && strcmp(*f->starter, *f->starter_en) != 0;
        if (!ok) {
            fprintf(stderr, "  field %s has no first code in English\n", f->scenario->id);
        }
        CHECK(ok);
    }
    /* these keep the names the hints use: only the comments change */
    for (int i = field_find("desvio"); i <= field_find("rodadas"); i++) {
        const ArenaField *f = field_at(i);
        CHECK(f->starter_en == NULL || same_code(*f->starter, *f->starter_en));
    }

    static Worktree pt;
    static Worktree en;
    for (int i = 0; i < rival_count(); i++) {
        wt_init(&pt);
        wt_init(&en);
        rival_project(i, &pt);
        CHECK(rival_notes(i, &pt));
        i18n_set_lang(LANG_EN);
        battle_starter_project(&en);
        CHECK(ascii(wt_read(&en, "lib.h")) && ascii(wt_read(&en, "lib.c")) && ascii(wt_read(&en, "bot.c")));
        rival_project(i, &en);
        CHECK(rival_notes(i, &en));
        i18n_set_lang(LANG_PT);
        CHECK(pt.count + 1 == en.count); /* bot.c */
        for (int k = 0; k < pt.count; k++) {
            const char *mine = wt_read(&pt, pt.nodes[k].path);
            const char *theirs = wt_read(&en, pt.nodes[k].path);
            if (mine == NULL) {
                continue; /* a folder */
            }
            CHECK(theirs != NULL && strlen(mine) + 1 < WT_FILE_MAX && strlen(theirs) + 1 < WT_FILE_MAX);
            CHECK(strpbrk(mine, "\1\2\3") == NULL);
            const bool header = strcmp(pt.nodes[k].path, "lib.h") == 0; /* has a text of its own */
            CHECK(header || ascii(theirs));
        }
        wt_free(&pt);
        wt_free(&en);
    }

    for (int i = 0; i < MEMORIES_EXERCISES; i++) {
        const Mission *m = &memories_at(i)->mission;
        for (int k = 0; k < m->file_count; k++) {
            static char code[8192];
            i18n_set_lang(LANG_EN);
            CodeText t = code_text(code, sizeof code);
            code_put(&t, m->files[k].text);
            i18n_set_lang(LANG_PT);
            CHECK(ascii(code) && strlen(code) > 0);
        }
    }
}

static void test_order(void)
{
    CHECK(trail_count() == mission_count() + field_count());
    CHECK(field_count() < BRAIN_FIELDS);
    int act = 1;
    int next[2] = {0, 0};
    for (int i = 0; i < trail_count(); i++) {
        Stage s = trail_at(i);
        CHECK(s.index == next[s.kind]++);  /* every one once, in its own order */
        CHECK(s.act == act || s.act == act + 1);
        act = s.act;
        CHECK(s.kind == STAGE_FIELD || mission_at(s.index)->act == s.act);
        CHECK(trail_of(s.kind, s.index) == i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(s.idea[lang]) && utf8_length(s.idea[lang]) <= 21);
            CHECK(drawable(s.title[lang]) && utf8_length(s.title[lang]) <= 24);
        }
    }
    static Brain b;
    memset(&b, 0, sizeof b);
    CHECK(trail_first_open(&b) == 0 && trail_done_count(&b) == 0);
    b.missions[0].passes = b.missions[1].passes = 1;
    CHECK(trail_at(trail_first_open(&b)).kind == STAGE_FIELD);
    brain_record_win(&b, 0, 9);
    brain_record_win(&b, 0, 6);
    brain_record_win(&b, 0, 8);
    CHECK(b.fields[0].wins == 3 && b.fields[0].best_turns == 6);
    CHECK(trail_first_open(&b) == 3 && trail_done_count(&b) == 3);
    b.field = 2;
    CHECK(brain_save("ratos_test_trail.dat", &b));
    static Brain back;
    CHECK(brain_load("ratos_test_trail.dat", &back));
    CHECK(back.field == 2 && back.fields[0].wins == 3 && back.fields[0].best_turns == 6);
    remove("ratos_test_trail.dat");
}

static void test_by_hand(void)
{
    static BotProgram bot;
    memset(&match, 0, sizeof match);
    match_restart(&match, &(MatchStart){.scenario = field_at(0)->scenario, .seed = 1}, 0);
    unsigned t = match_play_by_hand(&match, 0, (Intent){ACT_MOVE, DIR_WEST, 0, 0});
    CHECK((t & STOP_REFUSED) != 0 && match.arena.units[0].x == 2);
    for (int i = 0; i < 5; i++) {
        match_play_by_hand(&match, 0, (Intent){ACT_MOVE, DIR_EAST, 0, 0});
    }
    CHECK(match.arena.outcome == OUTCOME_WON && match.by_hand && match.from_x[0] == 6);
    match_restart(&match, &(MatchStart){.scenario = field_at(0)->scenario, .seed = 1}, 0);
    CHECK(!match.by_hand);

    /* the lines that ran: the call, but not the branch not taken */
    Worktree wt;
    wt_init(&wt);
    wt_write(&wt, "bot.c", "void on_turn_started(void) {\n  if (my_x() > 90) {\n    move(WEST);\n  }\n  move(EAST);\n}\n");
    bot_init(&bot);
    CHECK(bot_build(&bot, &wt));
    match_play_turn(&match, &(Programs){.colony = &bot});
    int file = -1;
    CHECK(bot_source(&bot, "bot.c", &file) != NULL && file == 0);
    CHECK(bot_source(&bot, "nada.c", &file) == NULL);
    const VmCoverage *c = &match.reports[0].lines;
    CHECK(vm_line_ran(c, 0, 2) && !vm_line_ran(c, 0, 3) && vm_line_ran(c, 0, 5));
    CHECK(!vm_line_ran(c, 99, 2) && !vm_line_ran(c, 0, 100000));
    CHECK(match.reports[0].seen[0] == 0);

    /* how many times a loop went around, and what the rat knew when it acted */
    wt_write(&wt, "bot.c",
             "void anda(int d) {\n  move(d);\n}\n"
             "void on_turn_started(void) {\n  int sem_valor;\n  int v[2];\n  int dist = 0;\n"
             "  while (dist < 5) {\n    dist++;\n    if (dist == 3) { break; }\n  }\n"
             "  do { v[0] = 1; } while (0);\n  for (int i = 0; i < 0; i++) { }\n"
             "  int d = EAST;\n  anda(d);\n}\n");
    CHECK(bot_build(&bot, &wt));
    match_play_turn(&match, &(Programs){.colony = &bot});
    CHECK(vm_line_turns(c, 0, 8) == 3 && vm_line_turns(c, 0, 12) == 1);
    CHECK(vm_line_turns(c, 0, 13) == 0 && vm_line_turns(c, 0, 9) == 0 && vm_line_turns(c, 99, 1) == 0);
    char want[40];
    snprintf(want, sizeof want, "d=%d  dist=3  sem_valor=0", DIR_EAST);
    if (strcmp(match.reports[0].seen, want) != 0) {
        fprintf(stderr, "  seen \"%s\", wanted \"%s\"\n", match.reports[0].seen, want);
        CHECK(false);
    }
    bot_free(&bot);
    wt_free(&wt);
}

void test_trail(void)
{
    test_drills();
    test_lessons();
    test_starters();
    test_english();
    test_order();
    test_by_hand();
}
