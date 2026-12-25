#include "arena/fields.h"

#include <stdio.h>
#include <string.h>

#include "arena/field_lessons.h"
#include "arena/field_parts.h"
#include "arena/rivals.h"
#include "arena/run_code.h"
#include "arena/scenarios.h"

/* --- the table ------------------------------------------------------------------------ */

static const ArenaScenario colonia = {.id = "colonia"};

static const ArenaField fields[] = {
    {{"O primeiro passo", "The first step"},
     {"Leve o rato até a marca ><. O programa manda ele andar, mas para o lado errado.",
      "Take the rat to the mark ><. The program makes it walk, but the wrong way."},
     {"As direções são NORTH, EAST, SOUTH e WEST: norte em cima, leste à direita. Troque WEST por EAST.",
      "The directions are NORTH, EAST, SOUTH and WEST: north is up, east is right. Change WEST to EAST."},
     &map_passo, &code_passo, true, &code_passo_en},
    {{"A curva", "The bend"},
     {"O corredor vira. Se a célula à direita é chão, siga; senão, desça. Leve o rato até ><.",
      "The corridor bends. If the cell to the right is floor, go on; if not, go down. Take the rat to ><."},
     {"Depois da chave que fecha o if: else { move(SOUTH); }", "After the brace that closes the if: else { move(SOUTH); }"},
     &map_curva, &code_curva, true, &code_curva_en},
    {{"Bochecha cheia", "Full cheeks"},
     {"Guarde 6 bytes no ninho. O rato já sabe encher a bochecha. Ensine a volta e a entrega.",
      "Store 6 bytes in the nest. The rat already fills its cheeks. Teach it the way back and the delivery."},
     {"É o espelho da ida: if (look(my_x() - 1, my_y()) == NEST) { drop(WEST); } else { move(WEST); }",
      "It mirrors the way there: if (look(my_x() - 1, my_y()) == NEST) { drop(WEST); } else { move(WEST); }"},
     &map_entrega, &code_entrega, true, &code_entrega_en},
    {{"Dentes para todo lado", "Teeth on every side"},
     {"Derrube 3 insetos. Eles chegam por lados diferentes, e cada mordida sua tira 1 de vida.",
      "Beat 3 bugs. They come from different sides, and each bite of yours takes 1 health."},
     {"Troque int d = EAST; por for (int d = 0; d < 4; d++). Deixe o if logo abaixo. O return após attack(d) evita duas ações.",
      "Replace int d = EAST; with for (int d = 0; d < 4; d++). Keep the if right below it. The return after attack(d) prevents two actions."},
     &map_dentes, &code_dentes, true, &code_dentes_en},
    {{"A função que anda", "The walking function"},
     {"Guarde 6 bytes. Complete passo_ate: uma função só serve para ir às migalhas e para voltar ao ninho.",
      "Store 6 bytes. Finish step_to: one function takes the rat to the crumbs and back to the nest."},
     {"if (tx < my_x()) { return WEST; } if (ty > my_y()) { return SOUTH; } e o que sobra é NORTH.",
      "if (tx < my_x()) { return WEST; } if (ty > my_y()) { return SOUTH; } and what is left is NORTH."},
     &map_caminho, &code_caminho, true, &code_caminho_en},
    {{"A rota no vetor", "The route in an array"},
     {"Saia do labirinto seguindo um plano: cada turno lê a próxima direção do vetor. Faltam passos.",
      "Leave the maze by following a plan: each turn reads the next direction of the array. Steps are missing."},
     {"int rota[11] = {EAST, EAST, SOUTH, SOUTH, WEST, WEST, SOUTH, SOUTH, EAST, EAST, EAST};",
      "int route[11] = {EAST, EAST, SOUTH, SOUTH, WEST, WEST, SOUTH, SOUTH, EAST, EAST, EAST};"},
     &map_rota, &code_rota, true, &code_rota_en},
    {{"O radar", "The radar"},
     {"Guarde 9 bytes de 3 depósitos. A função acha encontra as migalhas, mas não conta onde.",
      "Store 9 bytes from 3 deposits. The function find_tile finds the crumbs, but does not tell where."},
     {"px guarda um endereço; *px é a variável de quem chamou: *px = x; *py = y;",
      "px holds an address; *px is the caller's variable: *px = x; *py = y;"},
     &map_radar, &code_radar, true, &code_radar_en},
    {{"Os bilhetes do guia", "The guide's notes"},
     {"Leve o rato até ><. O caminho está em cinco bilhetes, um texto cada: uma letra por passo. O rato lê o primeiro e não passa para o segundo.",
      "Take the rat to ><. The way is in five notes, a text each: one letter per step. The rat reads the first and never goes on to the second."},
     {"Todo texto acaba em '\\0'. Se bilhetes[b][i] é '\\0', vá para o próximo: if (bilhetes[b][i] == '\\0') { b++; i = 0; }",
      "Every text ends in '\\0'. If notes[b][i] is '\\0', go to the next: if (notes[b][i] == '\\0') { b++; i = 0; }"},
     &map_bilhete, &code_bilhete, true, &code_bilhete_en},
    {{"Setor 7", "Sector 7"},
     {"A prova final: 3 ratos, paredes, insetos e névoa. Guarde 12 bytes em 160 turnos.",
      "The final exam: 3 rats, walls, bugs and fog. Store 12 bytes in 160 turns."},
     {"Dentro do TODO: if (my_cargo() == cargo_max()) { int n = neighbor(NEST); if (n >= 0) { drop(n); } else { /* um passo até nest_x(), nest_y() */ } return; }",
      "Inside the TODO: if (my_cargo() == cargo_max()) { int n = neighbor(NEST); if (n >= 0) { drop(n); } else { /* one step to nest_x(), nest_y() */ } return; }"},
     &scenario_migalhas, &arena_starter_bot, false, &arena_starter_bot_en},
};
#define OWN_FIELDS ((int)(sizeof fields / sizeof fields[0]))

