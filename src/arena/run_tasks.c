#include "arena/run_code.h"

#include <stdio.h>
#include <string.h>

#include "arena/run_text.h"
#include "core/i18n.h"

/* The file of a round's task. A player gets the rule in words and, where
 * the level gives a hand, a frame that does nothing until the rule is
 * written in C. A rival gets it written. */

enum { COLUMN = 50 };

/* Words broken into comment lines. Columns are counted, not bytes. */
static void put_comment(CodeText *t, const char *text)
{
    int column = 0;
    while (*text != 0) {
        const size_t n = strcspn(text, " ");
        int wide = 0;
        for (size_t i = 0; i < n; i++) {
            wide += ((unsigned char)text[i] & 0xC0) != 0x80;
        }
        if (column == 0 || column + 1 + wide > COLUMN) {
            code_put(t, column == 0 ? "// " : "\n// ");
            column = 3 + wide;
        } else {
            code_put(t, " ");
            column += 1 + wide;
        }
        char word[64];
        snprintf(word, sizeof word, "%.*s", (int)n, text);
        code_put(t, word);
        text += n + (text[n] == ' ');
    }
    code_put(t, "\n");
}

/* --- the rule in C --------------------------------------------------------------- */

static const char *want_code(Want w)
{
    static const char *const code[WANT_COUNT] = {"1", "v % 2 == 0", "v % 2 != 0", "v % 3 == 0", "v > 50", "v / 10 > v % 10"};
    return code[w];
}

static const char *first_code(First f)
{
    static const char *const code[FIRST_COUNT] = {"0", "v", "-v", "v % 10", "v / 10 + v % 10"};
    return code[f];
}

static const char next_mark[] =
    TWO("// A marca que vem agora, ou -1.\n",
        "// The mark that comes now, or -1.\n")
    "int next_mark(void) {\n"
    "    int best = -1;\n"
    "    for (int i = 0; i < marks(); i++) {\n"
    "        int v = mark_value(i);\n"
    "        if (mark_done(i)) { continue; }\n"
    "        if (!counts(v)) { continue; }\n"
    "        if (best < 0\n"
    "            || rank(v) < rank(mark_value(best))) {\n"
    "            best = i;\n"
    "        }\n"
    "    }\n"
    "    return best;\n"
    "}\n"
    "\n"
    "void on_task(void) {\n"
    TWO("    // Um rato só: o primeiro que reservar a vaga 0.\n",
        "    // One rat only: the first to book place 0.\n")
    "    if (!claim(0)) { return; }\n"
    "    int i = next_mark();\n"
    "    if (i < 0) { return; }\n";

static void marks_code(CodeText *t, const Task *k, bool whole)
{
    char line[160];
    if (whole) {
        snprintf(line, sizeof line, "int counts(int v) { return %s; }\nint rank(int v) { return %s; }\n\n", want_code(k->want), first_code(k->first));
        code_put(t, line);
    } else {
        code_put(t, TWO("// 1 se a marca com o número v entra na regra.\n",
            "// 1 if the mark with number v is in the rule.\n")
               "int counts(int v) {\n"
               TWO("    // TODO: com 0, rato nenhum sai do lugar.\n",
                   "    // TODO: with 0, no rat leaves its place.\n")
               "    return 0;\n"
               "}\n"
               "\n"
               TWO("// Quem tem o menor rank vem primeiro.\n",
                   "// Whoever has the lowest rank comes first.\n")
               "int rank(int v) {\n");
        code_put(t, k->first == FIRST_ANY ? "    return 0; " TWO("// tanto faz a ordem", "// any order will do") "\n}\n\n"
                                : TWO("    // TODO: e a ordem?\n", "    // TODO: and the order?\n") "    return 0;\n}\n\n");
    }
    code_put(t, next_mark);
    code_put(t, "    if (!on_mark(i)) {\n"
           "        walk_to(mark_x(i), mark_y(i));\n");
    if (k->every > 0 && whole) {
        snprintf(line, sizeof line, "    } else if (turn() %% %d != %d) {\n        stay();\n", k->every, k->rest);
        code_put(t, line);
    } else if (k->every > 0) {
        code_put(t, "    } else if (turn() < 0) { " TWO("// TODO: é cedo?\n", "// TODO: too early?\n")
               "        stay();\n");
    }
    code_put(t, "    } else {\n"
           "        press();\n"
           "    }\n"
           "}\n");
}

