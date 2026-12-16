#include "scenes/arena/doc_pages.h"

#include "core/i18n.h"

typedef struct {
    const char *title[LANG_COUNT];
    const char *body[LANG_COUNT];
} DocPage;

static const DocPage pages[] = {
    {{"O turno", "The turn"},
     {"Cada turno segue o mesmo ciclo:\n"
      "1. Você olha o tabuleiro (F1) e os acontecimentos.\n"
      "2. Edita o programa (F2) e compila (F5). F7 compila e já anda um turno.\n"
      "3. O jogo chama o seu programa uma vez para cada rato, sobre o estado do início do turno. O programa só DECIDE: cada rato pede uma ação.\n"
      "4. As regras conferem cada pedido e recusam o impossível, dizendo por quê.\n"
      "5. Mordidas, movimentos, coleta e entregas acontecem ao mesmo tempo.\n"
      "6. O mundo muda e o F1 mostra as consequências; o F3 mostra o que cada rato decidiu.\n"
      "\n"
      "Modos (tecla M): manual resolve um turno por Espaço; semiautomático roda até algo acontecer (mordida, inimigo, erro, fim); autônomo vai até o fim. A seed fixa faz a mesma partida se repetir igual: mude o código, F5, R, e compare no F3.",
      "Every turn follows the same cycle:\n"
      "1. You look at the board (F1) and the events.\n"
      "2. You edit the program (F2) and build it (F5). F7 builds and plays a turn.\n"
      "3. The game calls your program once per rat, on the state at the start of the turn. The program only DECIDES: each rat asks for one action.\n"
      "4. The rules check every request and refuse what is impossible, saying why.\n"
      "5. Bites, moves, gathering and deliveries happen at the same time.\n"
      "6. The world changes and F1 shows the consequences; F3 shows what each rat decided.\n"
      "\n"
      "Modes (M key): manual resolves one turn per Space; semi-automatic runs until something happens (bite, enemy, error, end); autonomous runs to the end. The fixed seed makes the same match repeat exactly: change the code, F5, R, and compare in F3."}},
    {{"Ler o mundo", "Reading the world"},
     {"int my_id(void), my_x(void), my_y(void), my_hp(void)\n"
      "int my_cargo(void), cargo_max(void)\n"
      "int turn(void), map_width(void), map_height(void)\n"
      "int nest_x(void), nest_y(void), stored(void), goal(void)\n"
      "\n"
      "int look(int x, int y): o que a colônia lembra daquela célula: UNKNOWN, FLOOR, WALL, CRUMBS ou NEST. Fora do mapa é WALL.\n"
      "int crumbs(int x, int y): bytes no depósito, se algum rato o vê agora; senão -1.\n"
      "int unit_at(int x, int y): NOBODY, ALLY ou ENEMY, se visível agora; senão UNKNOWN.\n"
      "\n"
      "Névoa: um rato enxerga 3 passos (distância de Manhattan). O que ninguém viu é UNKNOWN. A visão \"o que o código vê\" (tecla V no F1) mostra o mapa exatamente como look() o devolve.",
      "int my_id(void), my_x(void), my_y(void), my_hp(void)\n"
      "int my_cargo(void), cargo_max(void)\n"
      "int turn(void), map_width(void), map_height(void)\n"
      "int nest_x(void), nest_y(void), stored(void), goal(void)\n"
      "\n"
      "int look(int x, int y): what the colony remembers of that cell: UNKNOWN, FLOOR, WALL, CRUMBS or NEST. Off the map is WALL.\n"
      "int crumbs(int x, int y): bytes in the deposit, if a rat sees it now; otherwise -1.\n"
      "int unit_at(int x, int y): NOBODY, ALLY or ENEMY, if visible now; otherwise UNKNOWN.\n"
      "\n"
      "Fog: a rat sees 3 steps (Manhattan distance). What nobody saw is UNKNOWN. The \"what the code sees\" view (V key in F1) shows the map exactly as look() returns it."}},
    {{"Agir", "Acting"},
     {"void move(int dir): anda uma célula. dir é NORTH, EAST, SOUTH ou WEST.\n"
      "void gather(int dir): pega 1 byte do depósito vizinho naquela direção.\n"
      "void drop(int dir): entrega toda a carga no ninho vizinho.\n"
      "void attack(int dir): morde quem está ao lado.\n"
      "\n"
      "Uma ação por rato por turno: vale a primeira. As outras são ignoradas e o F3 conta quantas e onde.\n"
      "Uma ação impossível (parede, carga cheia, ninho longe) é recusada antes de mudar o mundo, e o aviso diz a linha do código que pediu.",
      "void move(int dir): walks one cell. dir is NORTH, EAST, SOUTH or WEST.\n"
      "void gather(int dir): takes 1 byte from the neighbouring deposit in that direction.\n"
      "void drop(int dir): delivers the whole load to the neighbouring nest.\n"
      "void attack(int dir): bites whoever is next to it.\n"
      "\n"
      "One action per rat per turn: the first counts. The others are ignored and F3 counts how many and where.\n"
      "An impossible action (wall, full load, nest far away) is refused before the world changes, and the notice gives the line of code that asked."}},
    {{"Memória entre turnos", "Memory between turns"},
     {"O programa começa do zero a cada turno: as variáveis locais somem quando a função termina. Para um rato lembrar de algo (um alvo, uma fase, uma direção de desvio), a colônia guarda 8 inteiros por rato:\n"
      "\n"
      "int recall(int slot)            slot de 0 a 7\n"
      "void remember(int slot, int value)\n"
      "\n"
      "Tudo começa em 0. Um slot fora de 0..7 para o programa com erro.\n"
      "\n"
      "Ideia: um número em recall(0) pode dizer em que \"estado\" o rato está (buscando, voltando, fugindo). Cada turno o rato olha o estado, age, e decide o próximo. Isso tem nome: máquina de estados.",
      "The program starts from scratch every turn: local variables vanish when the function returns. For a rat to remember something (a target, a phase, a detour direction), the colony keeps 8 integers per rat:\n"
      "\n"
      "int recall(int slot)            slot from 0 to 7\n"
      "void remember(int slot, int value)\n"
      "\n"
      "Everything starts at 0. A slot outside 0..7 stops the program with an error.\n"
      "\n"
      "Idea: a number in recall(0) can say which \"state\" the rat is in (searching, returning, fleeing). Each turn the rat looks at the state, acts, and picks the next one. That has a name: a state machine."}},
    {{"Eventos", "Events"},
     {"Se o projeto definir estas funções, o jogo as chama com o que aconteceu no turno anterior, ANTES de on_turn_started. A primeira ação pedida vale, então um evento pode passar na frente da rotina.\n"
      "\n"
      "void on_turn_started(void)               obrigatória\n"
      "void on_enemy_detected(int x, int y)\n"
      "void on_resource_depleted(int x, int y)\n"
      "void on_unit_damaged(int amount)\n"
      "void on_route_blocked(int dir)           parede ou outro rato no caminho\n"
      "void on_inventory_full(void)\n"
      "void on_turn_ended(void)                 depois do turno; ações são ignoradas\n"
      "\n"
      "Os parâmetros precisam bater: on_route_blocked(void) dá erro quando o jogo a chamar.",
      "If the project defines these functions, the game calls them with what happened in the last turn, BEFORE on_turn_started. The first action asked for counts, so an event can go ahead of the routine.\n"
      "\n"
      "void on_turn_started(void)               required\n"
      "void on_enemy_detected(int x, int y)\n"
      "void on_resource_depleted(int x, int y)\n"
      "void on_unit_damaged(int amount)\n"
      "void on_route_blocked(int dir)           a wall or another rat in the way\n"
      "void on_inventory_full(void)\n"
      "void on_turn_ended(void)                 after the turn; actions are ignored\n"
      "\n"
      "Parameters must match: on_route_blocked(void) is an error when the game calls it."}},
    {{"Regras e conflitos", "Rules and conflicts"},
     {"Ordem de cada turno:\n"
      "1. Pedidos impossíveis são recusados.\n"
      "2. Mordidas acontecem juntas, das posições do começo do turno. Quem cai não age.\n"
      "3. Movimentos: se vários querem a mesma célula, um vai, por uma prioridade que gira a cada turno; ninguém troca de lugar com outro; quem fica parado bloqueia quem queria a sua célula.\n"
      "4. Coleta: se o depósito tem menos bytes que coletores, a mesma prioridade giratória decide.\n"
      "5. Entregas; insetos ao lado do ninho comem bytes guardados.\n"
      "6. Novos insetos, visão, e o resultado.\n"
      "\n"
      "Insetos andam um turno sim, um não. Vão atrás do rato mais perto (até 5 passos), senão do ninho.",
      "Order of every turn:\n"
      "1. Impossible requests are refused.\n"
      "2. Bites land together, from the positions at the start of the turn. Whoever falls does not act.\n"
      "3. Moves: if several want the same cell, one goes, by a priority that rotates every turn; nobody swaps places; whoever stays put blocks whoever wanted its cell.\n"
      "4. Gathering: if a deposit has fewer bytes than gatherers, the same rotating priority decides.\n"
      "5. Deliveries; bugs next to the nest eat stored bytes.\n"
      "6. New bugs, vision, and the outcome.\n"
      "\n"
      "Bugs move every other turn. They go for the nearest rat (up to 5 steps), otherwise for the nest."}},
    {{"Worktree e arquivos", "Worktree and files"},
     {"O projeto começa com um arquivo, bot.c. Quando ele ficar grande, divida: funções em outros .c, protótipos num .h em include/.\n"
      "\n"
      "Cada .c é compilado sozinho: uma função precisa estar declarada (protótipo ou #include \"arquivo.h\") antes de ser chamada naquele arquivo. Depois o ligador junta tudo: chamar algo que nenhum arquivo define dá \"referência indefinida\"; definir duas vezes dá \"múltipla definição\".\n"
      "\n"
      "Arquivos em tests/ não entram na build. Na mesa, o terminal enxerga o mesmo projeto: ls, cd, tree, cat, mkdir, touch, rm, mv e build.\n"
      "O projeto é salvo com Ctrl+S, ao compilar e ao sair, com uma cópia de segurança.",
      "The project starts with one file, bot.c. When it grows, split it: functions in other .c files, prototypes in a .h under include/.\n"
      "\n"
      "Each .c is compiled on its own: a function must be declared (a prototype or #include \"file.h\") before it is called in that file. Then the linker joins everything: calling something no file defines gives \"undefined reference\"; defining it twice gives \"multiple definition\".\n"
      "\n"
      "Files under tests/ are left out of the build. On the desk, the terminal sees the same project: ls, cd, tree, cat, mkdir, touch, rm, mv and build.\n"
      "The project is saved with Ctrl+S, when building and when leaving, with a backup copy."}},
    {{"Limites e custo", "Limits and cost"},
     {"Cada rato tem 6000 passos da RatVM por turno, somando eventos e on_turn_started. Passar disso para o programa daquele rato, só naquele turno.\n"
      "\n"
      "O F3 mostra os passos de cada rato. Percorrer o mapa inteiro com dois for a cada turno custa caro; lembrar um alvo com remember custa quase nada. Código mais barato é um rato que pensa mais rápido, e a fase de otimização vai cobrar isso.\n"
      "\n"
      "Outros limites: 48 chamadas aninhadas, 64 variáveis por função, 8 KiB de variáveis globais (que recomeçam a cada turno), 32 arquivos por build, 16 KiB por arquivo.",
      "Each rat has 6000 RatVM steps per turn, counting events and on_turn_started. Going over stops that rat's program, for that turn only.\n"
      "\n"
      "F3 shows each rat's steps. Scanning the whole map with two for loops every turn is expensive; remembering a target with remember costs almost nothing. Cheaper code is a rat that thinks faster, and the optimisation trials will ask for it.\n"
      "\n"
      "Other limits: 48 nested calls, 64 variables per function, 8 KiB of globals (which start over every turn), 32 files per build, 16 KiB per file."}},
    {{"Quando o caminho reto falha", "When the straight path fails"},
     {"O exemplo anda primeiro no eixo x, depois no y. Com uma parede no meio, ele para, volta, para de novo. O problema tem várias saídas, e nenhuma é a única certa:\n"
      "\n"
      "- Contornar: quando o passo reto falha, escolher uma direção de desvio e mantê-la por alguns turnos (memória!).\n"
      "- Seguir a parede com uma mão, como num labirinto.\n"
      "- Explorar e lembrar por onde já passou.\n"
      "- Mais tarde, com arrays: busca em largura (BFS) a partir do alvo, que acha o caminho mais curto.\n"
      "\n"
      "Teste uma ideia, compare no F3 com a partida anterior, e fique com a que guarda mais bytes em menos turnos.",
      "The example walks along x first, then y. With a wall in between it stops, goes back, stops again. The problem has several ways out, and none is the only right one:\n"
      "\n"
      "- Go around: when the straight step fails, pick a detour direction and keep it for a few turns (memory!).\n"
      "- Follow the wall with one hand, as in a maze.\n"
      "- Explore and remember where it has been.\n"
      "- Later, with arrays: breadth-first search (BFS) from the target, which finds the shortest path.\n"
      "\n"
      "Try an idea, compare it in F3 with the previous match, and keep whichever stores more bytes in fewer turns."}},
    {{"Batalha de colônias", "Colony battles"},
     {"Na mesa, digite batalha; na Arena, tecle B. Duas colônias, em lados opostos de um mapa simétrico, com as mesmas regras, os mesmos bytes e a mesma névoa. Cada uma é dirigida por um programa em C.\n"
      "\n"
      "Vence quem derrubar o ninho rival (40 de vida). Se o tempo acabar, vence quem valer mais: bytes guardados + custo dos ratos de pé, das instalações prontas (vezes o nível) e das pesquisas.\n"
      "\n"
      "Mapas: 12 x 12, 32 x 32 e 64 x 64, em campo, cavernas ou ruínas. A seed repete o mapa.\n"
      "\n"
      "Adversários: quatro colônias do jogo, o seu próprio código que venceu por último, ou a colônia de outro jogo salvo neste computador. Para duas pessoas: cada uma escreve no seu save, e uma desafia o código da outra.\n"
      "\n"
      "No mapa: Z muda o zoom, F10 (ou Ctrl+0) abre o mapa na tela toda, V troca a visão (ameaças, vida e obras, o que o código vê), Tab segue outro rato, H volta no tempo com as setas. Terminada a batalha, o mapa perde a névoa e o H mostra o jogo do rival turno a turno.\n"
      "\n"
      "O relatório compara as duas colônias e a sua partida anterior. Passos VM/byte é o preço do seu código: quanto a RatVM trabalhou por byte ganho. Quem vence leva o código do rival, em rivais/.",
      "At the desk, type battle; in the Arena, press B. Two colonies, on opposite sides of a symmetric map, with the same rules, the same bytes and the same fog. Each is run by a program in C.\n"
      "\n"
      "Whoever brings the rival nest down (40 health) wins. If time runs out, whoever is worth more does: stored bytes + the cost of standing rats, of finished buildings (times the level) and of research.\n"
      "\n"
      "Maps: 12 x 12, 32 x 32 and 64 x 64, as plains, caves or ruins. The seed repeats the map.\n"
      "\n"
      "Opponents: four colonies of the game, your own code that won last, or the colony of another game saved on this computer. For two people: each writes in their own save, and one challenges the other's code.\n"
      "\n"
      "On the map: Z changes the zoom, F10 (or Ctrl+0) opens the map on the whole screen, V changes the view (threats, health and works, what the code sees), Tab follows another rat, H goes back in time with the arrows. Once the battle is over the fog lifts, and H shows the rival's game turn by turn.\n"
      "\n"
      "The report compares the two colonies and your match before. VM steps/byte is the price of your code: how hard the RatVM worked per byte earned. A winner takes the rival's code, in rivais/."}},
    {{"Colônia: obras e classes", "Colony: works and classes"},
     {"build(dir, TIPO) começa ou continua uma obra na célula ao lado. O preço sai do ninho no começo; depois cada turno de trabalho conta. Repetir sobre uma obra pronta sobe o nível (até 3; o preço é multiplicado pelo nível novo).\n"
      "\n"
      "STORE     8   armazém: drop() também entrega nele\n"
      "FARM     12   1 byte a cada 6, 4 ou 3 turnos; sustenta mais 3 ratos por nível\n"
      "TOWER    10   acerta o inimigo mais perto, a até 3 passos\n"
      "BARRACKS 10   permite e dá origem aos soldados\n"
      "LAB      14   permite pesquisar\n"
      "RADAR     8   enxerga 8 passos, mais 2 por nível\n"
      "FENCE     2   cerca: só atrapalha\n"
      "\n"
      "Classes, com preço, vida e carga:\n"
      "WORKER    6  5  3   faz de tudo\n"
      "SCOUT     5  3  1   enxerga 6 passos; não ataca\n"
      "SOLDIER  10  9  0   ataca com 3; só luta\n"
      "ENGINEER  8  4  2   constrói e conserta muito mais rápido\n"
      "CARRIER   8  4 10   leva muito; não ataca\n"
      "MEDIC     8  4  0   repair() num aliado cura 2 e tira o travamento\n"
      "\n"
      "Manutenção: a cada 20 turnos, 1 byte para cada 3 ratos ou instalações. Quem não paga perde vida.\n"
      "\n"
      "Pesquisa: CARTOGRAPHY 15 (libera route), BIG_CHEEKS 20 (carga +2), SHARP_TEETH 20 (soldado +1), FAST_CLOCK 25 (50% mais passos da VM).",
      "build(dir, KIND) starts or continues a work on the cell next to the rat. The price leaves the nest at the start; then every turn of work counts. Again on a finished one raises its level (up to 3; the price is multiplied by the new level).\n"
      "\n"
      "STORE     8   drop() delivers to it too\n"
      "FARM     12   1 byte every 6, 4 or 3 turns; feeds 3 more rats per level\n"
      "TOWER    10   hits the nearest enemy, up to 3 steps away\n"
      "BARRACKS 10   allows soldiers, who leave from it\n"
      "LAB      14   allows research\n"
      "RADAR     8   sees 8 steps, plus 2 per level\n"
      "FENCE     2   only gets in the way\n"
      "\n"
      "Classes, with price, health and load:\n"
      "WORKER    6  5  3   does everything\n"
      "SCOUT     5  3  1   sees 6 steps; does not attack\n"
      "SOLDIER  10  9  0   attacks with 3; only fights\n"
      "ENGINEER  8  4  2   builds and mends far faster\n"
      "CARRIER   8  4 10   carries a lot; does not attack\n"
      "MEDIC     8  4  0   repair() on an ally heals 2 and ends a hang\n"
      "\n"
      "Upkeep: every 20 turns, 1 byte for every 3 rats or buildings. Whoever cannot pay loses health.\n"
      "\n"
      "Research: CARTOGRAPHY 15 (opens route), BIG_CHEEKS 20 (load +2), SHARP_TEETH 20 (soldiers +1), FAST_CLOCK 25 (50% more VM steps)."}},
    {{"Colônia: o código", "Colony: the code"},
     {"void on_colony_turn(void)      uma vez por turno, antes dos ratos\n"
      "  recruit(CLASSE), research(PESQUISA)    a primeira ordem de cada vale\n"
      "void on_turn_started(void)     para cada rato, como sempre\n"
      "\n"
      "Perguntas:\n"
      "  my_kind()                    WORKER, SCOUT...\n"
      "  nearest_x(O_QUE) nearest_y(O_QUE)      CRUMBS, NEST, STORE, RIVAL_NEST, CORRUPT... ou -1\n"
      "  enemy_x() enemy_y()          o inimigo à vista mais perto, ou -1\n"
      "  building_at(x, y)            o tipo; negativo se for do rival; 0 se nada\n"
      "  work_left(x, y)              o que falta da obra\n"
      "  count(TIPO) price(TIPO)      quantos há; quanto custa\n"
      "  population() population_max()\n"
      "  nest_hp() debt() knows(PESQUISA)\n"
      "  route(x, y)                  a direção do caminho mais curto, ou -1 (exige CARTOGRAPHY)\n"
      "\n"
      "Mural da colônia, 32 inteiros que todos leem:\n"
      "  share(i, valor) shared(i)    i de 0 a 31\n"
      "\n"
      "Ações novas: build(dir, TIPO) e repair(dir).\n"
      "\n"
      "Ideia: no on_colony_turn decida o que falta e escreva no mural; nos ratos, leia o mural e aja. Assim ninguém escolhe o mesmo alvo.",
      "void on_colony_turn(void)      once a turn, before the rats\n"
      "  recruit(CLASS), research(SUBJECT)      the first order of each counts\n"
      "void on_turn_started(void)     for each rat, as always\n"
      "\n"
      "Questions:\n"
      "  my_kind()                    WORKER, SCOUT...\n"
      "  nearest_x(WHAT) nearest_y(WHAT)        CRUMBS, NEST, STORE, RIVAL_NEST, CORRUPT... or -1\n"
      "  enemy_x() enemy_y()          the nearest enemy in sight, or -1\n"
      "  building_at(x, y)            the kind; negative if it is the rival's; 0 if none\n"
      "  work_left(x, y)              what is left of the work\n"
      "  count(KIND) price(KIND)      how many there are; what one costs\n"
      "  population() population_max()\n"
      "  nest_hp() debt() knows(SUBJECT)\n"
      "  route(x, y)                  the way along the shortest path, or -1 (needs CARTOGRAPHY)\n"
      "\n"
      "The colony's board, 32 integers everyone reads:\n"
      "  share(i, value) shared(i)    i from 0 to 31\n"
      "\n"
      "New actions: build(dir, KIND) and repair(dir).\n"
      "\n"
      "Idea: in on_colony_turn decide what is missing and write it on the board; in the rats, read the board and act. Then no two choose the same target."}},
    {{"Falhas que ferem a colônia", "Faults that hurt the colony"},
     {"Na batalha, com Falhas em \"ferem a colônia\", um erro do programa vira um problema no mapa, para os dois lados:\n"
      "\n"
      "Laço sem fim: o rato trava e perde também o turno seguinte. Um MEDIC o solta.\n"
      "Escrita fora do limite: uma célula vizinha fica corrompida (%&). Ninguém passa por ela, e às vezes ela se espalha.\n"
      "Ponteiro inválido ou memória já liberada: a instalação mais perto perde 3 de vida; sem nenhuma, o rato perde 1.\n"
      "Vazamento (malloc sem free): cada bloco vira 1% de dívida, e todos os ratos pensam com menos passos.\n"
      "\n"
      "Consertar: corrija o código, F5, e mande alguém com repair(dir) limpar a célula, refazer a instalação ou, no ninho, abater a dívida (10% por vez).\n"
      "\n"
      "Sem essa opção, e nos campos da trilha, um erro só para o rato naquele turno. O F3 mostra a linha nos dois casos.",
      "In a battle, with Faults set to \"hurt the colony\", an error in the program becomes a problem on the map, for both sides:\n"
      "\n"
      "Endless loop: the rat hangs and loses the next turn too. A MEDIC frees it.\n"
      "Out-of-bounds write: a neighbouring cell is corrupted (%&). Nobody walks over it, and now and then it spreads.\n"
      "A bad pointer or memory already freed: the nearest building loses 3 health; without any, the rat loses 1.\n"
      "Leak (malloc without free): each block becomes 1% of debt, and every rat thinks with fewer steps.\n"
      "\n"
      "Mending: fix the code, F5, and send someone with repair(dir) to clean the cell, mend the building or, at the nest, pay the debt off (10% at a time).\n"
      "\n"
      "Without this option, and on the fields of the trail, an error only stops the rat for that turn. F3 shows the line in both cases."}},
};

#define PAGE_COUNT ((int)(sizeof pages / sizeof pages[0]))

int arena_doc_count(void)
{
    return PAGE_COUNT;
}

const char *arena_doc_title(int page)
{
    return page >= 0 && page < PAGE_COUNT ? pages[page].title[i18n_lang()] : "";
}

const char *arena_doc_body(int page)
{
    return page >= 0 && page < PAGE_COUNT ? pages[page].body[i18n_lang()] : "";
}