/* not on the trail: the maps come from battles.h, the files from rivals.h
 * and run_code.h */
static const ArenaScenario run_scenario = {.id = "run"};
static const ArenaField run = {{"Run de colônias", "Colony run"}, {"", ""}, {"", ""}, &run_scenario, NULL, false, NULL};
static const ArenaField battle = {{"Batalha de colônias", "Colony battle"}, {"", ""}, {"", ""}, &colonia, NULL, false, NULL};

int field_battle(void)
{
    return OWN_FIELDS + FIELD_LESSONS;
}

int field_run(void)
{
    return field_battle() + 1;
}

int field_total(void)
{
    return field_run() + 1;
}

int field_count(void)
{
    return field_battle();
}

const ArenaField *field_at(int i)
{
    if (i < OWN_FIELDS) {
        return &fields[i];
    }
    return i < field_battle() ? &field_lessons[i - OWN_FIELDS] : i == field_battle() ? &battle : &run;
}

int field_find(const char *id)
{
    for (int i = 0; i < field_total(); i++) {
        if (strcmp(field_at(i)->scenario->id, id) == 0) {
            return i;
        }
    }
    return -1;
}

const char *field_starter(int field)
{
    const ArenaField *f = field_at(field);
    return i18n_lang() == LANG_EN && f->starter_en != NULL ? *f->starter_en : *f->starter;
}

void field_starter_project(int field, Worktree *wt)
{
    if (field == field_battle()) {
        battle_starter_project(wt);
        return;
    }
    if (field == field_run()) {
        run_starter_project(wt);
        return;
    }
    wt_write(wt, "bot.c", field_starter(field));
}

void field_file_name(int field, char *out, size_t size)
{
    if (field_at(field)->lesson || field >= field_battle()) {
        snprintf(out, size, "arena-%s.wt", field_at(field)->scenario->id);
    } else {
        snprintf(out, size, "arena.wt");
    }
}

void field_history_name(int field, char *out, size_t size)
{
    char name[64];
    field_file_name(field, name, sizeof name);
    snprintf(out, size, "%.*s.hist", (int)strlen(name) - 3, name);
}
