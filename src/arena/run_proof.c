#include "arena/run_code.h"

#include <stdio.h>
#include <string.h>

#include "arena/run_text.h"
#include "core/i18n.h"

/* The file of the task that asks for the module taken last. What to do
 * depends on the module, but not when: that is the rule, and it goes both
 * here and in the module's own file, which runs every turn too. */

typedef struct {
    const char *counts;  /* a comment: what is a use of it */
    const char *kind;    /* the work to put up, or NULL if body tells */
    const char *helpers;
    const char *body;    /* of on_task */
} Proof;

static const char work_body[] =
    "    if (my_cargo() > 0 || !claim(0)) { return; }\n"
    TWO("    // Ninguém gasta os bytes. A vaga 8 é a de put_up.\n",
        "    // Nobody spends the bytes. Place 8 is that of put_up.\n")
    "    share(249, turn());\n"
    "    int x = shared(250);\n"
    "    int y = shared(251);\n"
    "    int going = building_at(x, y) == PROOF\n"
    "             && work_left(x, y) > 0;\n"
    "    if (!claim(8)) { return; }\n"
    "    if (!going && !affordable(PROOF)) { return; }\n"
    "    if (right_turn()) {\n"
    "        put_up(PROOF, count(PROOF) + 1);\n"
    "        return;\n"
    "    }\n"
    TWO("    // Fora do turno, só espera, ao lado da obra ou de\n"
        "    // um lugar para ela.\n",
        "    // Out of turn, it only waits, beside the work or a\n"
        "    // place for it.\n")
    "    int ready = going ? beside(x, y) >= 0 : site_beside();\n"
    "    if (ready) {\n"
    "        stay();\n"
    "    } else if (going) {\n"
    "        walk_to(x, y);\n"
    "    } else if (distance(nest_x(), nest_y()) > 5) {\n"
    "        walk_to(nest_x(), nest_y());\n"
    "    } else {\n"
    "        walk_to(map_width() / 2, map_height() / 2);\n"
    "    }\n";

static const char work_helpers[] =
    TWO("// Cabe uma obra ao lado deste rato? As mesmas contas\n"
        "// de put_up, em obras.c.\n",
        "// Does a work fit beside this rat? The same sums as in\n"
        "// put_up, in obras.c.\n")
    "int free_site(int x, int y);\n"
    "\n"
    "int site_beside(void) {\n"
    "    for (int d = 0; d < 4; d++) {\n"
    "        int x = my_x() + dx(d);\n"
    "        int y = my_y() + dy(d);\n"
    "        int a = x - nest_x();\n"
    "        int b = y - nest_y();\n"
    "        if (a * a + b * b > 2 && can_step(d)\n"
    "            && free_site(x, y)) { return 1; }\n"
    "    }\n"
    "    return 0;\n"
    "}\n"
    "\n";

static const char spell_helpers[] =
    TWO("// Uma célula com chão nela e nas duas à direita dela,\n"
        "// perto do ninho: x + 1000 * y, ou -1.\n",
        "// A cell with floor on it and on the two to its right,\n"
        "// near the nest: x + 1000 * y, or -1.\n")
    "int row_of_three(void) {\n"
    "    for (int i = 0; i < 49; i++) {\n"
    "        int x = nest_x() - 4 + i % 7;\n"
    "        int y = nest_y() - 3 + i / 7;\n"
    "        if (x >= 0 && y >= 0 && look(x, y) == FLOOR\n"
    "            && look(x + 1, y) == FLOOR\n"
    "            && look(x + 2, y) == FLOOR) {\n"
    "            return x + 1000 * y;\n"
    "        }\n"
    "    }\n"
    "    return -1;\n"
    "}\n"
    "\n";

