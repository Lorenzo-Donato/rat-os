#include "arena/run_code.h"

#include <stdio.h>
#include <string.h>

#include "core/code_text.h"

/* One file for each module: what it is for, in a comment, and a small
 * program that already does something with it. */

typedef struct {
    const char *head;       /* a comment: what to do with it */
    const char *helpers;    /* functions before the one the game calls, or "" */
    const char *body;       /* of on_<module>, indented */
} Part;

static const Part parts[MOD_COUNT] = {
    [MOD_SPELLS] = {
        TWO("// Feitiços saem de um desenho com ratos e custam\n"
            "// charge(). FLOW (três em linha) colhe em dobro;\n"
            "// RUSH (três na diagonal) morde mais; SHIELD (um L)\n"
            "// protege; FORK (um T) traz mais um rato.\n"
            "// TODO: junte o desenho de propósito com claim(i).\n",
            "// Spells come out of a pattern of rats and cost\n"
            "// charge(). FLOW (three in a line) gathers double;\n"
            "// RUSH (three diagonally) bites harder; SHIELD (an L)\n"
            "// protects; FORK (a T) brings one more rat.\n"
            "// TODO: make the pattern on purpose, with claim(i).\n"),
        "",
        "    int want = enemy_x() >= 0 ? SHIELD : FLOW;\n"
        "    if (spell() == 0 && formed(want)\n"
        "        && charge() >= spell_price(want)) {\n"
        "        cast(want);\n"
        "    }\n"},
    [MOD_MONUMENT] = {
        TWO("// O monumento é caro e, de pé, vale muito no fim.\n"
            "// Precisa de madeira, pedra e sucata: stock(WOOD)\n"
            "// diz o que há, cost(MONUMENT, WOOD) o que pede.\n"
            "// TODO: e se a rival vier derrubar?\n",
            "// The monument is dear and, standing, worth a lot in\n"
            "// the end. It takes wood, stone and scrap: stock(WOOD)\n"
            "// tells what there is, cost(MONUMENT, WOOD) the price.\n"
            "// TODO: what if the rival comes to pull it down?\n"),
        TWO("// Busca o material que falta: 1 se foi buscar.\n",
            "// Fetches the missing material: 1 if it went.\n")
        "int fetch_for(int kind) {\n"
        "    int need = 0;\n"
        "    if (stock(SCRAP) < cost(kind, SCRAP)) {\n"
    "        need = HEAP;\n"
    "    }\n"
        "    if (stock(WOOD) < cost(kind, WOOD)) {\n"
    "        need = GROVE;\n"
    "    }\n"
        "    if (need == 0 || my_cargo() > 0) { return 0; }\n"
        "    int d = find_beside(need);\n"
        "    if (d >= 0) { gather(d); return 1; }\n"
        "    if (nearest_x(need) < 0) { return 0; }\n"
        "    walk_to(nearest_x(need), nearest_y(need));\n"
        "    return 1;\n"
        "}\n"
        "\n",
        "    if (count(MONUMENT) > 0) { return; }\n"
        "    if (put_up(MONUMENT, 1)) { return; }\n"
        TWO("    // Um rato em cada dois vai atrás do que falta.\n",
            "    // One rat in two goes after what is missing.\n")
        "    if (my_id() / 2 % 2 != 0) { return; }\n"
    "    fetch_for(MONUMENT);\n"},
    [MOD_WALLS] = {
        TWO("// A torre acerta sozinha quem chega perto. FENCE é\n"
            "// barata e só tranca o caminho.\n"
            "// TODO: quantas torres, e quem as conserta?\n",
            "// The tower hits by itself whoever comes near. FENCE\n"
            "// is cheap and only bars the way.\n"
            "// TODO: how many towers, and who mends them?\n"),
        "",
        "    if (put_up(TOWER, 2)) { return; }\n"
        "    int d = find_beside(BUILDING);\n"
        "    if (d >= 0 && enemy_x() >= 0) { repair(d); }\n"},
    [MOD_BARRACKS] = {
        TWO("// Do quartel saem SOLDIER (bate forte, de perto) e\n"
            "// SLINGER (atira de longe, aim() dá a direção).\n"
            "// Eles não colhem: alguém tem de pagar por eles.\n"
            "// TODO: defender, ou atacar o ninho do outro lado?\n",
            "// The barracks give SOLDIER (hits hard, close by) and\n"
            "// SLINGER (shoots from afar, aim() gives the way).\n"
            "// They do not gather: somebody has to pay for them.\n"
            "// TODO: defend, or attack the nest on the other side?\n"),
        "",
        "    if (count(BARRACKS) > 0 && count(SOLDIER) < 3\n"
        "        && affordable(SOLDIER)) {\n"
        "        recruit(SOLDIER);\n"
        "    }\n"
        "    if (my_kind() == WORKER) {\n"
        "        put_up(BARRACKS, 1);\n"
        "        return;\n"
        "    }\n"
        "    if (my_kind() != SOLDIER) { return; }\n"
        "    int d = aim();\n"
        "    if (d >= 0) {\n"
        "        attack(d);\n"
        "    } else if (enemy_x() >= 0) {\n"
        "        walk_to(enemy_x(), enemy_y());\n"
        "    } else if (count(SOLDIER) >= 3) {\n"
        "        walk_to(map_width() - 1 - nest_x(),\n"
        "                map_height() - 1 - nest_y());\n"
        "    } else {\n"
        "        stay();\n"
        "    }\n"},
    [MOD_WORKSHOP] = {
        TWO("// A oficina faz peças e os ratos as vestem ao lado\n"
            "// do ninho: BAG carrega mais, BOOTS cansa menos,\n"
            "// BLADE morde, ARMOR protege, LAMP vê longe.\n"
            "// TODO: ordene piece em on_craft e a peça sai fina.\n",
            "// The workshop makes pieces and rats put them on\n"
            "// beside the nest: BAG carries more, BOOTS tires less,\n"
            "// BLADE bites, ARMOR protects, LAMP sees far.\n"
            "// TODO: sort piece in on_craft and it comes out fine.\n"),
        "void on_craft(int *piece, int n) {\n"
        "@   for (int i = 1; i < n; i++) {\n"
        "@       int held = piece[i];\n"
        "@       int k = i - 1;\n"
        "@       while (k >= 0 && piece[k] > held) {\n"
        "@           piece[k + 1] = piece[k];\n"
        "@           k--;\n"
        "@       }\n"
        "@       piece[k + 1] = held;\n"
        "@   }\n"
        "}\n"
        "\n",
        "    if (put_up(WORKSHOP, 1)) { return; }\n"
        "    if (count(WORKSHOP) > 0 && crafting() == 0\n"
        "        && items(BAG) < 2) {\n"
        "        craft(BAG);\n"
        "    }\n"
        "    int d = beside(nest_x(), nest_y());\n"
        "    if (d >= 0 && my_item() == 0 && items(BAG) > 0\n"
        "        && cargo_max() > 1) {\n"
        "        equip(d, BAG);\n"
        "    }\n"},
    [MOD_INNS] = {
        TWO("// INN abriga mais dois ratos e descansa quem para\n"
            "// ao lado. KITCHEN troca um byte por fôlego. CLINIC\n"
            "// cura e esfria a cabeça.\n"
            "// TODO: qual delas a sua colônia usa de verdade?\n",
            "// INN houses two more rats and rests whoever stops\n"
            "// beside it. KITCHEN turns a byte into breath. CLINIC\n"
            "// heals and cools the head.\n"
            "// TODO: which one does your colony really use?\n"),
        "",
        "    if (put_up(INN, 2)) { return; }\n"
        "    if (breath() < 3) { stay(); }\n"},
    [MOD_LIBRARY] = {
        TWO("// No laboratório a colônia aprende uma vez e vale\n"
            "// para todos: BIG_CHEEKS carrega mais, FAST_CLOCK\n"
            "// pensa mais, SHARP_TEETH morde, CARTOGRAPHY dá\n"
            "// o mapa.\n"
            "// TODO: em que ordem, com os bytes que há?\n",
            "// In the lab the colony learns once and it serves\n"
            "// everybody: BIG_CHEEKS carries more, FAST_CLOCK\n"
            "// thinks more, SHARP_TEETH bites, CARTOGRAPHY gives\n"
            "// the map.\n"
            "// TODO: in what order, with the bytes there are?\n"),
        "",
        "    if (put_up(LAB, 1)) { return; }\n"
        "    if (count(LAB) > 0 && !knows(BIG_CHEEKS)) {\n"
        "        share(249, turn()); " TWO("// guarda os bytes\n", "// keeps the bytes\n")
        "        if (stored() >= 20) {\n"
    "            research(BIG_CHEEKS);\n"
    "        }\n"
        "    }\n"},
    [MOD_SCHOOL] = {
        TWO("// Cada ofício ganha uma coisa e perde outra.\n"
            "// train(d, ENGINEER), ao lado do ninho, ensina quem\n"
            "// já existe; recruit(CARRIER) traz um. Ele leva 10 e\n"
            "// não colhe; SCOUT vê longe; MEDIC cura.\n"
            "// TODO: quantos de cada um?\n",
            "// Each trade gains one thing and loses another.\n"
            "// train(d, ENGINEER), beside the nest, teaches a rat\n"
            "// there is; recruit(CARRIER) brings one. It carries 10\n"
            "// and cannot gather; SCOUT sees far; MEDIC heals.\n"
            "// TODO: how many of each?\n"),
        "",
        "    int d = beside(nest_x(), nest_y());\n"
        "    int idle = my_kind() == WORKER && my_cargo() == 0;\n"
    "    if (d >= 0 && idle\n"
        "        && count(ENGINEER) < 1\n"
        "        && stored() >= train_price(ENGINEER)) {\n"
        "        train(d, ENGINEER);\n"
        "    }\n"},
    [MOD_TUNNELS] = {
        TWO("// dig(d) abre parede e dá pedra; MINER cava rápido.\n"
            "// PIPE leva a carga até o ninho: entregar em\n"
            "// um cano ligado, piped(x, y), vale como em casa.\n"
            "// TODO: um atalho do ninho até os farelos.\n",
            "// dig(d) opens a wall and gives stone; MINER digs fast.\n"
            "// PIPE takes the load to the nest: dropping it in a\n"
            "// joined pipe, piped(x, y), is as good as at home.\n"
            "// TODO: a short cut from the nest to the crumbs.\n"),
        "",
        "    if (count(MINER) < 1 && affordable(MINER)) {\n"
        "        recruit(MINER);\n"
        "    }\n"
        "    if (my_kind() != MINER) { return; }\n"
        "    if (my_cargo() > 0) {\n"
        "        int home = beside(nest_x(), nest_y());\n"
        "        if (home >= 0) {\n"
    "            drop(home);\n"
    "        } else {\n"
        "            walk_to(nest_x(), nest_y());\n"
    "        }\n"
        "        return;\n"
        "    }\n"
        "    for (int d = 0; d < 4; d++) {\n"
        "        int x = my_x() + dx(d);\n"
        "        int y = my_y() + dy(d);\n"
        "        if (look(x, y) == WALL && x > 0 && y > 0\n"
        "            && x < map_width() - 1\n"
        "            && y < map_height() - 1) {\n"
        "            dig(d);\n"
        "            return;\n"
        "        }\n"
        "    }\n"
        "    if (nearest_x(WALL) >= 0) {\n"
        "        walk_to(nearest_x(WALL), nearest_y(WALL));\n"
        "    }\n"},
    [MOD_ATLAS] = {
        TWO("// O mapa inteiro, já. route(x, y) dá a direção do\n"
            "// primeiro passo do caminho mais curto, paredes\n"
            "// incluídas, ou -1.\n"
            "// TODO: use route dentro de walk_to, em lib.c: todo\n"
            "// mundo passa a andar certo.\n",
            "// The whole map, now. route(x, y) gives the direction\n"
            "// of the first step of the shortest way, walls\n"
            "// counted, or -1.\n"
            "// TODO: use route inside walk_to, in lib.c: everybody\n"
            "// walks right from then on.\n"),
        "",
        "    int x = nest_x();\n"
        "    int y = nest_y();\n"
        "    if (my_cargo() < cargo_max()) {\n"
        "        if (find_beside(CRUMBS) >= 0) { return; }\n"
        "        x = nearest_x(CRUMBS);\n"
        "        y = nearest_y(CRUMBS);\n"
        "    }\n"
        "    int d = x >= 0 ? route(x, y) : -1;\n"
        "    if (d >= 0 && can_step(d)) { move(d); }\n"},
};

