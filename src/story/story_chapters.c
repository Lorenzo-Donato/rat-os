/* The chapters of Story mode: maps, briefings and goals. */
#include "story/story.h"
#include "story/story_parts.h"

/* --- Chapter 1: Awakening in Sector 7 (move, look, gather, drop) ------------- */

static const char *const cap01_rows[] = {
    "###########",
    "#Nr.....*.#",
    "###########",
    NULL,
};
static const ArenaScenario cap01_sc = {
    .id = "cap01", .rows = cap01_rows, .deposit_amount = 6,
    .goal_kind = GOAL_STORE, .goal = 6, .max_turns = 42,
};

/* --- Chapter 2: Wiring Patrol (unit_at, attack, combat priority) ------------- */

static const char *const cap02_rows[] = {
    "###########",
    "#N..r...*.#",
    "#.........#",
    "#....b....#",
    "#.........#",
    "#..b...b..#",
    "###########",
    NULL,
};
static const ArenaScenario cap02_sc = {
    .id = "cap02", .rows = cap02_rows, .deposit_amount = 6,
    .goal_kind = GOAL_DEFEAT, .goal = 3, .max_turns = 55,
    .bug_first_turn = 10, .bug_every = 8, .bug_max = 1,
};

/* --- Chapter 4: The Tape Maze (wall following & per-rat memory) -------------- */

static const char *const cap04_rows[] = {
    "###########",
    "#Nr..#...X#",
    "####.#.####",
    "#....#....#",
    "#.#######.#",
    "#.........#",
    "###########",
    NULL,
};
static const ArenaScenario cap04_sc = {
    .id = "cap04", .rows = cap04_rows,
    .goal_kind = GOAL_REACH, .max_turns = 36,
};

/* --- Chapter 5: Full BFS Implementation from Scratch ------------------------- */

static const char *const cap05_rows[] = {
    "###########",
    "#N..#.....#",
    "#.#.#.###.#",
    "#r#...#...#",
    "#.#####.#.#",
    "#.#...#.#.#",
    "#...#...#X#",
    "###########",
    NULL,
};
static const ArenaScenario cap05_sc = {
    .id = "cap05", .rows = cap05_rows,
    .goal_kind = GOAL_REACH, .max_turns = 22,
};

/* --- Chapter table ----------------------------------------------------------- */

#define T_BIT(t) (1u << (t))