static void vault_code(CodeText *t, bool whole)
{
    code_put(t, "void on_task(void) {\n"
           TWO("    // Cada rato reserva uma marca e vai até ela.\n",
               "    // Each rat books a mark and goes to it.\n")
           "    for (int i = 0; i < marks(); i++) {\n"
           "        if (!claim(i)) { continue; }\n"
           "        if (!on_mark(i)) {\n"
           "            walk_to(mark_x(i), mark_y(i));\n"
           "            return;\n"
           "        }\n");
    code_put(t, whole ? "        int ready = 1;\n"
                   "        for (int k = 0; k < marks(); k++) {\n"
                   "            if (!mark_taken(k)) { ready = 0; }\n"
                   "        }\n"
                 : TWO("        // TODO: mark_taken(k) diz se há um rato nosso\n"
            "        // na marca k. Estão todas ocupadas?\n",
            "        // TODO: mark_taken(k) tells if a rat of ours\n"
            "        // is on mark k. Are they all taken?\n")
                   "        int ready = 0;\n");
    code_put(t, "        if (ready) { press(); }\n"
           "        if (!ready) { stay(); }\n"
           "        return;\n"
           "    }\n"
           "}\n");
}

static void pair_code(CodeText *t, const Task *k, bool whole)
{
    char line[96];
    if (whole) {
        snprintf(line, sizeof line, "int fits(int a, int b) { return a + b == %d; }\n\n", k->goods);
        code_put(t, line);
    } else {
        code_put(t, TWO("// 1 se os números a e b formam a dupla.\n",
                        "// 1 if the numbers a and b make the pair.\n")
                    "int fits(int a, int b) {\n"
                    TWO("    // TODO: com 0, nenhuma dupla serve.\n",
                        "    // TODO: with 0, no pair will do.\n")
                    "    return 0;\n"
                    "}\n"
                    "\n");
    }
    code_put(t, "void on_task(void) {\n"
           TWO("    // Todas as duplas: i e, depois dela, k.\n",
               "    // Every pair: i and, after it, k.\n")
           "    int one = -1;\n"
           "    int two = -1;\n"
           "    for (int i = 0; i < marks(); i++) {\n"
           "        for (int k = i + 1; k < marks(); k++) {\n"
           "            if (fits(mark_value(i), mark_value(k))) {\n"
           "                one = i;\n"
           "                two = k;\n"
           "            }\n"
           "        }\n"
           "    }\n"
           "    if (one < 0) { return; }\n"
           "    int mine = -1;\n"
           "    if (claim(0)) {\n"
           "        mine = one;\n"
           "    } else if (claim(1)) {\n"
           "        mine = two;\n"
           "    }\n"
           "    if (mine < 0) { return; }\n"
           "    if (!on_mark(mine)) {\n"
           "        walk_to(mark_x(mine), mark_y(mine));\n"
           "    } else if (mark_taken(one) && mark_taken(two)) {\n"
           "        press();\n"
           "    } else {\n"
           "        stay();\n"
           "    }\n"
           "}\n");
}

static void watch_code(CodeText *t, bool whole)
{
    code_put(t, "void on_task(void) {\n"
           "    if (!task_open()) { return; }\n"
           TWO("    // Cada rato reserva uma marca e vai até ela.\n",
               "    // Each rat books a mark and goes to it.\n")
           "    for (int i = 0; i < marks(); i++) {\n"
           "        if (!claim(i)) { continue; }\n"
           "        if (!on_mark(i)) {\n"
           "            walk_to(mark_x(i), mark_y(i));\n"
           "            return;\n"
           "        }\n");
    code_put(t, whole ? "        int foe = enemy_beside();\n"
                        "        if (foe >= 0) { attack(foe); }\n"
                        "        if (foe < 0) { stay(); }\n"
                      : TWO("        // TODO: chegou. Quem não faz nada aqui segue\n"
                            "        // para on_turn_started, que o leva embora.\n",
                            "        // TODO: it is there. Whoever does nothing here\n"
                            "        // goes on to on_turn_started, which takes it away.\n"));
    code_put(t, "        return;\n"
           "    }\n"
           "}\n");
}