static const char spell_body[] =
    TWO("    // Três ratos em linha fazem o desenho de FLOW.\n",
        "    // Three rats in a line make the pattern of FLOW.\n")
    "    int at = row_of_three();\n"
    "    for (int i = 0; at >= 0 && i < 3; i++) {\n"
    "        if (!claim(i)) { continue; }\n"
    "        int x = at % 1000 + i;\n"
    "        int y = at / 1000;\n"
    "        if (right_turn() && formed(FLOW)\n"
    "            && charge() >= spell_price(FLOW)) {\n"
    "            cast(FLOW);\n"
    "        }\n"
    "        if (my_x() == x && my_y() == y) {\n"
    "            stay();\n"
    "        } else {\n"
    "            walk_to(x, y);\n"
    "        }\n"
    "        return;\n"
    "    }\n";

static const char monument_body[] =
    TWO("    // Dois ratos trazem madeira e esperam a hora.\n",
        "    // Two rats bring wood and wait for the time.\n")
    "    if (my_cargo() > 0 && my_load() == BYTES) { return; }\n"
    "    if (!claim(0) && !claim(1)) { return; }\n"
    "    int home = beside(nest_x(), nest_y());\n"
    "    int tree = find_beside(GROVE);\n"
    "    if (my_cargo() > 0 && home >= 0) {\n"
    "        if (right_turn()) { drop(home); }\n"
    "        if (!right_turn()) { stay(); }\n"
    "    } else if (my_cargo() > 0) {\n"
    "        walk_to(nest_x(), nest_y());\n"
    "    } else if (tree >= 0) {\n"
    "        gather(tree);\n"
    "    } else if (nearest_x(GROVE) >= 0) {\n"
    "        walk_to(nearest_x(GROVE), nearest_y(GROVE));\n"
    "    }\n";

static const char school_body[] =
    TWO("    // Um operário espera ao lado do ninho e, na hora,\n"
        "    // aprende outro ofício. Depois é a vez de outro.\n",
        "    // A worker waits beside the nest and, when it is\n"
        "    // time, learns another trade. Then comes the next.\n")
    "    if (my_kind() != WORKER || my_cargo() > 0) { return; }\n"
    "    if (!claim(0)) { return; }\n"
    "    share(249, turn());\n"
    "    int home = beside(nest_x(), nest_y());\n"
    "    if (home < 0) {\n"
    "        walk_to(nest_x(), nest_y());\n"
    "    } else if (right_turn()\n"
    "               && stored() >= train_price(SCOUT)) {\n"
    "        train(home, SCOUT);\n"
    "    } else {\n"
    "        stay();\n"
    "    }\n";

static const Proof proofs[MOD_COUNT] = {
    [MOD_NONE] = {TWO("// Sem módulo nenhum, conta qualquer obra: build().\n",
                      "// With no module at all, any work counts: build().\n"), "FARM", work_helpers, work_body},
    [MOD_SPELLS] = {TWO("// Conta lançar um feitiço: cast().\n",
                        "// Casting a spell counts: cast().\n"), NULL, spell_helpers, spell_body},
    [MOD_MONUMENT] = {TWO("// Conta trabalhar no monumento, e também entregar\n"
                          "// madeira, pedra ou sucata no ninho.\n",
                          "// Working on the monument counts, and so does taking\n"
                          "// wood, stone or scrap to the nest.\n"), NULL, "", monument_body},
    [MOD_WALLS] = {TWO("// Conta trabalhar em TOWER ou FENCE: build().\n",
                       "// Working on a TOWER or a FENCE counts: build().\n"), "TOWER", work_helpers, work_body},
    [MOD_BARRACKS] = {TWO("// Conta trabalhar no quartel e recrutar SOLDIER ou\n"
                          "// SLINGER.\n",
                          "// Working on the barracks counts, and so does\n"
                          "// recruiting a SOLDIER or a SLINGER.\n"), "BARRACKS", work_helpers, work_body},
    [MOD_WORKSHOP] = {TWO("// Conta trabalhar na oficina e pedir uma peça: craft().\n",
                          "// Working on the workshop counts, and so does craft().\n"), "WORKSHOP", work_helpers, work_body},
    [MOD_INNS] = {TWO("// Conta trabalhar em INN, KITCHEN ou CLINIC: build().\n",
                      "// Working on INN, KITCHEN or CLINIC counts: build().\n"), "INN", work_helpers, work_body},
    [MOD_LIBRARY] = {TWO("// Conta trabalhar em LAB ou ARCHIVE, e research().\n",
                         "// Working on LAB or ARCHIVE counts, and research().\n"), "LAB", work_helpers, work_body},
    [MOD_SCHOOL] = {TWO("// Conta train(), e recrutar quem tem ofício.\n",
                        "// train() counts, and recruiting whoever has a trade.\n"), NULL, "", school_body},
    [MOD_TUNNELS] = {TWO("// Conta cavar, dig(), trabalhar em PIPE e recrutar\n"
                         "// MINER.\n",
                         "// Digging counts, dig(), and so does working on a PIPE\n"
                         "// and recruiting a MINER.\n"), "PIPE", work_helpers, work_body},
    [MOD_ATLAS] = {TWO("// Conta trabalhar em RADAR: build().\n",
                       "// Working on a RADAR counts: build().\n"), "RADAR", work_helpers, work_body},
};

