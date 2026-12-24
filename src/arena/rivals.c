#include "arena/rivals.h"

#include <stdio.h>

#include "arena/rival_code.h"
#include "arena/rival_parts.h"
#include "core/code_text.h"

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

/* Writes a file, in one or two parts, with the comments in the player's language. */
static WtError write_code(Worktree *wt, const char *path, const char *code, const char *rest)
{
    static char text[WT_FILE_MAX];
    CodeText t = code_text(text, sizeof text);
    code_put(&t, code);
    code_put(&t, rest);
    return wt_write(wt, path, text);
}

void rival_project(int i, Worktree *wt)
{
    write_code(wt, "lib.h", rival_lib_h, "");
    write_code(wt, "lib.c", rival_lib_c, "");
    write_code(wt, "plan.h", rival_plan_h, "");
    write_code(wt, "plan.c", rival_at(i)->plan, "");
    write_code(wt, "obras.h", rival_works_h, "");
    write_code(wt, "obras.c", rival_works_c, "");
    write_code(wt, "rodada.h", rival_round_h, "");
    write_code(wt, "rodada.c", rival_round_c, "");
    write_code(wt, "oficina.h", rival_crafts_h, "");
    write_code(wt, "oficina.c", rival_crafts_c, rival_wear_c);
    write_code(wt, "taticas.c", rival_tactics_c, "");
    write_code(wt, "ordens.c", rival_orders_c, "");
    write_code(wt, "colonia.c", rival_colony_c, "");
    write_code(wt, "trilha.h", rival_trail_h, "");
    write_code(wt, "trilha.c", rival_trail_c, "");
}

void battle_starter_project(Worktree *wt)
{
    bool en = i18n_lang() == LANG_EN;
    wt_write(wt, "lib.h", en ? rival_lib_h_en : rival_lib_h);
    write_code(wt, "lib.c", rival_lib_c, "");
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
    const char *const parts[] = {"// plan.c\n", rival_at(i)->plan, "\n// obras.c\n", rival_works_c, "\n// rodada.c\n", rival_round_c,
                                 "\n// oficina.c\n", rival_crafts_c, rival_wear_c, "\n// ordens.c\n", rival_orders_c, "\n// colonia.c\n", rival_colony_c};
    CodeText t = code_text(text, sizeof text);
    for (size_t k = 0; k < sizeof parts / sizeof parts[0]; k++) {
        code_put(&t, parts[k]);
    }
    if (!wt_is_dir(wt, "rivais") && wt_mkdir(wt, "rivais") != WT_OK) return false;
    if (wt_write(wt, path, text) != WT_OK) return false;
    snprintf(path, sizeof path, "rivais/%s-taticas.txt", files[i]);
    if (wt_find(wt, path) >= 0) return true;
    t = code_text(text, sizeof text);
    code_put(&t, "// taticas.c\n");
    code_put(&t, rival_tactics_c);
    code_put(&t, "\n// trilha.c\n");
    code_put(&t, rival_trail_c);
    return wt_write(wt, path, text) == WT_OK;
}