const StoryChapter story_chapters[STORY_CHAPTERS] = {
    {
        .id = "cap01", .act = 1, .speaker = "R-07",
        .title = {"1. Despertar no Setor 7", "1. Awakening in Sector 7"},
        .concept = {"move, gather, drop", "move, gather, drop"},
        .briefing = {
            "R-07: Bem-vindo à frente de batalha, operador. Antes de enfrentar colônias rivais, "
            "precisamos abastecer o ninho. Ensine seu primeiro rato a buscar migalhas e voltar.",
            "R-07: Welcome to the front line, operator. Before facing rival colonies, "
            "we must supply the nest. Teach your first rat to gather crumbs and return."
        },
        .objective = {"Guarde 6 bytes no ninho em até 42 turnos.", "Store 6 bytes in the nest within 42 turns."},
        .commands = {"look(x, y)  move(dir)  gather(dir)  drop(dir)  my_cargo()  cargo_max()",
                     "look(x, y)  move(dir)  gather(dir)  drop(dir)  my_cargo()  cargo_max()"},
        .hint = {"No else: se look(my_x() - 1, my_y()) == NEST, chame drop(WEST); senão, move(WEST).",
                 "In the else: if look(my_x() - 1, my_y()) == NEST, call drop(WEST); else move(WEST)."},
        .is_battle = false, .scenario = &cap01_sc, .seed = 7, .starter = cap01_bot, .starter_en = cap01_bot_en,
    },
    {
        .id = "cap02", .act = 1, .speaker = "R-07",
        .title = {"2. Patrulha da Fiação", "2. Wiring Patrol"},
        .concept = {"unit_at e attack", "unit_at and attack"},
        .briefing = {
            "R-07: Insetos invadiram a galeria de cabos. Um rato que só anda não sobrevive. "
            "Verifique os quatro lados com um laço e morda quem estiver ao alcance.",
            "R-07: Bugs broke into the cable gallery. A rat that only walks will not survive. "
            "Scan all four sides in a loop and bite whoever is in reach."
        },
        .objective = {"Derrote 3 insetos em até 55 turnos.", "Defeat 3 bugs within 55 turns."},
        .commands = {"unit_at(x, y)  attack(dir)  enemy_x()  enemy_y()  for (int d = 0; d < 4; d++)",
                     "unit_at(x, y)  attack(dir)  enemy_x()  enemy_y()  for (int d = 0; d < 4; d++)"},
        .hint = {"Antes de andar: for (int d = 0; d < 4; d++) if (unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY) { attack(d); return; }",
                 "Before walking: for (int d = 0; d < 4; d++) if (unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY) { attack(d); return; }"},
        .is_battle = false, .scenario = &cap02_sc, .seed = 7, .starter = cap02_bot, .starter_en = cap02_bot_en,
    },
    {
        .id = "cap03", .act = 1, .speaker = "R-07",
        .title = {"3. A Primeira Colônia", "3. First Colony Clash"},
        .concept = {"recrutar em batalha", "recruiting in battle"},
        .briefing = {
            "R-07: Primeiro contato com uma colônia rival — a Distraída. Ela colhe sem método, "
            "mas tem números. Use on_colony_turn() para recrutar reforços e vencer por economia.",
            "R-07: First contact with a rival colony — Scatterbrain. It gathers clumsily, "
            "but brings numbers. Use on_colony_turn() to recruit reinforcements and outgrow it."
        },
        .objective = {"Vença a colônia Distraída num mapa 12x12.", "Beat the Scatterbrain colony on a 12x12 map."},
        .commands = {"on_colony_turn()  recruit(WORKER)  population()  population_max()  stored()  price()",
                     "on_colony_turn()  recruit(WORKER)  population()  population_max()  stored()  price()"},
        .hint = {"Em on_colony_turn(): if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER);",
                 "In on_colony_turn(): if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER);"},
        .is_battle = true,
        .setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_CALM,
                  .start = {{10, 0, false}, {0, 0, false}}},
        .rival = 0, /* Distraída */
        .seed = 10, .starter = cap03_bot, .starter_en = cap03_bot_en,
    },
    {
        .id = "cap04", .act = 2, .speaker = "Keith",
        .title = {"4. Labirinto da Fita", "4. The Tape Maze"},
        .concept = {"memória e desvio", "memory and detour"},
        .briefing = {
            "Keith: Guardei este mapa numa fita velha. Em corredores fechados, caminhar em linha reta "
            "trava o rato. Use remember() e recall() para manter uma mão na parede direita.",
            "Keith: I kept this map on an old tape. In walled corridors, walking straight traps the rat. "
            "Use remember() and recall() to keep one hand on the right-hand wall."
        },
        .objective = {"Chegue à marca >< em até 36 turnos.", "Reach the mark >< within 36 turns."},
        .commands = {"remember(slot, val)  recall(slot)  mão na parede (d+1, d, d+3, d+2)",
                     "remember(slot, val)  recall(slot)  wall-following (d+1, d, d+3, d+2)"},
        .hint = {"Troque a ordem de tentativa para int ordem[4] = {d + 1, d, d + 3, d + 2};",
                 "Change the probe order to int order[4] = {d + 1, d, d + 3, d + 2};"},
        .is_battle = false, .scenario = &cap04_sc, .seed = 7, .starter = cap04_bot, .starter_en = cap04_bot_en,
    },
    {
        .id = "cap05", .act = 2, .speaker = "Keith",
        .title = {"5. O Mapa em Largura", "5. Breadth-First Search"},
        .concept = {"BFS completo", "full BFS pathfinding"},
        .briefing = {
            "Keith: Agora o verdadeiro salto: Busca em Largura (BFS). A mão na parede dá voltas demais "
            "aqui. Complete a fila e o vetor de primeiro passo para achar a rota ótima.",
            "Keith: Now the real leap: Breadth-First Search (BFS). Wall-following wastes too many turns "
            "here. Complete the queue and first-step table to find the shortest path."
        },
        .objective = {"Chegue a >< (9, 6) em até 22 turnos. Qualquer caminho curto vale; a busca em largura é a recomendação.",
                      "Reach >< (9, 6) within 22 turns. Any short path will do; breadth-first search is the recommendation."},
        .commands = {"fila[fim++] = v;  primeiro[v] = (c == origem) ? d + 1 : primeiro[c];",
                     "queue[tail++] = next;  first_dir[next] = (cur == start) ? d + 1 : first_dir[cur];"},
        .hint = {"Dentro do for: primeiro[v] = (c == origem) ? d + 1 : primeiro[c]; fila[fim++] = v;",
                 "Inside the for: first_dir[next] = (cur == start) ? d + 1 : first_dir[cur]; queue[tail++] = next;"},
        .is_battle = false, .scenario = &cap05_sc, .seed = 7, .starter = cap05_bot, .starter_en = cap05_bot_en,
    },
    {
        .id = "cap06", .act = 2, .speaker = "Vex",
        .title = {"6. Economia e Fazendas", "6. Economy and Farms"},
        .concept = {"ponteiros",
                    "pointers"},
        .briefing = {"Vex: A Coletora enche o setor de fazendas e nos vence nos números. Nossos ratos até sabem construir, mas não acham nada: a função que procura precisa responder x e y, e return devolve um valor só. Use ponteiros.",
                     "Vex: The Gatherer fills the sector with farms and beats us on numbers. Our rats can build, but they find nothing: the function that searches must answer x and y, and return gives back only one value. Use pointers."},
        .objective = {"Vença a colônia Coletora num mapa 12x12.", "Beat the Gatherer colony on a 12x12 map."},
        .commands = {"perto(what, &x, &y)  *x = ...  nearest_x(GROVE)  obra(FARM)  stock(WOOD)",
                     "near(what, &x, &y)  *x = ...  nearest_x(GROVE)  works(FARM)  stock(WOOD)"},
        .hint = {"Em perto(): *x = nearest_x(what); *y = nearest_y(what); return *x >= 0; Depois, tire do comentário a linha de obra(FARM).",
                 "In near(): *x = nearest_x(what); *y = nearest_y(what); return *x >= 0; Then take the works(FARM) line out of the comment."},
        .is_battle = true, .team = true,
        .setup = {.size = 12, .terrain = TERRAIN_PLAIN, .pace = PACE_CALM,
                  .start = {{12, T_BIT(TECH_CHEEKS), false}, {0, 0, false}}},
        .rival = 1, /* Coletora */
        .seed = 4, .starter = cap06_bot, .starter_en = cap06_bot_en,
    },
    {
        .id = "cap07", .act = 2, .speaker = "Vex",
        .title = {"7. Muralha e Armadilhas", "7. Rampart and Traps"},
        .concept = {"structs",
                    "structs"},
        .briefing = {"Vex: O Enxame ataca cedo, direto no nosso ninho! Um alarme é um turno e um lugar, e os três números só servem juntos: por isso são uma struct. Publique o alarme no mural e erga as defesas.",
                     "Vex: The Swarm strikes early, straight at our nest! An alarm is a turn and a place, and the three numbers only help together: that is why they are a struct. Post the alarm on the board and raise the defenses."},
        .objective = {"Resista e vença o Enxame em Ruínas 32x32.", "Hold off and defeat the Swarm in 32x32 Ruins."},
        .commands = {"a.turno  a.x  a.y  share(i, v)  obra(FARM)  obra(BARRACKS)  obra(TOWER)",
                     "a.turn  a.x  a.y  share(i, v)  works(FARM)  works(BARRACKS)  works(TOWER)"},
        .hint = {"Em publica(): share(0, a.turno); share(1, a.x); share(2, a.y); E antes de colher: if (my_id() % 2 == 0 && my_cargo() == 0 && (obra(FARM) || obra(BARRACKS) || obra(TOWER))) return;",
                 "In post(): share(0, a.turn); share(1, a.x); share(2, a.y); And before gathering: if (my_id() % 2 == 0 && my_cargo() == 0 && (works(FARM) || works(BARRACKS) || works(TOWER))) return;"},
        .is_battle = true, .team = true,
        .setup = {.size = 32, .terrain = TERRAIN_RUINS, .pace = PACE_CALM,
                  .start = {{12, T_BIT(TECH_TEETH), false}, {0, 0, false}}},
        .rival = 3, /* Enxame */
        .seed = 9, .starter = cap07_bot, .starter_en = cap07_bot_en,
    },
    {
        .id = "cap08", .act = 3, .speaker = "Keith",
        .title = {"8. Esquadrão Tático", "8. Tactical Squad"},
        .concept = {"funções: papéis",
                    "function roles"},
        .briefing = {"Keith: Nas cavernas da Aranha há teias e gargalos, e um rato que faz de tudo não faz nada bem. Em C, uma função também é um valor: escolha uma para cada rato, guarde numa variável e chame.",
                     "Keith: Spider's caves are laced with traps and choke points, and a rat that does everything does nothing well. In C, a function is a value too: choose one for each rat, keep it in a variable and call it."},
        .objective = {"Vença a colônia Aranha em Cavernas 32x32.", "Defeat the Spider colony in 32x32 Caves."},
        .commands = {"typedef void (*Papel)(void)  return guarda;  papel();  my_kind()  my_id()",
                     "typedef void (*Role)(void)  return guard;  role();  my_kind()  my_id()"},
        .hint = {"Em escolhe(): if (my_kind() == SOLDIER) return guarda; if (my_id() % 3 == 0) return obreiro; return coletor; E no fim do turno: papel();",
                 "In choose(): if (my_kind() == SOLDIER) return guard; if (my_id() % 3 == 0) return builder; return gatherer; And at the end of the turn: role();"},
        .is_battle = true, .team = true,
        .setup = {.size = 32, .terrain = TERRAIN_CAVES, .pace = PACE_CALM,
                  .start = {{14, T_BIT(TECH_MAP), false}, {0, 0, false}}},
        .rival = 4, /* Aranha */
        .seed = 11, .starter = cap08_bot, .starter_en = cap08_bot_en,
    },
    {
        .id = "cap09", .act = 3, .speaker = "Ada-9",
        .title = {"9. Tempestade de Rodadas", "9. Storm of Rounds"},
        .concept = {"bits e eventos",
                    "bits and events"},
        .briefing = {"Ada-9: Impressionante, operador — você chegou longe. Mas o sistema oscila, e na interferência seus ratos esquecem onde havia comida. Junte x e y nos bits de um número só e deixe no mural.",
                     "Ada-9: Impressive, operator — you made it far. Yet the machine shifts, and under jamming your rats forget where food was. Pack x and y into the bits of one number and leave it on the board."},
        .objective = {"Vença a Cartógrafa sob rodadas ativas (32x32).", "Beat the Cartographer with active rounds (32x32)."},
        .commands = {"x | (y << 8)  p & 255  p >> 8  share(10, p)  on_round_started(ev)  event()",
                     "x | (y << 8)  p & 255  p >> 8  share(10, p)  on_round_started(ev)  event()"},
        .hint = {"Em junta(): return x | (y << 8); Em lugar_y(): return p >> 8; O mapa tem 32 casas de lado: 8 bits sobram para cada número.",
                 "In pack(): return x | (y << 8); In place_y(): return p >> 8; The map is 32 cells wide: 8 bits are plenty for each number."},
        .is_battle = true, .team = true,
        .setup = {.size = 32, .terrain = TERRAIN_RUINS, .pace = PACE_NORMAL,
                  .start = {{16, T_BIT(TECH_MAP) | T_BIT(TECH_CHEEKS), false}, {0, 0, false}}},
        .rival = 6, /* Cartógrafa */
        .seed = 15, .starter = cap09_bot, .starter_en = cap09_bot_en,
    },
    {
        .id = "cap10", .act = 3, .speaker = "Ada-9",
        .title = {"10. O Núcleo do Oráculo", "10. The Oracle's Core"},
        .concept = {"síntese estratégica", "grand strategy"},
        .briefing = {
            "Ada-9: Este é o núcleo do Setor 7. Minha colônia Oráculo aprende com cada ataque e "
            "domina a oficina. Mostre tudo que construiu — economia, BFS, defesa e adaptação.",
            "Ada-9: This is Sector 7's core. My Oracle colony learns from every attack and masters "
            "the workshop. Bring everything you built — economy, BFS, defense and adaptation."
        },
        .objective = {"Vença o Oráculo no confronto final (32x32).", "Defeat the Oracle in the final showdown (32x32)."},
        .commands = {"Síntese completa: economia, rotas/BFS, pesquisa, obras, armadilhas e rodadas",
                     "Full synthesis: economy, BFS/routing, research, buildings, traps and rounds"},
        .hint = {"Comece por aqui, em on_colony_turn(): if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER); e em on_turn_started(): if (my_id() % 3 == 0) { /* este rato constrói */ } else { /* este colhe */ }",
                 "Start here, in on_colony_turn(): if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER); and in on_turn_started(): if (my_id() % 3 == 0) { /* this rat builds */ } else { /* this one gathers */ }"},
        .is_battle = true,
        .setup = {.size = 32, .terrain = TERRAIN_PLAIN, .pace = PACE_NORMAL,
                  .start = {{24, T_BIT(TECH_MAP) | T_BIT(TECH_CHEEKS) | T_BIT(TECH_TEETH) | T_BIT(TECH_CLOCK), false}, {0, 0, false}}},
        .rival = 9, /* Oráculo */
        .seed = 7, .starter = cap10_bot, .starter_en = cap10_bot_en,
    },
};