void proof_code(CodeText *t, const Arena *a, Side side, bool whole)
{
    const Module m = task_module(a, side);
    const Proof *p = &proofs[m];
    char line[200];
    if (m != MOD_NONE) {
        snprintf(line, sizeof line, i18n_lang() == LANG_EN ? "// The module: %s, in %s.\n" : "// O módulo: %s, em %s.\n", module_name(m), module_file(m));
        code_put(t, line);
    }
    code_put(t, p->counts);
    if (p->kind != NULL) {
        snprintf(line, sizeof line, "#define PROOF %s\n", p->kind);
        code_put(t, line);
    }
    code_put(t, "\n");
    if (whole) {
        snprintf(line, sizeof line, "int right_turn(void) { return turn() %% %d == %d; }\n\n", a->task.every, a->task.rest);
        code_put(t, line);
    } else {
        code_put(t, TWO("// 1 se este é um turno da regra.\n",
                        "// 1 if this is a turn of the rule.\n")
                    "int right_turn(void) {\n"
                    TWO("    // TODO: escreva a conta. E ponha a mesma pergunta\n"
                        "    // no começo do arquivo do módulo, que também roda:\n"
                        "    // if (task_open() && ...) { return; }\n",
                        "    // TODO: write the sum. And ask the same at the\n"
                        "    // start of the module's file, which runs too:\n"
                        "    // if (task_open() && ...) { return; }\n")
                    "    return 0;\n"
                    "}\n"
                    "\n");
    }
    code_put(t, p->helpers);
    code_put(t, "void on_task(void) {\n"
                "    if (!task_open()) { return; }\n");
    code_put(t, p->body);
    code_put(t, "}\n");
}

void module_code_for(const Arena *a, Side side, Module m, TaskPart part, char *out, size_t size)
{
    static char whole[WT_FILE_MAX];
    char gate[96] = "";
    module_code(m, CODE_WHOLE, whole, sizeof whole);
    if (a->task.kind == TASK_MODULE && m == task_module(a, side)) {
        if (part == PART_SOLVES) {
            snprintf(gate, sizeof gate, "    if (task_open() && turn() %% %d != %d) { return; }\n", a->task.every, a->task.rest);
        } else if (part == PART_SPARES) {
            snprintf(gate, sizeof gate, "    if (task_open()) { return; }\n");
        }
    }
    char open[64];
    snprintf(open, sizeof open, "void %s(void) {\n", bot_callback_name(bot_module_callback(m)));
    const char *body = strstr(whole, open);
    const size_t head = body != NULL ? (size_t)(body - whole) + strlen(open) : 0;
    snprintf(out, size, "%.*s%s%s", (int)head, whole, body != NULL ? gate : "", whole + head);
}
