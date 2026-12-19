#include "scenes/arena/doc_pages.h"

#include <stdio.h>
#include <string.h>

#include "arena/bot.h"
#include "arena/word_help.h"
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
      "Modos (tecla M): manual resolve um turno por Espaço; semiautomático roda até algo acontecer (mordida, inimigo, erro, fim); autônomo vai até o fim. A seed fixa faz a mesma partida se repetir igual: mude o código, F5, Shift+R, e compare no F3.",
      "Every turn follows the same cycle:\n"
      "1. You look at the board (F1) and the events.\n"
      "2. You edit the program (F2) and build it (F5). F7 builds and plays a turn.\n"
      "3. The game calls your program once per rat, on the state at the start of the turn. The program only DECIDES: each rat asks for one action.\n"
      "4. The rules check every request and refuse what is impossible, saying why.\n"
      "5. Bites, moves, gathering and deliveries happen at the same time.\n"
      "6. The world changes and F1 shows the consequences; F3 shows what each rat decided.\n"
      "\n"
      "Modes (M key): manual resolves one turn per Space; semi-automatic runs until something happens (bite, enemy, error, end); autonomous runs to the end. The fixed seed makes the same match repeat exactly: change the code, F5, Shift+R, and compare in F3."}},
    {{"Ler o mundo", "Reading the world"},
     {"Consultas: não gastam ação, só passos da VM.\n"
      "  int my_id(void)   o número do rato; não muda\n"
      "  int my_x(void), my_y(void)   coluna e linha, desde 0\n"
      "  int my_hp(void), my_cargo(void), cargo_max(void)\n"
      "  int turn(void), map_width(void), map_height(void)\n"
      "  int nest_x(void), nest_y(void), stored(void), goal(void)\n"
      "\n"
      "int look(int x, int y): o que a colônia já viu da célula:\n"
      "  UNKNOWN -1   nunca vista\n"
      "  FLOOR 0   WALL 1   CRUMBS 2   NEST 3\n"
      "  BUILDING 4   CORRUPT 5   RIVAL_NEST 6\n"
      "  GROVE 7   HEAP 8\n"
      "Fora do mapa é WALL.\n"
      "\n"
      "int crumbs(int x, int y): bytes no depósito, se um rato o vê agora; -1 se ninguém vê, 0 se a célula não é depósito.\n"
      "int unit_at(int x, int y): ALLY (1), ENEMY (2) ou NOBODY (0), se visível agora; UNKNOWN (-1) se não.\n"
      "\n"
      "Névoa: um rato enxerga 3 passos (distância de Manhattan: |dx| + |dy|). O que ninguém viu é UNKNOWN, e o mapa lembra o que já foi visto. A visão \"o que o código vê\" (tecla V no F1) mostra o mapa exatamente como look() o devolve.",
      "Queries: they spend no action, only VM steps.\n"
      "  int my_id(void)   this rat's number; it never changes\n"
      "  int my_x(void), my_y(void)   column and row, from 0\n"
      "  int my_hp(void), my_cargo(void), cargo_max(void)\n"
      "  int turn(void), map_width(void), map_height(void)\n"
      "  int nest_x(void), nest_y(void), stored(void), goal(void)\n"
      "\n"
      "int look(int x, int y): what the colony has seen of the cell:\n"
      "  UNKNOWN -1   never seen\n"
      "  FLOOR 0   WALL 1   CRUMBS 2   NEST 3\n"
      "  BUILDING 4   CORRUPT 5   RIVAL_NEST 6\n"
      "  GROVE 7   HEAP 8\n"
      "Off the map it is WALL.\n"
      "\n"
      "int crumbs(int x, int y): bytes in the deposit, if a rat sees it now; -1 if nobody does, 0 if the cell is not a deposit.\n"
      "int unit_at(int x, int y): ALLY (1), ENEMY (2) or NOBODY (0), if visible now; UNKNOWN (-1) if not.\n"
      "\n"
      "Fog: a rat sees 3 steps (Manhattan distance: |dx| + |dy|). What nobody saw is UNKNOWN, and the map remembers what was seen. The \"what the code sees\" view (V key in F1) shows the map exactly as look() returns it."}},
    {{"Agir", "Acting"},
     {"Uma ação por rato por turno: vale a primeira. As outras são ignoradas, e o F3 conta quantas e onde. As ações abaixo são void: elas só REGISTRAM o pedido; quem confere é a simulação, e o F3 diz o motivo da recusa.\n"
      "\n"
      "# Direções\n"
      "  NORTH = 0  para cima: y - 1\n"
      "  EAST = 1   para a direita: x + 1\n"
      "  SOUTH = 2  para baixo: y + 1\n"
      "  WEST = 3   para a esquerda: x - 1\n"
      "my_x() e my_y() dão a coluna e a linha, a partir de 0 no canto de cima à esquerda.\n"
      "\n"
      "# As ações\n"
      "  void move(int dir)\n"
      "  void gather(int dir)\n"
      "  void drop(int dir)\n"
      "  void attack(int dir)\n"
      "move anda uma célula, se ela estiver livre. gather pega 1 byte do depósito vizinho. drop entrega a carga inteira ao ninho vizinho. attack morde quem está ao lado: o dano depende da classe, e my_kind() diz a sua.\n"
      "\n"
      "# Custo, nas batalhas\n"
      "Cada ação gasta fôlego: 1 para andar (2 com carga pesada; botas boas mudam isso), 2 para atacar ou cavar, e 1 para colher, construir, reparar, reforçar, desmontar, desarmar ou armar armadilha. Um turno parado devolve 4, e mais 8 ao lado da estalagem. Sem fôlego, a ação é recusada e o rato descansa. Nos campos da trilha não há fôlego.\n"
      "\n"
      "# Recusas comuns\n"
      "Parede ou fora do mapa em move; carga cheia ou nada no depósito em gather; nada para entregar ou ninho longe em drop; ninguém ao lado em attack; célula disputada por dois ratos; fôlego insuficiente.\n"
      "\n"
      "Exemplo: if (unit_at(my_x() + 1, my_y()) == ENEMY) { attack(EAST); } else { move(EAST); }\n"
      "\n"
      "Veja também: look, crumbs, unit_at, breath e steps_left.",
      "One action per rat per turn: the first counts. The others are ignored, and F3 counts how many and where. The actions below are void: they only RECORD the request; the simulation checks it, and F3 gives the reason for a refusal.\n"
      "\n"
      "# Directions\n"
      "  NORTH = 0  up: y - 1\n"
      "  EAST = 1   right: x + 1\n"
      "  SOUTH = 2  down: y + 1\n"
      "  WEST = 3   left: x - 1\n"
      "my_x() and my_y() give the column and the row, from 0 at the top left corner.\n"
      "\n"
      "# The actions\n"
      "  void move(int dir)\n"
      "  void gather(int dir)\n"
      "  void drop(int dir)\n"
      "  void attack(int dir)\n"
      "move walks one cell, if it is free. gather takes 1 byte from the neighbouring deposit. drop delivers the whole load to the neighbouring nest. attack bites whoever is next to it: the damage depends on the class, and my_kind() says yours.\n"
      "\n"
      "# Cost, in battles\n"
      "Every action spends breath: 1 to walk (2 with a heavy load; good boots change that), 2 to attack or dig, and 1 to gather, build, repair, reinforce, salvage, disarm or set a trap. An idle turn gives back 4, and 8 more beside an inn. Without breath, the action is refused and the rat rests. The trail fields have no breath.\n"
      "\n"
      "# Common refusals\n"
      "A wall or off the map in move; a full load or nothing in the deposit in gather; nothing to deliver or the nest far away in drop; nobody beside it in attack; a cell two rats want; not enough breath.\n"
      "\n"
      "Example: if (unit_at(my_x() + 1, my_y()) == ENEMY) { attack(EAST); } else { move(EAST); }\n"
      "\n"
      "See also: look, crumbs, unit_at, breath and steps_left."}},
    {{"Memória entre turnos", "Memory between turns"},
     {"O programa começa do zero a cada turno: as variáveis locais somem quando a função termina. Duas memórias duram entre turnos, e cada uma serve a um caso.\n"
      "\n"
      "# Deste rato: recall(i) e remember(i, valor)\n"
      "  int recall(int slot)\n"
      "  void remember(int slot, int value)\n"
      "8 inteiros por rato, de 0 a memory_slots() - 1: um caderno achado dá mais. Cada rato vê só os seus. Tudo começa em 0 e dura até o fim da partida. Guarde aqui um alvo, uma fase, um contador seu.\n"
      "\n"
      "# Da colônia: shared(i) e share(i, valor)\n"
      "  int shared(int slot)\n"
      "  void share(int slot, int value)\n"
      "256 inteiros que todos os ratos leem e escrevem, de 0 a 255. Um ARCHIVE pronto dá mais pedaços (grab e release). É o mural comum: combine por ele, e deixe para os outros o que um rato descobriu.\n"
      "\n"
      "Um índice fora da faixa para o programa com erro. Em on_colony_turn não há rato: remember não grava, e o mural é o lugar de todos.\n"
      "\n"
      "# Exemplos que crescem\n"
      "  remember(0, recall(0) + 1); // conta\n"
      "  if (recall(1) == 0) { move(EAST); }\n"
      "  else { move(WEST); } // volta\n"
      "  share(0, nest_x()); // o ninho\n"
      "  int alvo = shared(0); // todos leem\n"
      "\n"
      "# A mesma pilha, dois lugares\n"
      "Na missão Válvulas em ordem ela é um vetor e um contador do próprio rato:\n"
      "  int pilha[20];\n"
      "  int topo = 0;\n"
      "Na lição O fio do caminho, a mesma pilha vive no mural:\n"
      "  shared(0) = topo;     // o topo\n"
      "  shared(topo) = passo; // o valor\n"
      "Empilhar e desempilhar não mudam: guarde no fim e some 1 do topo, ou leia o topo e some 1. Muda só onde os números moram - e o mural sobrevive quando outro rato assume.\n"
      "\n"
      "# Ideias\n"
      "- Contador: remember(0, recall(0) + 1).\n"
      "- Estado: recall(0) guarda a fase; if/else escolhe a próxima.\n"
      "- Pilha: um topo em recall(0), os valores no mural; topo++ e topo--.\n"
      "- Fila: inicio e fim no mural, e a fila entre eles.\n"
      "- Caminho: o mural anota as casas por onde o rato passou.\n"
      "- Tarefas: share(my_id(), alvo) dá um alvo a cada rato.\n"
      "- Coordenação: share(0, turn()) mostra quem agiu por último.\n"
      "- Mapa: shared(casa) lembra o que algum rato já viu.",
      "The program starts from scratch every turn: local variables vanish when the function returns. Two memories last between turns, each for its own job.\n"
      "\n"
      "# This rat's: recall(i) and remember(i, value)\n"
      "  int recall(int slot)\n"
      "  void remember(int slot, int value)\n"
      "8 integers per rat, from 0 to memory_slots() - 1: a notebook found gives more. Each rat sees only its own. Everything starts at 0 and lasts until the match ends. Keep here a target, a phase, a counter of yours.\n"
      "\n"
      "# The colony's: shared(i) and share(i, value)\n"
      "  int shared(int slot)\n"
      "  void share(int slot, int value)\n"
      "256 integers every rat reads and writes, from 0 to 255. A finished ARCHIVE gives more pieces (grab and release). It is the common board: agree through it, and leave for the others what a rat found out.\n"
      "\n"
      "An index out of range stops the program with an error. In on_colony_turn there is no rat: remember writes nothing, and the board is everyone's place.\n"
      "\n"
      "# Examples that grow\n"
      "  remember(0, recall(0) + 1); // counts\n"
      "  if (recall(1) == 0) { move(EAST); }\n"
      "  else { move(WEST); } // back\n"
      "  share(0, nest_x()); // the nest\n"
      "  int target = shared(0); // all read\n"
      "\n"
      "# The same stack, two places\n"
      "In the mission Válvulas em ordem it is an array and a counter of the rat itself:\n"
      "  int stack[20];\n"
      "  int top = 0;\n"
      "In the lesson O fio do caminho, the same stack lives on the board:\n"
      "  shared(0) = top;     // the top\n"
      "  shared(top) = step;  // the value\n"
      "Pushing and popping do not change: keep it at the end and take 1 off the top, or read the top and take 1 off. Only where the numbers live changes - and the board survives when another rat takes over.\n"
      "\n"
      "# Ideas\n"
      "- Counter: remember(0, recall(0) + 1).\n"
      "- State: recall(0) keeps the phase; if/else picks the next.\n"
      "- Stack: a top in recall(0), the values on the board; top++ and top--.\n"
      "- Queue: start and end on the board, and the queue between them.\n"
      "- Path: the board notes the tiles the rat went through.\n"
      "- Tasks: share(my_id(), target) gives each rat a target.\n"
      "- Coordination: share(0, turn()) shows who acted last.\n"
      "- Map: shared(tile) remembers what some rat has seen."}},
    {{"As funções on_", "The functions named on_"},
     {"Aqui não há main: quem chama o seu código é o jogo. As funções que ele chama começam com on_, \"quando\" em inglês: on_turn_started é \"quando o turno começou\". Você escreve, ele chama na hora certa. O nome técnico é callback.\n"
      "\n"
      "A ordem de um turno:\n"
      "  on_round_started(int event)    a rodada virou *\n"
      "  on_rat_lost(int x, int y)      um rato caiu *\n"
      "  on_work_lost(int kind, int x, int y)   uma obra caiu *\n"
      "  on_nest_hit(int left)          o ninho foi atacado *\n"
      "  on_hungry(int missing)         faltaram bytes à colônia *\n"
      "  on_enemy_spell(int spell)      a rival lançou um feitiço *\n"
      "  on_item_found(int x, int y, int item)  peça nova à vista *\n"
      "  int on_item(int item, int grade)  a nota de uma peça; *\n"
      "                                 responda com return\n"
      "  on_colony_turn(void)           uma vez, pela colônia *\n"
      "  on_craft(int *piece, int n)    peça na bancada *\n"
      "(*) só na batalha. Depois, para cada rato, os avisos do turno passado:\n"
      "  on_enemy_detected(int x, int y)\n"
      "  on_resource_depleted(int x, int y)\n"
      "  on_unit_damaged(int amount)\n"
      "  on_route_blocked(int dir)      parede ou rato no caminho\n"
      "  on_inventory_full(void)\n"
      "E enfim:\n"
      "  on_turn_started(void)          obrigatória: o rato age\n"
      "  on_turn_ended(void)            depois; ações não valem\n"
      "\n"
      "A primeira ação pedida vale: um aviso pode passar na frente da rotina. Todas são void, e o nome e os parâmetros têm de bater. on_turn_start, sem o ed, é uma função sua que ninguém chama. Digite on_ no editor e ele completa.",
      "There is no main here: the game calls your code. The functions it calls begin with on_, as in \"on this happening\": on_turn_started means \"when the turn started\". You write it, and the game calls it at the right time. The technical name is callback.\n"
      "\n"
      "The order of a turn:\n"
      "  on_round_started(int event)    the round turned *\n"
      "  on_rat_lost(int x, int y)      a rat fell *\n"
      "  on_work_lost(int kind, int x, int y)   a work fell *\n"
      "  on_nest_hit(int left)          the nest was attacked *\n"
      "  on_hungry(int missing)         too few bytes for upkeep *\n"
      "  on_enemy_spell(int spell)      the rival cast a spell *\n"
      "  on_item_found(int x, int y, int item)  a new item in sight *\n"
      "  int on_item(int item, int grade)  the note of an item; *\n"
      "                                 answer with return\n"
      "  on_colony_turn(void)           once, for the colony *\n"
      "  on_craft(int *piece, int n)    a piece on the bench *\n"
      "(*) battles only. Then, for each rat, the notices of the last turn:\n"
      "  on_enemy_detected(int x, int y)\n"
      "  on_resource_depleted(int x, int y)\n"
      "  on_unit_damaged(int amount)\n"
      "  on_route_blocked(int dir)      a wall or a rat in the way\n"
      "  on_inventory_full(void)\n"
      "And at last:\n"
      "  on_turn_started(void)          required: the rat acts\n"
      "  on_turn_ended(void)            after; actions do not count\n"
      "\n"
      "The first action asked for counts: a notice can go ahead of the routine. All are void, and the name and the parameters must match. on_turn_start, without the ed, is a function of yours that nobody calls. Type on_ in the editor and it completes the rest."}},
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
      "Para marcar setores com bits, use unsigned setores = 0u. setores |= 1u << 2 marca o setor 2. Use índices de 0 a 31.\n"
      "Arquivos em tests/ não entram na build: são os seus testes. Na mesa, o terminal enxerga o mesmo projeto: ls, cd, tree, cat, mkdir, touch, rm, mv e build.\n"
      "O projeto é salvo com Ctrl+S, ao compilar e ao sair, com uma cópia de segurança.",
      "The project starts with one file, bot.c. When it grows, split it: functions in other .c files, prototypes in a .h under include/.\n"
      "\n"
      "Each .c is compiled on its own: a function must be declared (a prototype or #include \"file.h\") before it is called in that file. Then the linker joins everything: calling something no file defines gives \"undefined reference\"; defining it twice gives \"multiple definition\".\n"
      "\n"
      "To flag sectors with bits, use unsigned sectors = 0u. sectors |= 1u << 2 marks sector 2. Use indices 0 through 31.\n"
      "Files under tests/ are left out of the build: they are your tests. On the desk, the terminal sees the same project: ls, cd, tree, cat, mkdir, touch, rm, mv and build.\n"
      "The project is saved with Ctrl+S, when building and when leaving, with a backup copy."}},
    {{"Testes, paradas e versões", "Tests, stops and versions"},
     {"TESTES. Crie a pasta tests/ e nela um arquivo, tests/bot.c. Cada função void test_algo(void) é um teste:\n"
      "\n"
      "void on_turn_started(void);\n"
      "\n"
      "void test_desvia(void) {\n"
      "    put_tile(6, 5, WALL);\n"
      "    on_turn_started();\n"
      "    expect(asked() == MOVE);\n"
      "    expect(asked_dir() != EAST);\n"
      "}\n"
      "\n"
      "Ctrl+R no F2 (ou test no terminal) roda todos e abre a linha do primeiro que falhar. Cada teste começa numa sala vazia de 12 x 12, com o ninho em (1, 1) e um rato em (5, 5).\n"
      "\n"
      "put_tile(x, y, WALL)      FLOOR ou WALL\n"
      "put_crumbs(x, y, bytes)   um depósito\n"
      "put_rat(x, y, carga)      onde o rato está e o que leva\n"
      "put_enemy(x, y)           um inseto\n"
      "asked()  asked_dir()      o que o rato pediu: NOTHING, MOVE, GATHER, DROP, ATTACK, BUILD, REPAIR\n"
      "play_turn()               faz o pedido, e o turno passa\n"
      "expect(condição)\n"
      "expect_equal(veio, devia)\n"
      "\n"
      "PONTOS DE PARADA. Ctrl+B no F2 marca a linha do cursor. A partida para no fim do turno em que um rato passar por ela, e o F3 abre nesse passo, com as variáveis. Para parar só num caso, marque uma linha dentro de um if.\n"
      "\n"
      "O QUE PARA O SEMIAUTOMÁTICO. No F1, com o modo semiautomático, 1 a 6 ligam e desligam cada motivo.\n"
      "\n"
      "RATMONITOR. O F3 tem oito abas, uma pergunta para cada: 1 Tropas, 2 Inventário, 3 Economia, 4 Tático, 5 Profiler, 6 Eventos, 7 Perdas, 8 Analytics. Enter leva da linha escolhida ao código, ao rato ou ao turno no replay. Só aparece o que foi medido e, da rival, o que a colônia enxerga.\n"
      "CUSTO. P no F3 soma os passos da colônia no último turno por função, e mostra a linha mais cara de cada uma. É por ali que vale a pena otimizar.\n"
      "\n"
      "AÇÕES PERDIDAS. A no F3 junta os turnos que os ratos perderam por motivo e por linha do código, na partida, na rodada ou nos últimos 10 turnos. Enter abre a linha; R abre o replay no turno em que aconteceu.\n"
      "\n"
      "VERSÕES. No terminal: commit o que mudou guarda uma versão do projeto; log mostra as guardadas; diff 2 compara com a 2; restore 2 volta para ela, guardando antes o que havia.\n"
      "\n"
      "TROCAS. export nome escreve o projeto em trocas/nome.wt, na pasta de dados do jogo. Mande o arquivo para alguém: com import nome ele vira o projeto, e com desafiar nome, o próximo rival.",
      "TESTS. Create the folder tests/ and a file in it, tests/bot.c. Each function void test_something(void) is a test:\n"
      "\n"
      "void on_turn_started(void);\n"
      "\n"
      "void test_detour(void) {\n"
      "    put_tile(6, 5, WALL);\n"
      "    on_turn_started();\n"
      "    expect(asked() == MOVE);\n"
      "    expect(asked_dir() != EAST);\n"
      "}\n"
      "\n"
      "Ctrl+R in F2 (or test in the terminal) runs them all and opens the line of the first that fails. Each test starts in an empty 12 x 12 room, with the nest at (1, 1) and a rat at (5, 5).\n"
      "\n"
      "put_tile(x, y, WALL)      FLOOR or WALL\n"
      "put_crumbs(x, y, bytes)   a deposit\n"
      "put_rat(x, y, cargo)      where the rat is and what it carries\n"
      "put_enemy(x, y)           a bug\n"
      "asked()  asked_dir()      what the rat asked for: NOTHING, MOVE, GATHER, DROP, ATTACK, BUILD, REPAIR\n"
      "play_turn()               does what was asked, and the turn goes by\n"
      "expect(condition)\n"
      "expect_equal(got, want)\n"
      "\n"
      "BREAKPOINTS. Ctrl+B in F2 marks the cursor's line. The match stops at the end of the turn in which a rat runs it, and F3 opens at that step, with the variables. To stop only in one case, mark a line inside an if.\n"
      "\n"
      "WHAT STOPS SEMI-AUTOMATIC. In F1, in semi-automatic mode, 1 to 6 switch each reason on and off.\n"
      "\n"
      "RATMONITOR. F3 has eight tabs, a question to each: 1 Troops, 2 Inventory, 3 Economy, 4 Tactics, 5 Profiler, 6 Events, 7 Losses, 8 Analytics. Enter goes from the chosen row to the code, to the rat or to the turn in the replay. Only what was measured is shown and, of the rival, what the colony sees.\n"
      "COST. P in F3 adds up the colony's steps in the last turn by function, and shows the costliest line of each. That is where optimising pays off.\n"
      "\n"
      "LOST ACTIONS. A in F3 gathers the turns the rats lost by reason and by line of code, in the match, in the round or in the last 10 turns. Enter opens the line; R opens the replay at the turn when it happened.\n"
      "\n"
      "VERSIONS. In the terminal: commit what changed keeps a version of the project; log shows the ones kept; diff 2 compares with number 2; restore 2 goes back to it, keeping what was there first.\n"
      "\n"
      "TRADING. export name writes the project to trocas/name.wt, in the game's data folder. Send the file to someone: import name makes it the project, and challenge name makes it the next rival."}},
    {{"Limites e custo", "Limits and cost"},
     {"Cada rato tem 6000 passos da RatVM por turno, somando eventos e on_turn_started. Passar disso para o programa daquele rato, só naquele turno.\n"
      "\n"
      "O F3 mostra os passos de cada rato. Percorrer o mapa inteiro com dois for a cada turno custa caro; lembrar um alvo com remember custa quase nada. Nas batalhas, quem pensou menos age primeiro, e quem pensa demais esquenta: heat() chega a 100 e o rato perde um turno. Uma colônia que pensa pouco ganha carga e bytes.\n"
      "\n"
      "Outros limites: 48 chamadas aninhadas, 64 variáveis por função, 8 KiB de variáveis globais (que recomeçam a cada turno), 32 arquivos por build, 16 KiB por arquivo.",
      "Each rat has 6000 RatVM steps per turn, counting events and on_turn_started. Going over stops that rat's program, for that turn only.\n"
      "\n"
      "F3 shows each rat's steps. Scanning the whole map with two for loops every turn is expensive; remembering a target with remember costs almost nothing. In battles, whoever thought less acts first, and whoever thinks too much overheats: heat() reaches 100 and the rat loses a turn. A colony that thinks little earns charge and bytes.\n"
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
    {{"Run: programar na partida", "Runs: code as you play"},
     {"Na mesa, digite batalha; na Arena, tecle B. Uma run tem cinco rodadas. A cada virada o jogo para, e só segue quando você mandar.\n"
      "\n"
      "A CARTA. Um módulo entre os três sorteados. Ele libera palavras, traz um pouco de material e abre um arquivo. As palavras de um módulo que a colônia não tem não compilam, e o erro diz de qual módulo são.\n"
      "\n"
      "  on_colony_turn()    uma vez por turno, para a colônia\n"
      "  on_task()           cada rato, primeiro: a tarefa da rodada\n"
      "  on_walls(), ...     quem não agiu: a função de cada módulo\n"
      "  on_turn_started()   quem ainda não agiu: o dia a dia\n"
      "\n"
      "O primeiro que pede uma ação encerra o turno daquele rato. Para deixar o rato parado de propósito, stay().\n"
      "\n"
      "A TAREFA. A regra aparece em palavras e muda de run para run. Na Peneira, na Sequência, no Relógio, no Cofre e na Encomenda há marcas no chão:\n"
      "  marks()             quantas marcas há\n"
      "  mark_x(i) mark_y(i) onde fica a marca i\n"
      "  mark_value(i)       o número dela\n"
      "  mark_done(i)        acesa, ou quanto já recebeu\n"
      "  mark_taken(i)       há um rato nosso em cima dela?\n"
      "  press()             aperta a marca em que o rato está\n"
      "\n"
      "O ENSAIO. E roda até 30 turnos numa cópia, com o código de agora, e volta. Iniciante: 3 por rodada; intermediário: 2; avançado: 1; purista: nenhum.\n"
      "\n"
      "O FIM. Vence o ninho que sobrar ou, no último turno, quem valer mais. Cada selo vale 10 pontos.",
      "At the desk, type battle; in the Arena, press B. A run has five rounds. At each turn of a round the game stops, and goes on only when you say so.\n"
      "\n"
      "THE CARD. One module out of three drawn. It unlocks words, brings some material and opens a file. The words of a module the colony does not have will not build, and the error says which module they belong to.\n"
      "\n"
      "  on_colony_turn()    once a turn, for the colony\n"
      "  on_task()           each rat, first: the round's task\n"
      "  on_walls(), ...     who has not acted: a module's function\n"
      "  on_turn_started()   who still has not: everyday work\n"
      "\n"
      "The first to ask for an action ends that rat's turn. To leave a rat still on purpose, stay().\n"
      "\n"
      "THE TASK. The rule comes in words and changes from run to run. In Sieve, Sequence, Clock, Vault and Supply there are marks on the floor:\n"
      "  marks()             how many marks there are\n"
      "  mark_x(i) mark_y(i) where mark i is\n"
      "  mark_value(i)       its number\n"
      "  mark_done(i)        lit, or how much it has been given\n"
      "  mark_taken(i)       is there a rat of ours on it?\n"
      "  press()             presses the mark the rat stands on\n"
      "\n"
      "THE REHEARSAL. E plays up to 30 turns on a copy, with the code as it is, and comes back. Beginner: 3 a round; intermediate: 2; advanced: 1; purist: none.\n"
      "\n"
      "THE END. The nest left standing wins or, at the last turn, whoever is worth more. Each seal is worth 10 points."}},
    {{"Batalha: modo livre", "Battles: free mode"},
     {"Na mesa, digite batalha; na Arena, tecle B. Duas colônias, em lados opostos de um mapa simétrico, com as mesmas regras, os mesmos bytes e a mesma névoa. Cada uma é dirigida por um programa em C.\n"
      "\n"
      "Na Arena, uma colônia só treina contra o mapa. Aqui vale o jogo inteiro, e há quatro jeitos de vencer:\n"
      "- força: derrube o ninho rival (40 de vida);\n"
      "- monumento: erga um MONUMENT e mantenha-o de pé por 30 turnos;\n"
      "- conhecimento: as 4 pesquisas e peças finas de 3 tipos;\n"
      "- valor: no fim do tempo, quem valer mais. Contam metade dos bytes, os ratos de pé, as obras prontas (vezes o nível) e as pesquisas.\n"
      "\n"
      "Mapas: 12 x 12, 32 x 32 e 64 x 64, em campo, cavernas ou ruínas. A seed repete o mapa.\n"
      "\n"
      "Adversários: quatro colônias do jogo, o seu código que venceu por último, uma versão anterior dele, ou a colônia de outro jogo salvo neste computador. Para duas pessoas: cada uma escreve no seu save, e uma desafia o código da outra.\n"
      "\n"
      "No mapa: Z muda o zoom, F10 (ou Ctrl+0) abre o mapa na tela toda, V troca a visão (ameaças, vida e obras, o que o código vê), Tab segue outro rato, H volta no tempo: ← → andam um turno, ↑ ↓ vão de um momento importante a outro, R retoma a rodada com o código de agora. Terminada a batalha, o mapa perde a névoa, e o replay mostra a curva das duas colônias e o que pesou em cada rodada.\n"
      "\n"
      "O relatório compara as duas colônias e a sua partida anterior. Passos VM/byte é o preço do seu código: quanto a RatVM trabalhou por byte ganho. Quem vence leva o código do rival, em rivais/.",
      "At the desk, type battle; in the Arena, press B. Two colonies, on opposite sides of a symmetric map, with the same rules, the same bytes and the same fog. Each is run by a program in C.\n"
      "\n"
      "In the Arena a single colony trains against the map. Here it is the whole game, with four ways to win:\n"
      "- force: bring the rival nest down (40 health);\n"
      "- monument: raise a MONUMENT and keep it standing for 30 turns;\n"
      "- knowledge: the 4 subjects and fine pieces of 3 kinds;\n"
      "- worth: when time runs out, whoever is worth more. Half of the bytes, standing rats, finished works (times the level) and research count.\n"
      "\n"
      "Maps: 12 x 12, 32 x 32 and 64 x 64, as plains, caves or ruins. The seed repeats the map.\n"
      "\n"
      "Opponents: four colonies of the game, your own code that won last, an earlier version of it, or the colony of another game saved on this computer. For two people: each writes in their own save, and one challenges the other's code.\n"
      "\n"
      "On the map: Z changes the zoom, F10 (or Ctrl+0) opens the map on the whole screen, V changes the view (threats, health and works, what the code sees), Tab follows another rat, H goes back in time: ← → step a turn, ↑ ↓ go from one important moment to another, R takes the round up again with the code as it is now. Once the battle is over the fog lifts, and the replay shows the curve of both colonies and what weighed in each round.\n"
      "\n"
      "The report compares the two colonies and your match before. VM steps/byte is the price of your code: how hard the RatVM worked per byte earned. A winner takes the rival's code, in rivais/."}},
    {{"Conquista, aliado e liga", "Conquest, ally and league"},
     {"Na tela da batalha (tecla B), a primeira linha troca entre run, conquista e modo livre. Aliado e liga são do modo livre.\n"
      "\n"
      "CONQUISTA. Oito setores em fila, da Copa ao Setor 7, cada um uma run, com mapa, terreno e rival próprios. A cada vitória a colônia leva para o próximo um quarto dos bytes guardados (no mínimo 4, no máximo 20) e tudo o que pesquisou. A partir do segundo, as rivais também trazem bytes e pesquisas. Uma derrota não tira nada de você, e custa à colônia do setor um quarto do que ela trazia (menos no purista): o mesmo setor espera, e Espaço tenta de novo. O progresso fica no save.\n"
      "\n"
      "ALIADO. Dois programas na mesma colônia. Os ratos se alternam entre eles, e on_colony_turn roda um turno de cada. O ninho, os bytes, a névoa e o mural são dos dois: combinem com share() e shared(). O aliado pode ser uma colônia do jogo, o seu código que venceu por último ou o de outro jogo salvo. Vitória com aliado não vale recorde.\n"
      "\n"
      "LIGA. A tecla L joga o seu programa contra todos os adversários, no mapa e no terreno escolhidos, e mostra o valor das duas colônias, os turnos e o custo. Serve para saber se uma mudança melhorou o programa ou só venceu um rival. A tecla V faz o mesmo contra as suas versões anteriores: cada batalha guarda uma, e commit também.\n"
      "\n"
      "BANCADA. A tecla C compara o programa de agora com outro seu em 8 a 64 mapas, com a mesma seed para os dois. Mostra vitórias, vantagem média, do meio, pior e melhor, turnos perdidos e custo, e diz se a diferença é maior do que a sorte explicaria. Enter joga no mapa escolhido.\n"
      "\n"
      "O MESMO MAPA PARA OS DOIS. Uma metade é a outra de cabeça para baixo, e os empates de nearest_x e route também são espelhados. Medido com o mesmo programa nos dois lados, cada canto vence perto de metade das partidas.",
      "On the battle screen (B), the first row changes between run, conquest and free mode. Ally and league belong to free mode.\n"
      "\n"
      "CONQUEST. Eight sectors in a row, from the Pantry to Sector 7, each a run, with its own map, terrain and rival. With each win the colony takes to the next one a quarter of its stored bytes (4 at least, 20 at most) and all it researched. From the second on, rivals bring bytes and research too. A defeat takes nothing from you, and costs the sector's colony a quarter of what it brought (except for a purist): the same sector waits, and Space tries again. Progress stays in the save.\n"
      "\n"
      "ALLY. Two programs in one colony. Rats alternate between them, and on_colony_turn runs one turn of each. The nest, the bytes, the fog and the board belong to both: agree through share() and shared(). The ally can be one of the game's colonies, your own code that won last or another saved game's. A win with an ally sets no record.\n"
      "\n"
      "LEAGUE. L plays your program against every opponent, on the chosen map and terrain, and shows what both colonies were worth, the turns and the cost. It tells whether a change made the program better or only beat one rival. V does the same against your earlier versions: every battle keeps one, and so does commit.\n"
      "\n"
      "BENCH. The C key compares the program as it is now with another of yours on 8 to 64 maps, with the same seed for both. It shows wins, the average, middle, worst and best lead, lost turns and cost, and says whether the difference is more than luck would explain. Enter plays the chosen map.\n"
      "\n"
      "THE SAME MAP FOR BOTH. One half is the other turned around, and ties in nearest_x and route are mirrored too. Measured with the same program on both sides, each corner wins close to half of the matches."}},
    {{"Obras e materiais", "Works and materials"},
     {"build(dir, TIPO) começa ou continua uma obra ao lado. O preço sai do ninho no começo: bytes, madeira, pedra e sucata. Sobre uma obra pronta, sobe o nível (até 3, pelo preço vezes o nível). Cada obra de um tipo encarece a próxima igual em 1/4.\n"
      "\n"
      "              b  m  p  s\n"
      "  STORE       5  3  .  .   drop() entrega nele também\n"
      "  FARM        8  4  .  .   rende bytes; +3 ratos por nível\n"
      "  TOWER       5  .  5  .   acerta inimigos a até 3 casas\n"
      "  BARRACKS    5  3  2  .   para SOLDIER e SLINGER\n"
      "  LAB         9  .  3  2   permite pesquisar\n"
      "  RADAR       5  1  .  2   enxerga 8 casas, +2 por nível\n"
      "  FENCE       1  1  .  .   só atrapalha\n"
      "  PIPE        1  .  .  1   entrega de longe, menos 1 byte\n"
      "  INN         5  4  1  .   descanso, +2 ratos, abriga do frio\n"
      "  KITCHEN     5  3  1  .   1 byte vira 20 de fôlego\n"
      "  CLINIC      6  2  2  .   cura e esfria\n"
      "  WORKSHOP    5  3  2  2   faz peças: craft()\n"
      "  ARCHIVE     5  2  .  3   memória que dura: grab()\n"
      "  MONUMENT   22 12 14  8   de pé por 30 turnos, vence\n"
      "\n"
      "Madeira vem dos bosques (♣), pedra de dig() nas paredes, sucata dos montes (≡) e dos rivais caídos. Um rato leva um material por vez. salvage(dir) desmonta uma obra e devolve metade do material.\n"
      "\n"
      "Manutenção: a cada 20 turnos, 1 byte para cada 3 ratos ou obras. Quem não paga perde vida.",
      "build(dir, KIND) starts or continues a work next to the rat. The price leaves the nest at the start: bytes, wood, stone and scrap. On a finished work it raises the level (up to 3, for the price times the level). Each work of a kind makes the next of the same 1/4 dearer.\n"
      "\n"
      "              b  w  s  c   (c is scrap)\n"
      "  STORE       5  3  .  .   drop() delivers to it too\n"
      "  FARM        8  4  .  .   yields bytes; +3 rats per level\n"
      "  TOWER       5  .  5  .   hits enemies up to 3 cells away\n"
      "  BARRACKS    5  3  2  .   for SOLDIER and SLINGER\n"
      "  LAB         9  .  3  2   allows research\n"
      "  RADAR       5  1  .  2   sees 8 cells, +2 per level\n"
      "  FENCE       1  1  .  .   only gets in the way\n"
      "  PIPE        1  .  .  1   delivers from afar, less 1 byte\n"
      "  INN         5  4  1  .   rest, +2 rats, shelters from cold\n"
      "  KITCHEN     5  3  1  .   1 byte becomes 20 breath\n"
      "  CLINIC      6  2  2  .   heals and cools\n"
      "  WORKSHOP    5  3  2  2   makes pieces: craft()\n"
      "  ARCHIVE     5  2  .  3   memory that lasts: grab()\n"
      "  MONUMENT   22 12 14  8   standing for 30 turns, it wins\n"
      "\n"
      "Wood comes from groves (♣), stone from dig() in walls, scrap from heaps (≡) and fallen rivals. A rat carries one material at a time. salvage(dir) takes a work apart and gives half of the material back.\n"
      "\n"
      "Upkeep: every 20 turns, 1 byte for every 3 rats or works. Whoever cannot pay loses health."}},
    {{"Ratos: classes e fôlego", "Rats: classes and breath"},
     {"              preço vida carga fôlego\n"
      "  WORKER        6    5    3    40   faz tudo; aprende: train()\n"
      "  SCOUT         5    3    1    70   enxerga 6 casas\n"
      "  SOLDIER      10    9    0    40   ataca com 3\n"
      "  SLINGER       9    4    0    32   ataca com 2, a até 3 casas\n"
      "  ENGINEER      8    4    2    36   constrói rápido, por menos\n"
      "  CARRIER       8    4   10    50   leva muito\n"
      "  MEDIC         8    4    0    40   repair() cura aliados\n"
      "  MINER         8    6    6    50   derruba parede num turno\n"
      "SLINGER atira em linha reta e pede mais 1 de pedra; MINER, 1 de sucata.\n"
      "\n"
      "FÔLEGO. move e gather gastam 1; attack e dig, 2. Com carga pesada, move gasta 2. Sem fôlego, a ação é recusada e o rato descansa. Um turno parado devolve 4; entregar no ninho, 10; ao lado de uma INN, 12. breath() diz quanto resta.\n"
      "\n"
      "PEÇAS. craft(PEÇA), com uma WORKSHOP pronta; depois equip(dir, PEÇA) ao lado do ninho. BAG leva mais, BLADE ataca mais, ARMOR protege, BOOTS andam sem peso, LAMP vê mais. Se on_craft deixar as partes da menor para a maior, a peça sai fina: vale até o triplo. Cada 500 passos ordenando custam um turno.\n"
      "\n"
      "VOCAÇÃO. adopt(), uma vez só, até o turno 15: FORESTERS, MASONS, TINKERS, SCHOLARS ou RAIDERS. Cada uma dá uma vantagem e cobra outra.\n"
      "\n"
      "PESQUISA. CARTOGRAPHY 15 (libera route), BIG_CHEEKS 20 (carga +2), SHARP_TEETH 20 (soldado +1), FAST_CLOCK 25 (50% mais passos).",
      "              price life load breath\n"
      "  WORKER        6    5    3    40   does it all; train()\n"
      "  SCOUT         5    3    1    70   sees 6 cells\n"
      "  SOLDIER      10    9    0    40   attacks with 3\n"
      "  SLINGER       9    4    0    32   attacks with 2, from afar\n"
      "  ENGINEER      8    4    2    36   builds fast, for less\n"
      "  CARRIER       8    4   10    50   carries a lot\n"
      "  MEDIC         8    4    0    40   repair() heals allies\n"
      "  MINER         8    6    6    50   one turn per wall\n"
      "SLINGER shoots in a straight line and takes 1 stone more; MINER, 1 scrap.\n"
      "\n"
      "BREATH. move and gather spend 1; attack and dig, 2. With a heavy load, move spends 2. Out of breath, the action is refused and the rat rests. A turn standing still gives 4 back; delivering to the nest, 10; beside an INN, 12. breath() tells what is left.\n"
      "\n"
      "PIECES. craft(PIECE), with a finished WORKSHOP; then equip(dir, PIECE) beside the nest. BAG carries more, BLADE hits harder, ARMOR protects, BOOTS ignore weight, LAMP sees farther. If on_craft leaves the parts from smallest to largest, the piece comes out fine: worth up to three times as much. Every 500 steps spent sorting cost a turn.\n"
      "\n"
      "VOCATION. adopt(), only once, until turn 15: FORESTERS, MASONS, TINKERS, SCHOLARS or RAIDERS. Each gives an edge and charges for it.\n"
      "\n"
      "RESEARCH. CARTOGRAPHY 15 (opens route), BIG_CHEEKS 20 (load +2), SHARP_TEETH 20 (soldiers +1), FAST_CLOCK 25 (50% more steps)."}},
    {{"Peças no chão", "Items on the ground"},
     {"No chão há peças: em cantos longe dos ninhos desde o começo, outras a cada rodada, e a de quem morre. Cada rato veste uma.\n"
      "\n"
      "O rato pega sozinho a que tiver nota maior. A nota é sua:\n"
      "  int on_item(int item, int grade) {\n"
      "      if (item == BAG && my_kind() == WORKER) { return 9; }\n"
      "      if (item == BOOTS) { return 5 + grade; }\n"
      "      return 0;\n"
      "  }\n"
      "Sem on_item, o jogo usa uma tabela por classe. Nota 0 ou menos nunca é pega. A peça trocada fica no chão.\n"
      "\n"
      "Onde elas estão, só das que a colônia viu:\n"
      "  finds()                  quantas; i vai de 0 a uma a menos\n"
      "  find_x(i) find_y(i)      onde\n"
      "  find_item(i)             qual: BAG, LAMP, FLASK...\n"
      "  find_grade(i)            o grau, de 0 a 3\n"
      "  gives(PEÇA, grau)        quanto ela dá nesse grau\n"
      "  my_item() my_grade()     o que este rato veste\n"
      "  items(PEÇA) grade(PEÇA)  quantas no ninho, e o melhor grau\n"
      "\n"
      "Ações: equip(dir, PEÇA) veste a melhor do ninho. hand(dir) entrega a sua ao ninho ou troca com um dos nossos.\n"
      "\n"
      "Só se acham: FAN esfria a cabeça, FLASK dá fôlego, NOTES dá mais lugares em remember(), contados por memory_slots(). Cada uma toma 1 lugar da carga.\n"
      "\n"
      "Ideia: valor = nota menos distância. O manual (F9), na página \"achados\", mostra a busca inteira.",
      "There are items on the ground: in corners far from the nests from the start, others each round, and those of the dead. Each rat wears one.\n"
      "\n"
      "The rat takes by itself the one with the higher note. The note is yours:\n"
      "  int on_item(int item, int grade) {\n"
      "      if (item == BAG && my_kind() == WORKER) { return 9; }\n"
      "      if (item == BOOTS) { return 5 + grade; }\n"
      "      return 0;\n"
      "  }\n"
      "With no on_item, the game uses a table by class. A note of 0 or less is never taken. The item left stays on the ground.\n"
      "\n"
      "Where they are, only of those the colony saw:\n"
      "  finds()                  how many; i goes from 0 to one less\n"
      "  find_x(i) find_y(i)      where\n"
      "  find_item(i)             which: BAG, LAMP, FLASK...\n"
      "  find_grade(i)            the grade, from 0 to 3\n"
      "  gives(ITEM, grade)       how much it gives at that grade\n"
      "  my_item() my_grade()     what this rat wears\n"
      "  items(ITEM) grade(ITEM)  how many at home; the best grade\n"
      "\n"
      "Actions: equip(dir, ITEM) puts on the nest's best. hand(dir) gives yours to the nest or swaps with one of ours.\n"
      "\n"
      "Only found: FAN cools the head, FLASK gives breath, NOTES gives more places in remember(), counted by memory_slots(). Each takes 1 place of the load.\n"
      "\n"
      "Idea: value = note minus distance. The handbook (F9), page \"finds\", shows the whole search."}},
    {{"Colônia: o código", "Colony: the code"},
     {"Uma vez por turno, antes dos ratos, em on_colony_turn, vale a primeira ordem de cada tipo:\n"
      "  recruit(CLASSE) research(PESQUISA) cast(FEITIÇO)\n"
      "  craft(PEÇA) adopt(VOCAÇÃO)\n"
      "\n"
      "Perguntas:\n"
      "  my_kind() breath()     a classe e o fôlego do rato\n"
      "  my_load() my_item()    o material que leva, o que veste\n"
      "  nearest_x(O_QUE)       e nearest_y: CRUMBS, GROVE, HEAP,\n"
      "                         WALL, STORE, RIVAL_NEST... ou -1\n"
      "  enemy_x() enemy_y()    o inimigo à vista mais perto, ou -1\n"
      "  aim()                  a direção de um ao alcance, ou -1\n"
      "  building_at(x, y)      o tipo; negativo se for do rival\n"
      "  integrity(x, y)   % da obra, 0 se ausente ou oculta\n"
      "Batalha livre nova: repair(dir) gasta 1 madeira ao restaurar vida de obra ou ninho. Dano interrompe. A 100%, o engenheiro usa reinforce(dir) na obra pronta por 1 pedra. Veja a oficina de torre em F9.\n"
      "  work_left(x, y)        o que falta da obra\n"
      "  count(TIPO)            quantos há\n"
      "  price(TIPO)            quantos bytes custa agora\n"
      "  stock(M) cost(TIPO, M) M: BYTES, WOOD, STONE, SCRAP\n"
      "  affordable(TIPO)       1 se já há de tudo\n"
      "  population() population_max() nest_hp() debt()\n"
      "  knows(PESQUISA) train_price(CLASSE)\n"
      "  heat() steps_left()    calor, 0 a 100; passos que sobram\n"
      "  route(x, y)            o caminho curto (com CARTOGRAPHY)\n"
      "  monument_x()           o monumento rival, se foi visto\n"
      "\n"
      "Mural, 256 inteiros que todos leem: share(i, valor) e shared(i). Um ARCHIVE pronto dá mais, com grab(n) e release(i).\n"
      "\n"
      "Ações: build(dir, TIPO), repair(dir), salvage(dir), equip(dir, PEÇA) e dig(dir), que abre uma parede em 4 turnos. train(dir, CLASSE), de um operário ao lado do ninho, aprende um ofício.\n"
      "\n"
      "Ideia: no on_colony_turn decida o que falta e escreva no mural; nos ratos, leia o mural e aja. Assim ninguém escolhe o mesmo alvo. Com o cursor sobre qualquer nome, o editor explica o que ele faz.",
      "Once a turn, before the rats, in on_colony_turn, the first order of each kind counts:\n"
      "  recruit(CLASS) research(SUBJECT) cast(SPELL)\n"
      "  craft(PIECE) adopt(VOCATION)\n"
      "\n"
      "Questions:\n"
      "  my_kind() breath()     the rat's class and its breath\n"
      "  my_load() my_item()    what it carries, what it wears\n"
      "  nearest_x(WHAT)        and nearest_y: CRUMBS, GROVE, HEAP,\n"
      "                         WALL, STORE, RIVAL_NEST... or -1\n"
      "  enemy_x() enemy_y()    the nearest enemy in sight, or -1\n"
      "  aim()                  the way to one in reach, or -1\n"
      "  building_at(x, y)      the kind; negative if it is a rival's\n"
      "  integrity(x, y)   health %, 0 if absent or hidden\n"
      "New free battle: repair(dir) spends 1 wood to restore structure or nest health. Damage interrupts. At 100%, an engineer uses reinforce(dir) on a finished structure for 1 stone. See the F9 tower workshop.\n"
      "  work_left(x, y)        what is left of the work\n"
      "  count(KIND)            how many there are\n"
      "  price(KIND)            how many bytes it costs now\n"
      "  stock(M) cost(KIND, M) M: BYTES, WOOD, STONE, SCRAP\n"
      "  affordable(KIND)       1 if there is enough of everything\n"
      "  population() population_max() nest_hp() debt()\n"
      "  knows(SUBJECT) train_price(CLASS)\n"
      "  heat() steps_left()    heat, 0 to 100; steps left\n"
      "  route(x, y)            the short way (with CARTOGRAPHY)\n"
      "  monument_x()           the rival monument, if it was seen\n"
      "\n"
      "The board, 256 integers everyone reads: share(i, value) and shared(i). A finished ARCHIVE gives more, with grab(n) and release(i).\n"
      "\n"
      "Actions: build(dir, KIND), repair(dir), salvage(dir), equip(dir, PIECE) and dig(dir), which opens a wall in 4 turns. train(dir, CLASS), by a worker beside the nest, learns a trade.\n"
      "\n"
      "Idea: in on_colony_turn decide what is missing and write it on the board; in the rats, read the board and act. Then no two choose the same target. With the cursor on any name, the editor explains what it does."}},
    {{"Rodadas", "Rounds"},
     {"Na tela da batalha, Rodadas diz de quantos em quantos turnos o mapa muda:\n"
      "\n"
      "  mapa        longas  normais  curtas\n"
      "  12 x 12       40      25       12\n"
      "  32 x 32       75      40       20\n"
      "  64 x 64      100      60       30\n"
      "\n"
      "Cada virada traz um evento, e muda algumas paredes. Tudo acontece numa célula e na espelhada, e nenhum desabamento fecha um caminho.\n"
      "\n"
      "  event()  round_left()  next_event()\n"
      "  void on_round_started(int event)\n"
      "\n"
      "CALM CAVE_IN OPENING FEAST DROUGHT BLACKOUT JAMMING COLD SWARM SALE. next_event() responde -1 sem um RADAR pronto.\n"
      "\n"
      "O manual (F9) explica cada evento, e que estrutura de dados ajuda em cada um.",
      "On the battle screen, Rounds says how many turns go by until the map changes:\n"
      "\n"
      "  map         long   normal   short\n"
      "  12 x 12       40      25       12\n"
      "  32 x 32       75      40       20\n"
      "  64 x 64      100      60       30\n"
      "\n"
      "Each turn of a round brings an event, and moves a few walls. Everything happens to a cell and to its mirror, and no cave-in closes a way.\n"
      "\n"
      "  event()  round_left()  next_event()\n"
      "  void on_round_started(int event)\n"
      "\n"
      "CALM CAVE_IN OPENING FEAST DROUGHT BLACKOUT JAMMING COLD SWARM SALE. next_event() answers -1 without a finished RADAR.\n"
      "\n"
      "The handbook (F9) explains each event, and which data structure helps in each."}},
    {{"Feitiços e repertório", "Spells and repertoire"},
     {"cast(FEITIÇO), em on_colony_turn, vale se houver ratos no desenho e carga que chegue:\n"
      "\n"
      "  FLOW    3   em linha      12 turnos\n"
      "  RUSH    4   na diagonal    8 turnos\n"
      "  SHIELD  3   em L          12 turnos\n"
      "  SWEEP   3   quadrado      na hora; para 2 turnos\n"
      "  FORK    6   em T          20 turnos\n"
      "\n"
      "O número é o preço em carga; cada lançamento soma 2 ao próximo do mesmo. Um feitiço novo toma o lugar do que está em vigor.\n"
      "\n"
      "  formed(F)  spell_price(F)  charge()\n"
      "  spell()  rival_spell()\n"
      "\n"
      "Carga, a cada 8 turnos: 1 com média abaixo de 350 passos por rato, 2 abaixo de 200. Mais 1 por novidade. O máximo é 20.\n"
      "\n"
      "Novidade é a primeira instalação de cada tipo e o primeiro lançamento de cada feitiço. Cada uma também vale 1 ponto no valor da colônia: é o Repertório do relatório.",
      "cast(SPELL), in on_colony_turn, works if rats stand in the pattern and there is charge enough:\n"
      "\n"
      "  FLOW    3   in a line     12 turns\n"
      "  RUSH    4   a diagonal     8 turns\n"
      "  SHIELD  3   an L          12 turns\n"
      "  SWEEP   3   a square      at once; stops 2 turns\n"
      "  FORK    6   a T           20 turns\n"
      "\n"
      "The number is the price in charge; each cast adds 2 to the next of the same. A new spell takes the place of the one in force.\n"
      "\n"
      "  formed(S)  spell_price(S)  charge()\n"
      "  spell()  rival_spell()\n"
      "\n"
      "Charge, every 8 turns: 1 averaging under 350 steps per rat, 2 under 200. And 1 for something new. The most is 20.\n"
      "\n"
      "Something new is the first building of each kind and the first cast of each spell. Each is also worth 1 point of the colony's worth: the report's Repertoire."}},
    {{"Falhas que ferem a colônia", "Faults that hurt the colony"},
     {"Na batalha, com Falhas em \"ferem a colônia\", um erro do programa vira um problema no mapa, para os dois lados:\n"
      "\n"
      "Laço sem fim: o rato trava e perde também o turno seguinte. Um MEDIC o solta.\n"
      "Escrita fora do limite: uma célula vizinha fica corrompida (%&). Ninguém passa por ela, e às vezes ela se espalha.\n"
      "Ponteiro inválido ou memória já liberada: a instalação mais perto perde 3 de vida; sem nenhuma, o rato perde 1.\n"
      "Vazamento (malloc sem free): cada bloco vira 1% de dívida, e todos os ratos pensam com menos passos.\n"
      "\n"
      "Consertar: corrija o código, F5, e mande alguém com repair(dir) limpar a célula, reparar a instalação de pé ou, no ninho, abater a dívida (10% por vez).\n"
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
    {{"Treino de campo", "Field practice"},
     {"Em F1, D alterna a dica. Shift+R repete. R restaura o projeto inicial da missão e guarda sua versão no histórico. Use log e restore no terminal.\n"
      "# Uma ação por rato\n"
      "Se o rato pede move e drop no mesmo turno, só o primeiro pedido vale. Use return após agir. Se d vale -1, a busca pode ter falhado. Em F3 confira d antes de drop(d). Se d veio de route, verifique se há mapa, comunicação e caminho disponível.\n"
      "# Do caminho reto à fila\n"
      "Uma parede pode exigir um passo para longe do alvo. Em vez de escolher só a casa mais próxima, comece a fila com a origem A. Se A leva a B e C, a fila fica [B C]. Se B leva a D, fica [C D]. Marque cada casa ao entrar. Essa busca em largura (BFS) testa as distâncias em ordem.\n"
      "# Ato 8\n"
      "Torre inimiga → attack → build até terminar → repair até 100% → reinforce. Desarme com disarm antes de pisar. Use set_trap em chão livre. Entregue com drop antes de recruit. Confira round_left. Digite aqui para buscar a API.",
      "In F1, D toggles a hint. Shift+R retries. R restores the mission starter and keeps your version in history. Use log and restore in the terminal.\n"
      "# One action per rat\n"
      "If a rat requests move and drop on one turn, only the first request counts. Use return after acting. If d is -1, a search may have failed. Check d in F3 before drop(d). If d came from route, check map research, communications and path availability.\n"
      "# From straight paths to queues\n"
      "A wall may force a step away from the goal. Instead of picking only the nearest tile, start the queue at A. If A leads to B and C, the queue becomes [B C]. If B leads to D, it becomes [C D]. Mark tiles when queued. This breadth-first search (BFS) checks distances in order.\n"
      "# Act 8\n"
      "Enemy tower → attack → build until complete → repair to 100% → reinforce. Use disarm before stepping. Use set_trap on free floor. Use drop before recruit. Check round_left. Type here to search the API."}},
    /* The body of this one is made from the API itself: see catalog_body. */
    {{"Catálogo da API", "API catalog"}, {NULL, NULL}},
};

#define PAGE_COUNT ((int)(sizeof pages / sizeof pages[0]))

/* The catalog: every word the API knows, from the game's own table
 * (bot_words) and its short help (word_help_basic). It is made when first
 * needed and remade when the language changes, so a new function cannot
 * be forgotten here. */
#define CATALOG_BYTES 32000

static char catalog[CATALOG_BYTES];
static Lang catalog_lang = LANG_COUNT;

/* One entry: the name, then its help wrapped under it, at most 60 wide
 * (the tests refuse lines starting with spaces past 62). */
static void catalog_put(size_t *used, const char *name, const char *help)
{
    char line[128];
    int len = snprintf(line, sizeof line, "  %s -", name);
    for (const char *p = help; *p != 0;) {
        while (*p == ' ') {
            p++;
        }
        const char *word = p;
        while (*p != 0 && *p != ' ') {
            p++;
        }
        int n = (int)(p - word);
        if (n == 0) {
            break;
        }
        if (len + 1 + n >= 60) {
            *used += (size_t)snprintf(catalog + *used, sizeof catalog - *used, "%s\n", line);
            len = snprintf(line, sizeof line, "    ");
        }
        len += snprintf(line + len, sizeof line - (size_t)len, " %.*s", n, word);
        if (len > (int)sizeof line - 1) {
            len = (int)sizeof line - 1;
        }
    }
    *used += (size_t)snprintf(catalog + *used, sizeof catalog - *used, "%s\n", line);
    if (*used > sizeof catalog - 1) {
        *used = sizeof catalog - 1;
    }
}

static const char *catalog_body(void)
{
    if (catalog_lang == i18n_lang()) {
        return catalog;
    }
    catalog_lang = i18n_lang();
    int count = 0;
    const KnownWord *words = bot_words(&count);
    size_t used = (size_t)snprintf(catalog, sizeof catalog, "%s\n\n",
        i18n_lang() == LANG_EN
        ? "Every word the API knows, from the game's own table: the name, then what it does."
        : "Todas as palavras que a API conhece, da própria tabela do jogo: o nome e o que ela faz.");
    for (int i = 0; i < count && used + 800 < sizeof catalog; i++) {
        char help[512];
        if (!word_help_basic(words[i].name, help, sizeof help) || help[0] == 0) {
            snprintf(help, sizeof help, "%s", words[i].usage != NULL ? words[i].usage : words[i].name);
        }
        catalog_put(&used, words[i].name, help);
    }
    return catalog;
}

int arena_doc_run(void)
{
    int i = arena_doc_count() - 1;
    while (i > 0 && strncmp(pages[i].title[LANG_PT], "Run:", 4) != 0) {
        i--;
    }
    return i;
}

int arena_doc_count(void)
{
    return PAGE_COUNT;
}

int arena_doc_catalog(void)
{
    return PAGE_COUNT - 1;
}

const char *arena_doc_title(int page)
{
    return page >= 0 && page < PAGE_COUNT ? pages[page].title[i18n_lang()] : "";
}

const char *arena_doc_body(int page)
{
    if (page == arena_doc_catalog()) {
        return catalog_body();
    }
    return page >= 0 && page < PAGE_COUNT ? pages[page].body[i18n_lang()] : "";
}