/* Line by line: a line marked with @ is part of what a player writes. */
static void put_lines(CodeText *t, const char *text, bool comment, bool whole)
{
    static char lines[4096];
    CodeText one = code_text(lines, sizeof lines);
    code_put(&one, text);
    for (const char *s = lines; *s != 0;) {
        const char *end = strchr(s, '\n');
        const size_t n = (size_t)(end - s) + 1;
        const bool theirs = *s == '@';
        if (comment) {
            code_put(t, n > 1 ? "// " : "//");
        }
        if (theirs && whole) {
            code_put(t, " ");
        }
        if (!theirs || whole) {
            code_put_n(t, s + theirs, n - theirs);
        }
        s = end + 1;
    }
}

void module_code(Module m, CodeHelp help, char *out, size_t size)
{
    const Part *p = &parts[m > MOD_NONE && m < MOD_COUNT ? m : MOD_ATLAS];
    CodeText t = code_text(out, size);
    char line[96];
    if (help != CODE_BARE) {
        code_put(&t, p->head);
    }
    code_put(&t, "#include \"lib.h\"\n\n");
    if (help <= CODE_SHOWN) {
        put_lines(&t, p->helpers, false, help == CODE_WHOLE);
    }
    code_put(&t, TWO("// Uma vez por turno, para cada rato.\n", "// Once a turn, for each rat.\n"));
    snprintf(line, sizeof line, "void %s(void) {\n", bot_callback_name(bot_module_callback(m)));
    code_put(&t, line);
    if (help == CODE_SHOWN) {
        code_put(&t, TWO("    // TODO: tire as barras, ou faça o seu.\n", "    // TODO: take the slashes off, or write yours.\n"));
    }
    if (help <= CODE_SHOWN) {
        put_lines(&t, p->body, help == CODE_SHOWN, true);
    }
    code_put(&t, help <= CODE_SHOWN ? "}\n" : "    // TODO\n}\n");
}
