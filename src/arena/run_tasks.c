#include "arena/run_code.h"

#include <stdio.h>
#include <string.h>

#include "core/i18n.h"

/* The file of a round's task. A player gets the rule in words and, where
 * the level gives a hand, a frame that does nothing until the rule is
 * written in C. A rival gets it written. */

enum { COLUMN = 50 };

typedef struct {
    char *out;
    size_t size, used;
} Text;

static void put(Text *t, const char *s)
{
    const size_t n = strlen(s);
    if (t->used + n < t->size) {
        memcpy(t->out + t->used, s, n + 1);
        t->used += n;
    }
}

/* Words broken into comment lines. Columns are counted, not bytes. */
static void put_comment(Text *t, const char *text)
{
    int column = 0;
    while (*text != 0) {
        const size_t n = strcspn(text, " ");
        int wide = 0;
        for (size_t i = 0; i < n; i++) {
            wide += ((unsigned char)text[i] & 0xC0) != 0x80;
        }
        if (column == 0 || column + 1 + wide > COLUMN) {
            put(t, column == 0 ? "// " : "\n// ");
            column = 3 + wide;
        } else {
            put(t, " ");
            column += 1 + wide;
        }
        char word[64];
        snprintf(word, sizeof word, "%.*s", (int)n, text);
        put(t, word);
        text += n + (text[n] == ' ');
    }
    put(t, "\n");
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
    "// A marca que vem agora, ou -1.\n"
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
    "    // Um rato só: o primeiro que reservar a vaga 0.\n"
    "    if (!claim(0)) { return; }\n"
    "    int i = next_mark();\n"
    "    if (i < 0) { return; }\n";

static void marks_code(Text *t, const Task *k, bool whole)
{
    char line[160];
    if (whole) {
        snprintf(line, sizeof line, "int counts(int v) { return %s; }\nint rank(int v) { return %s; }\n\n", want_code(k->want), first_code(k->first));
        put(t, line);
    } else {
        put(t, "// 1 se a marca com o número v entra na regra.\n"
               "int counts(int v) {\n"
               "    // TODO: com 0, rato nenhum sai do lugar.\n"
               "    return 0;\n"
               "}\n"
               "\n"
               "// Quem tem o menor rank vem primeiro.\n"
               "int rank(int v) {\n");
        put(t, k->first == FIRST_ANY ? "    return 0; // tanto faz a ordem\n}\n\n" : "    // TODO: e a ordem?\n    return 0;\n}\n\n");
    }
    put(t, next_mark);
    put(t, "    if (!on_mark(i)) {\n"
           "        walk_to(mark_x(i), mark_y(i));\n");
    if (k->every > 0 && whole) {
        snprintf(line, sizeof line, "    } else if (turn() %% %d != %d) {\n        stay();\n", k->every, k->rest);
        put(t, line);
    } else if (k->every > 0) {
        put(t, "    } else if (turn() < 0) { // TODO: é cedo?\n"
               "        stay();\n");
    }
    put(t, "    } else {\n"
           "        press();\n"
           "    }\n"
           "}\n");
}

static void vault_code(Text *t, bool whole)
{
    put(t, "void on_task(void) {\n"
           "    // Cada rato reserva uma marca e vai até ela.\n"
           "    for (int i = 0; i < marks(); i++) {\n"
           "        if (!claim(i)) { continue; }\n"
           "        if (!on_mark(i)) {\n"
           "            walk_to(mark_x(i), mark_y(i));\n"
           "            return;\n"
           "        }\n");
    put(t, whole ? "        int ready = 1;\n"
                   "        for (int k = 0; k < marks(); k++) {\n"
                   "            if (!mark_taken(k)) { ready = 0; }\n"
                   "        }\n"
                 : "        // TODO: mark_taken(k) diz se há um rato nosso\n"
                   "        // na marca k. Estão todas ocupadas?\n"
                   "        int ready = 0;\n");
    put(t, "        if (ready) { press(); }\n"
           "        if (!ready) { stay(); }\n"
           "        return;\n"
           "    }\n"
           "}\n");
}

static void supply_code(Text *t, const Task *k, bool whole)
{
    const bool wood = k->goods == MAT_WOOD;
    char line[200];
    snprintf(line, sizeof line, "    int goods = %s;\n    int from = %s;\n", !whole ? "BYTES" : wood ? "WOOD" : "BYTES", !whole ? "CRUMBS" : wood ? "GROVE" : "CRUMBS");
    put(t, "void on_task(void) {\n"
           "    // Dois ratos bastam, um para cada vaga.\n"
           "    if (!claim(0) && !claim(1)) { return; }\n");
    put(t, whole ? "" : "    // TODO: qual material, e de onde ele vem?\n");
    put(t, line);
    put(t, "    int i = 0;\n"
           "    while (i < marks()\n"
    "           && mark_done(i) >= mark_value(i)) {\n"
           "        i++;\n"
           "    }\n"
           "    if (i == marks()) { return; }\n"
           "    if (my_cargo() > 0 && my_load() != goods) {\n"
           "        return; // on_turn_started entrega o resto\n"
           "    }\n");
    put(t, whole ? "    if (my_cargo() == cargo_max()) {\n"
                 : "    // TODO: cheio, vai até a marca i e solta lá com\n"
                   "    // press(). Por enquanto, nunca vai.\n"
                   "    if (my_cargo() > cargo_max()) {\n");
    put(t, "        if (on_mark(i)) {\n"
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

static void rain_code(Text *t, const Task *k, Side side, bool whole)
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
        put(t, line);
        snprintf(line, sizeof line, "void on_task(void) {\n    if (turn() < %d || turn() > %d) { return; }\n", k->begins, k->ends);
        put(t, line);
    } else {
        put(t, "// 1 se vai cair uma telha em (x, y) neste turno.\n"
               "int falls(int x, int y) {\n"
               "    // TODO: escreva a conta, e só entre os turnos\n"
               "    // da regra.\n"
               "    return 0;\n"
               "}\n"
               "\n");
        snprintf(line, sizeof line, "void on_task(void) {\n    if (turn() < %d || turn() > %d) { return; }\n", k->begins, k->ends);
        put(t, line);
    }
    put(t, "    if (!falls(my_x(), my_y())) {\n"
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

static void words_for(Text *t, TaskKind k)
{
    put_comment(t, tr(k == TASK_RAIN ? S_TK_WORDS_RAIN : k == TASK_VAULT ? S_TK_WORDS_VAULT : S_TK_WORDS));
}

void task_code(const Arena *a, Side side, CodeHelp help, char *out, size_t size)
{
    const Task *k = &a->task;
    Text t = {out, size, 0};
    char rule[400];
    char line[500];
    out[0] = 0;
    task_rule(a, rule, sizeof rule);
    snprintf(line, sizeof line, tr(S_TK_HEAD), a->round + 1, task_name(k->kind));
    put_comment(&t, line);
    put_comment(&t, rule);
    if (help == CODE_WORDS) {
        words_for(&t, k->kind);
    }
    put(&t, "#include \"lib.h\"\n\n");
    if (help >= CODE_WORDS) {
        put(&t, "void on_task(void) {\n    // TODO\n}\n");
        return;
    }
    const bool whole = help == CODE_WHOLE;
    switch (k->kind) {
    case TASK_VAULT: vault_code(&t, whole); break;
    case TASK_SUPPLY: supply_code(&t, k, whole); break;
    case TASK_RAIN: rain_code(&t, k, side, whole); break;
    default: marks_code(&t, k, whole); break;
    }
}
