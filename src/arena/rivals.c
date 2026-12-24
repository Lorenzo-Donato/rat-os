#include "arena/rivals.h"

#include <stdio.h>

#include "arena/rival_code.h"
#include "arena/rival_parts.h"

static const Rival rivals[] = {
    {{"Distraída", "Scatterbrain"},
     {"Colhe devagar e erra ponteiros.", "Gathers slowly and gets pointers wrong."}, rival_plan_distraida},
    {{"Coletora", "Gatherer"},
     {"Fazendas, muitos braços, pouca briga.", "Farms, many hands, little fighting."}, rival_plan_coletora},
    {{"Muralha", "Rampart"},
     {"Torres em volta do ninho, e cresce por dentro.", "Towers around the nest, growing from within."}, rival_plan_muralha},
    {{"Enxame", "Swarm"},
     {"Quartel cedo e ataque direto ao ninho.", "Early barracks and a straight attack on the nest."}, rival_plan_enxame},
    {{"Aranha", "Spider"},
     {"Teias nos corredores, vigias nos flancos.", "Traps in corridors, sentries on the flanks."}, rival_plan_aranha},
    {{"Saqueadora", "Raider"},
     {"Rouba cargas e recupera lâminas.", "Steals cargo and recovers blades."}, rival_plan_saqueadora},
    {{"Cartógrafa", "Cartographer"},
     {"Explora setores e pesquisa caminhos.", "Surveys sectors and researches routes."}, rival_plan_cartografa},
    {{"Engenheira", "Engineer"},
     {"Melhora fazendas e protege a obra.", "Upgrades farms and guards construction."}, rival_plan_engenheira},
    {{"Parasita", "Parasite"},
     {"Interdita depósitos e ataca fazendas.", "Blocks deposits and raids farms."}, rival_plan_parasita},
    {{"Oráculo", "Oracle"},
     {"Aprende com ataques e domina a oficina.", "Learns from attacks and masters the workshop."}, rival_plan_oraculo},
};

int rival_count(void)
{
    return (int)(sizeof rivals / sizeof rivals[0]);
}

const Rival *rival_at(int i)
{
    return &rivals[i >= 0 && i < rival_count() ? i : 0];
}

void rival_project(int i, Worktree *wt)
{
    wt_write(wt, "lib.h", rival_lib_h);
    wt_write(wt, "lib.c", rival_lib_c);
    wt_write(wt, "plan.h", rival_plan_h);
    wt_write(wt, "plan.c", rival_at(i)->plan);
    wt_write(wt, "obras.h", rival_works_h);
    wt_write(wt, "obras.c", rival_works_c);
    wt_write(wt, "rodada.h", rival_round_h);
    wt_write(wt, "rodada.c", rival_round_c);
    wt_write(wt, "oficina.h", rival_crafts_h);
    wt_write(wt, "oficina.c", rival_crafts_c);
    wt_write(wt, "taticas.c", rival_tactics_c);
    wt_write(wt, "ordens.c", rival_orders_c);
    wt_write(wt, "colonia.c", rival_colony_c);
    wt_write(wt, "trilha.h", rival_trail_h);
    wt_write(wt, "trilha.c", rival_trail_c);
}

void battle_starter_project(Worktree *wt)
{
    bool en = i18n_lang() == LANG_EN;
    wt_write(wt, "lib.h", en ? rival_lib_h_en : rival_lib_h);
    wt_write(wt, "lib.c", rival_lib_c);
    wt_write(wt, "bot.c", en ? battle_starter_code_en : battle_starter_code);
}

bool rival_notes(int i, Worktree *wt)
{
    static const char *const files[] = {"distraida", "coletora", "muralha", "enxame", "aranha", "saqueadora", "cartografa", "engenheira", "parasita", "oraculo"};
    static char text[WT_FILE_MAX];
    if (i < 0 || i >= rival_count()) return false;
    char path[WT_PATH_BYTES];
    snprintf(path, sizeof path, "rivais/%s.txt", files[i]);
    if (wt_find(wt, path) >= 0) {
        return false;
    }
    snprintf(text, sizeof text, "// plan.c\n%s\n// obras.c\n%s\n// rodada.c\n%s\n// oficina.c\n%s\n// ordens.c\n%s\n// colonia.c\n%s",
             rival_at(i)->plan, rival_works_c, rival_round_c, rival_crafts_c, rival_orders_c, rival_colony_c);
    if (!wt_is_dir(wt, "rivais") && wt_mkdir(wt, "rivais") != WT_OK) return false;
    if (wt_write(wt, path, text) != WT_OK) return false;
    snprintf(path, sizeof path, "rivais/%s-taticas.txt", files[i]);
    if (wt_find(wt, path) >= 0) return true;
    snprintf(text, sizeof text, "// taticas.c\n%s\n// trilha.c\n%s", rival_tactics_c, rival_trail_c);
    return wt_write(wt, path, text) == WT_OK;
}
