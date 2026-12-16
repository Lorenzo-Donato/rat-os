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
      "Outros limites: 48 chamadas aninhadas, 64 variáveis por função, 32 arquivos por build, 16 KiB por arquivo.",
      "Each rat has 6000 RatVM steps per turn, counting events and on_turn_started. Going over stops that rat's program, for that turn only.\n"
      "\n"
      "F3 shows each rat's steps. Scanning the whole map with two for loops every turn is expensive; remembering a target with remember costs almost nothing. Cheaper code is a rat that thinks faster, and the optimisation trials will ask for it.\n"
      "\n"
      "Other limits: 48 nested calls, 64 variables per function, 32 files per build, 16 KiB per file."}},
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