static void supply_code(CodeText *t, const Task *k, bool whole)
{
    const bool wood = k->goods == MAT_WOOD;
    char line[200];
    snprintf(line, sizeof line, "    int goods = %s;\n    int from = %s;\n", !whole ? "BYTES" : wood ? "WOOD" : "BYTES", !whole ? "CRUMBS" : wood ? "GROVE" : "CRUMBS");
    code_put(t, "void on_task(void) {\n"
           TWO("    // Dois ratos bastam, um para cada vaga.\n",
               "    // Two rats are enough, one for each place.\n")
           "    if (!claim(0) && !claim(1)) { return; }\n");
    code_put(t, whole ? "" : TWO("    // TODO: qual material, e de onde ele vem?\n",
            "    // TODO: which material, and where from?\n"));
    code_put(t, line);
    code_put(t, "    int i = 0;\n"
           "    while (i < marks()\n"
    "           && mark_done(i) >= mark_value(i)) {\n"
           "        i++;\n"
           "    }\n"
           "    if (i == marks()) { return; }\n"
           "    if (my_cargo() > 0 && my_load() != goods) {\n"
           "        return; " TWO("// on_turn_started entrega o resto\n", "// on_turn_started delivers the rest\n")
           "    }\n");
    code_put(t, whole ? "    if (my_cargo() == cargo_max()) {\n"
                 : TWO("    // TODO: cheio, vai até a marca i e solta lá com\n"
            "    // press(). Por enquanto, nunca vai.\n",
            "    // TODO: when full, go to mark i and leave it there\n"
            "    // with press(). For now, it never goes.\n")
                   "    if (my_cargo() > cargo_max()) {\n");
    code_put(t, "        if (on_mark(i)) {\n"
    "            press();\n"
    "        } else {\n"
           "            walk_to(mark_x(i), mark_y(i));\n"
    "        }\n"
           "        return;\n"
           "    }\n"
           "    int d = find_beside(from);\n"
           "    if (d >= 0) {\n"
           "        gather(d);\n"
           "    } else if (nearest_x(from) >= 0) {\n"
           "        walk_to(nearest_x(from), nearest_y(from));\n"
           "    }\n"
           "}\n");
}

static void rain_code(CodeText *t, const Task *k, Side side, bool whole)
{
    char line[400];
    if (whole) {
        const bool turned = side == SIDE_RIVAL;
        snprintf(line, sizeof line,
                 "int falls(int x, int y) {\n"
                 "    if (turn() < %d || turn() > %d) { return 0; }\n"
                 "%s"
                 "    return (%d * x + %d * y + turn()) %% %d == %d;\n"
                 "}\n"
                 "\n",
                 k->begins, k->ends, turned ? "    x = map_width() - 1 - x;\n    y = map_height() - 1 - y;\n" : "", k->across, k->down, k->every, k->rest);
        code_put(t, line);
        snprintf(line, sizeof line, "void on_task(void) {\n    if (turn() < %d || turn() > %d) { return; }\n", k->begins, k->ends);
        code_put(t, line);
    } else {
        code_put(t, TWO("// 1 se vai cair uma telha em (x, y) neste turno.\n",
            "// 1 if a tile falls on (x, y) in this turn.\n")
               "int falls(int x, int y) {\n"
               TWO("    // TODO: escreva a conta, e só entre os turnos\n"
                   "    // da regra.\n",
                   "    // TODO: write the sum, and only between the\n"
                   "    // turns of the rule.\n")
               "    return 0;\n"
               "}\n"
               "\n");
        snprintf(line, sizeof line, "void on_task(void) {\n    if (turn() < %d || turn() > %d) { return; }\n", k->begins, k->ends);
        code_put(t, line);
    }
    code_put(t, "    if (!falls(my_x(), my_y())) {\n"
           "        stay();\n"
           "        return;\n"
           "    }\n"
           "    for (int k = 0; k < 4; k++) {\n"
           "        int d = (k + my_id()) % 4;\n"
           "        if (can_step(d)\n"
           "            && !falls(my_x() + dx(d),\n"
    "                      my_y() + dy(d))) {\n"
           "            move(d);\n"
           "            return;\n"
           "        }\n"
           "    }\n"
           "}\n");
}

void task_code(const Arena *a, Side side, CodeHelp help, char *out, size_t size)
{
    const Task *k = &a->task;
    CodeText t = code_text(out, size);
    char rule[400];
    char line[500];
    task_rule(a, rule, sizeof rule);
    snprintf(line, sizeof line, tr(S_TK_HEAD), a->round + 1, task_name(k->kind));
    put_comment(&t, line);
    put_comment(&t, rule);
    if (help == CODE_WORDS) {
        put_comment(&t, task_words(k->kind));
    }
    code_put(&t, "#include \"lib.h\"\n\n");
    if (help >= CODE_WORDS) {
        code_put(&t, "void on_task(void) {\n    // TODO\n}\n");
        return;
    }
    const bool whole = help == CODE_WHOLE;
    switch (k->kind) {
    case TASK_VAULT: vault_code(&t, whole); break;
    case TASK_SUPPLY: supply_code(&t, k, whole); break;
    case TASK_PAIR: pair_code(&t, k, whole); break;
    case TASK_WATCH: watch_code(&t, whole); break;
    case TASK_MODULE: proof_code(&t, a, side, whole); break;
    case TASK_RAIN: rain_code(&t, k, side, whole); break;
    default: marks_code(&t, k, whole); break;
    }
}
