#include "story/story.h"

/* Dramatic CRT cutscenes, ASCII transmission art, and actionable post-battle
 * success/failure guidance for all 10 chapters of Sector 7 Chronicles.
 * All glyphs verified safe for Terminus 8x16 embedded font. */

static const char *const scene_art[STORY_CHAPTERS] = {
    /* 0: Awakening CRT Bunker */
    "  ┌──────────────────────────────────────┐\n"
    "  │  SETOR 7 · ENERGIA: 14%  [OSCILANDO] │\n"
    "  │  (\\_/)   ┌───────┐    * * *          │\n"
    "  │  (o.o) > │ NINHO │ · · · · -> bytes  │\n"
    "  │  (> <)   └───────┘                   │\n"
    "  └──────────────────────────────────────┘",
    /* 1: Broken Wiring & Bugs */
    "  ┌──────────────────────────────────────┐\n"
    "  │  ALERTA DE FIAÇÃO · INVASORES ATIVOS │\n"
    "  │   /\\/\\/\\   (b)  <- inseto no cabo!   │\n"
    "  │  (\\_/)  --> [!]  atacar antes de     │\n"
    "  │  (>.<)           perder o sinal!     │\n"
    "  └──────────────────────────────────────┘",
    /* 2: First Colony Border */
    "  ┌──────────────────────────────────────┐\n"
    "  │  FRONTEIRA SUL · COLÔNIA DISTRAÍDA   │\n"
    "  │  [N1] r r r   <===>   d d [N2]       │\n"
    "  │  Recrutar cedo multiplica a colheita │\n"
    "  └──────────────────────────────────────┘",
    /* 3: Magnetic Tape Maze */
    "  ┌──────────────────────────────────────┐\n"
    "  │  LABIRINTO DA FITA MAGNÉTICA         │\n"
    "  │  #####  #  #####                     │\n"
    "  │  #r..#..#....X#  <- memória remember │\n"
    "  │  #####.#######     evita andar em    │\n"
    "  │  #...........#     círculos!         │\n"
    "  └──────────────────────────────────────┘",
    /* 4: Full BFS Radar Grid */
    "  ┌──────────────────────────────────────┐\n"
    "  │  RADAR DE CAMINHO MÍNIMO · FILA BFS  │\n"
    "  │  [0] -> [1] -> [2] -> [3]            │\n"
    "  │   |      |      #      |             │\n"
    "  │  [1] -> [2] -> [3] -> [X] ALVO!      │\n"
    "  └──────────────────────────────────────┘",
    /* 5: Farm Generator & Upkeep */
    "  ┌──────────────────────────────────────┐\n"
    "  │  GERADOR DO SETOR 5 · ECONOMIA VIVA  │\n"
    "  │  [FAZENDA] +bytes/turno  [BOSQUE]    │\n"
    "  │  Sem madeira e fazenda, a colônia    │\n"
    "  │  estagna contra a Coletora!          │\n"
    "  └──────────────────────────────────────┘",
    /* 6: Caves of the Spider */
    "  ┌──────────────────────────────────────┐\n"
    "  │  CAVERNAS DA ARANHA · FIOS ESTICADOS │\n"
    "  │  (r) ----x---- (r) ----x---- [LAB]   │\n"
    "  │  coletor     obreiro      guarda     │\n"
    "  │  Cada rato com um papel atravessa a  │\n"
    "  │  teia. Todos com o mesmo ficam nela. │\n"
    "  └──────────────────────────────────────┘",
    /* 7: Ambush Alley */
    "  ┌──────────────────────────────────────┐\n"
    "  │  RUÍNAS · EMBOSCADA DO ENXAME        │\n"
    "  │  [TORRE]   ^ ^   s s s  <-- ataque!  │\n"
    "  │  Segure a primeira onda, depois      │\n"
    "  │  contra-ataque com a economia viva!  │\n"
    "  └──────────────────────────────────────┘",
    /* 8: Thermal Storm & Rounds */
    "  ┌──────────────────────────────────────┐\n"
    "  │  TEMPESTADE NO KERNEL · RODADAS      │\n"
    "  │  FRIO · SECA · INTERFERÊNCIA · ENXAME│\n"
    "  │  event() revela o clima; adapte      │\n"
    "  │  obras e feitiços antes do colapso!  │\n"
    "  └──────────────────────────────────────┘",
    /* 9: Oracle Core Finale */
    "  ┌──────────────────────────────────────┐\n"
    "  │  NÚCLEO DO ORÁCULO · PROTOCOLO FINAL │\n"
    "  │   [ADA-9]  <======>  [SETOR 7]       │\n"
    "  │  Economia · BFS · Pesquisa · Cerco   │\n"
    "  │  O destino da rede decide-se agora.  │\n"
    "  └──────────────────────────────────────┘",
};

static const StoryDrama dramas[STORY_CHAPTERS] = {
    /* Cap 1 */
    {
        .intro = {
            {"R-07", {"R-07 // CANAL DE EMERGÊNCIA · 03:14", "R-07 // EMERGENCY CHANNEL · 03:14"}, STORY_MOOD_CALM, 0,
             {"Squeak... operador? O tubo de fósforo acendeu! Eu achei que o Setor 7 ia apagar de vez antes de alguém responder.",
              "Squeak... operator? The phosphor tube lit up! I thought Sector 7 would go dark forever before anyone answered."}},
            {"Keith", {"KEITH // ARQUIVISTA DE KERNEL", "KEITH // KERNEL ARCHIVIST"}, STORY_MOOD_TENSE, 0,
             {"A reserva de bytes caiu para 14%. Os ratos acordaram, mas perderam o reflexo de retorno: pegam as migalhas e seguem direto contra a parede.",
              "Byte reserves dropped to 14%. The rats woke up, yet lost their return reflex: they grab crumbs and keep walking straight into the wall."}},
            {"R-07", {"R-07 // MISSÃO 01", "R-07 // MISSION 01"}, STORY_MOOD_CALM, 0,
             {"Abre o bot.c no F2! Quando a mochila encher, manda o rato voltar para oeste até o ninho e largar com drop(WEST). Você salva a noite!",
              "Open bot.c with F2! Once cargo is full, send the rat back west to the nest and unload with drop(WEST). You will save the night!"}},
        },
        .epilogue = {"R-07", {"R-07 // SINAL ESTABILIZADO", "R-07 // SIGNAL STABILIZED"}, STORY_MOOD_TRIUMPH, 0,
                     {"OS GERADORES VOLTARAM! Sente o zumbido no monitor? Mas espera... os sensores da fiação sul acabaram de disparar.",
                      "GENERATORS ARE BACK! Feel that monitor hum? Wait... the south wiring sensors just tripped."}},
        .win_next = {"F8 abre o Cap. 2 (Combate & Patrulha) ou Esc mostra a cutscene de vitória!",
                     "F8 opens Ch. 2 (Combat & Patrol) or Esc plays the victory cutscene!"},
        .fail_next = {"Próximo passo: aperte F2, olhe o else de my_cargo() == cargo_max() e troque move(EAST) por drop(WEST) quando look(my_x()-1, my_y()) == NEST, senão move(WEST). Depois F5 e Espaço!",
                      "Next step: press F2, check the else branch when cargo is full, call drop(WEST) if look(my_x()-1, my_y()) == NEST, else move(WEST). Then F5 and Space!"},
    },
    /* Cap 2 */
    {
        .intro = {
            {"Keith", {"KEITH // ALERTA DE FIAÇÃO", "KEITH // WIRING ALERT"}, STORY_MOOD_ALERT, 1,
             {"Operador, três insetos entraram pela calha da fonte! Eles estão roendo o barramento de dados do corredor norte.",
              "Operator, three bugs breached the power conduit! They are chewing straight through the north corridor data bus."}},
            {"R-07", {"R-07 // RÁDIO TÁTICO", "R-07 // TACTICAL RADIO"}, STORY_MOOD_TENSE, 1,
             {"Nosso rato já sabe correr até enemy_x(), enemy_y()... mas chega na cara do inseto e esquece de morder!",
              "Our rat already chases enemy_x(), enemy_y()... yet walks right up to the bug and forgets to bite!"}},
            {"R-07", {"R-07 // INSTRUÇÃO", "R-07 // BRIEFING"}, STORY_MOOD_CALM, 1,
             {"Regra de ouro da Arena: cheque combate ANTES de andar! Percorra d = 0..3 com unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY e chame attack(d).",
              "Golden rule of the Arena: check combat BEFORE walking! Loop d = 0..3 checking unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY and call attack(d)."}},
        },
        .epilogue = {"Keith", {"KEITH // CORREDOR LIMPO", "KEITH // CORRIDOR CLEAR"}, STORY_MOOD_TRIUMPH, 1,
                     {"Fiação segura. Mas esses insetos não vieram sozinhos — captamos transmissões de outra colônia além da parede leste.",
                      "Wiring secure. Yet those bugs did not come alone — we picked up transmissions from another colony past the east wall."}},
        .win_next = {"F8 avança para o Cap. 3 (Sua 1ª Batalha de Colônias!) ou Esc para o epílogo.",
                     "F8 advances to Ch. 3 (Your 1st Colony Battle!) or Esc for the epilogue."},
        .fail_next = {"Próximo passo: no F2, adicione um laço for (int d = 0; d < 4; d++) no topo de on_turn_started() chamando attack(d) se unit_at(my_x()+dx(d), my_y()+dy(d)) == ENEMY. Compile com F5!",
                      "Next step: in F2, add a for (int d = 0; d < 4; d++) loop at the top of on_turn_started() calling attack(d) when unit_at(...) == ENEMY. Build with F5!"},
    },
    /* Cap 3 */
    {
        .intro = {
            {"R-07", {"R-07 // RADAR DE COLÔNIA", "R-07 // COLONY RADAR"}, STORY_MOOD_TENSE, 2,
             {"Avistamos o primeiro ninho rival: a Colônia Distraída! O código deles vaza memória e tropeça nos próprios ponteiros...",
              "We spotted our first rival nest: the Scatterbrain Colony! Their code leaks memory and trips over its own pointers..."}},
            {"Keith", {"KEITH // ANÁLISE ECONÔMICA", "KEITH // ECONOMIC BRIEF"}, STORY_MOOD_CALM, 2,
             {"Mesmo assim, três ratos não bastam para vencer uma disputa de colônia. Você agora controla on_colony_turn() — o cérebro central do ninho!",
              "Even so, three rats are not enough to win a colony match. You now control on_colony_turn() — the nest's central brain!"}},
            {"R-07", {"R-07 // DICA DE OURO", "R-07 // GOLDEN TIP"}, STORY_MOOD_CALM, 2,
             {"Use if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER); para crescer sua equipe e vencer com folga!",
              "Use if (population() < population_max() && stored() >= price(WORKER)) recruit(WORKER); to grow your crew and win cleanly!"}},
        },
        .epilogue = {"R-07", {"R-07 // PRIMEIRA VITÓRIA DE COLÔNIA!", "R-07 // FIRST COLONY VICTORY!"}, STORY_MOOD_TRIUMPH, 2,
                     {"Vencemos a primeira disputa! Nos registros deles achamos um mapa corrompido do Labirinto da Fita... e um nome: Ada-9.",
                      "We won our first colony clash! Inside their logs we found a corrupted map of the Tape Maze... and a name: Ada-9."}},
        .win_next = {"F8 abre o Cap. 4 (Labirinto & Memória) ou Esc exibe o epílogo da história!",
                     "F8 opens Ch. 4 (Maze & Memory) or Esc plays the story epilogue!"},
        .fail_next = {"Próximo passo: abra F2 e preencha on_colony_turn() com recruit(WORKER) quando population() < population_max() && stored() >= price(WORKER). Cheque F3 se sobrou byte parado!",
                      "Next step: open F2 and fill on_colony_turn() with recruit(WORKER) when population() < population_max() && stored() >= price(WORKER). Check F3 for idle bytes!"},
    },
    /* Cap 4 */
    {
        .intro = {
            {"Keith", {"KEITH // SETOR DE FITA MAGNÉTICA", "KEITH // MAGNETIC TAPE SECTOR"}, STORY_MOOD_TENSE, 3,
             {"Os corredores aqui são bobinas de fita antigas. Um algoritmo guloso que só olha para o alvo bate na primeira parede e congela!",
              "The corridors here are old tape reels. A greedy bot that only looks toward the goal hits the first wall and freezes!"}},
            {"R-07", {"R-07 // MEMÓRIA DO RATO", "R-07 // RAT MEMORY"}, STORY_MOOD_CALM, 3,
             {"Lembra do remember(slot, valor) e recall(slot)? Cada rato carrega pequenos registradores que sobrevivem entre turnos!",
              "Remember remember(slot, val) and recall(slot)? Each rat carries small registers that persist across turns!"}},
            {"R-07", {"R-07 // REGRA DA MÃO DIREITA", "R-07 // RIGHT-HAND RULE"}, STORY_MOOD_CALM, 3,
             {"Guarde sua direção atual em slot 0 e teste primeiro virar à direita, depois reto, depois esquerda, depois voltar. Nenhum corredor simples te prende!",
              "Store your heading in slot 0 and test right turn first, then straight, then left, then back. No simple corridor can trap you!"}},
        },
        .epilogue = {"Keith", {"KEITH // PORTA DO SUBSOLO ABERTA", "KEITH // SUBLEVEL DOOR OPEN"}, STORY_MOOD_TRIUMPH, 3,
                     {"Você atravessou a fita! Mas adiante o subsolo tem ilhas e becos fechados — a regra da mão direita não basta mais. É hora de BFS real.",
                      "You crossed the tape! Ahead, the sublevel has islands and dead ends — wall-following won't cut it anymore. Time for real BFS."}},
        .win_next = {"F8 abre o Cap. 5: O GRANDE MARCO — Implementando BFS completa em C!",
                     "F8 opens Ch. 5: THE BIG MILESTONE — Implementing Full BFS in C!"},
        .fail_next = {"Próximo passo: no F2, guarde a direção em remember(0, dir) e teste na ordem (dir+1)%4, dir, (dir+3)%4, (dir+2)%4 verificando look(...) != WALL. Teste passo a passo com F7!",
                      "Next step: in F2, save heading via remember(0, dir) and try (dir+1)%4, dir, (dir+3)%4, (dir+2)%4 checking look(...) != WALL. Step through with F7!"},
    },
    /* Cap 5 */
    {
        .intro = {
            {"Keith", {"KEITH // ARQUIVO PROFUNDO · ATO II", "KEITH // DEEP ARCHIVE · ACT II"}, STORY_MOOD_ALERT, 4,
             {"Este é o divisor de águas de todo engenheiro do Setor 7. O corredor tem ciclos, atalhos e um limite apertado de turnos.",
              "This is the rite of passage for every Sector 7 engineer. The corridor has loops, shortcuts and a tight turn limit."}},
            {"R-07", {"R-07 // FILA BFS", "R-07 // BFS QUEUE"}, STORY_MOOD_CALM, 4,
             {"A Busca em Largura (BFS) expande em ondas de distância 1, 2, 3... usando dois vetores qx[], qy[], head/tail e uma matriz vis[][].",
              "Breadth-First Search (BFS) expands in waves of distance 1, 2, 3... using two arrays qx[], qy[], head/tail and a vis[][] grid."}},
            {"Keith", {"KEITH // TRUQUE DO PRIMEIRO PASSO", "KEITH // FIRST-STEP TRICK"}, STORY_MOOD_CALM, 4,
             {"Guarde first_dir[y][x] para cada célula descoberta! Assim que a onda encostar no alvo (target_x, target_y), você já sabe na hora qual direção dar o 1º passo!",
              "Store first_dir[y][x] for every discovered cell! The instant the wave touches (target_x, target_y), you immediately know which direction to step first!"}},
        },
        .epilogue = {"R-07", {"R-07 // CAMINHO ÓTIMO DESBLOQUEADO!", "R-07 // OPTIMAL PATH UNLOCKED!"}, STORY_MOOD_TRIUMPH, 4,
                     {"SQUEAK!! VOCÊ ESCREVEU UMA BFS REAL EM C DO ZERO! Agora nenhum labirinto do RatOS te segura. E olha... a Colônia Coletora está cercando nossas fazendas.",
                      "SQUEAK!! YOU WROTE A REAL BFS IN C FROM SCRATCH! No maze in RatOS can stop you now. And look... the Gatherer Colony is closing in on our farms."}},
        .win_next = {"BFS dominada! F8 inicia o Cap. 6 (Economia & Fazendas vs Coletora) ou Esc para o epílogo.",
                     "BFS mastered! F8 launches Ch. 6 (Economy & Farms vs Gatherer) or Esc for the epilogue."},
        .fail_next = {"Próximo passo: no F2, complete o laço while (head < tail) da BFS: desenfileire (cx,cy), teste os 4 vizinhos dentro do mapa sem WALL e não visitados, marque vis[ny][nx]=1 e propague first_dir!",
                      "Next step: in F2, complete the BFS while (head < tail) loop: pop (cx,cy), check 4 in-bounds non-WALL unvisited neighbors, set vis[ny][nx]=1 and propagate first_dir!"},
    },
    /* Cap 6 */
    {
        .intro = {
            {"Keith", {"KEITH // CORRIDA ECONÔMICA", "KEITH // ECONOMIC RACE"}, STORY_MOOD_TENSE, 5,
             {"A Coletora não luta: ela constrói fazendas em série e afoga adversários em renda passiva. Só coletar migalhas do chão não acompanha.",
              "The Gatherer rarely fights: she chains farms and drowns opponents in passive income. Just picking up floor crumbs cannot keep pace."}},
            {"R-07", {"R-07 // DOIS NÚMEROS, UM RETURN", "R-07 // TWO NUMBERS, ONE RETURN"}, STORY_MOOD_CALM, 5,
             {"Para achar madeira o rato precisa de x e de y, mas return só devolve um valor! Então quem chama empresta as variáveis: perto(GROVE, &x, &y). &x é o endereço de x.",
              "To find wood the rat needs both x and y, but return gives back only one value! So the caller lends its variables: near(GROVE, &x, &y). &x is the address of x."}},
            {"R-07", {"R-07 // ESCREVER PELO ENDEREÇO", "R-07 // WRITING THROUGH AN ADDRESS"}, STORY_MOOD_CALM, 5,
             {"Dentro da função, *x é a variável de quem chamou. Hoje ela recebe o lugar do próprio rato, e ele fica parado! Escreva em *x e *y o lugar certo e depois ligue a obra da fazenda.",
              "Inside the function, *x is the caller's variable. Right now it gets the rat's own place, so it stands still! Write the right place into *x and *y, then turn the farm work on."}},
        },
        .epilogue = {"Keith", {"KEITH // SETOR ECONÔMICO ESTÁVEL", "KEITH // ECONOMY STABILIZED"}, STORY_MOOD_TRIUMPH, 5,
                     {"Nossas fazendas estão pulsando! Mas os sensores acústicos acabam de captar algo nas ruínas: muitos pés, correndo, todos na nossa direção.",
                      "Our farms are humming! Yet the acoustic sensors just picked something up in the ruins: many feet, running, all of them toward us."}},
        .win_next = {"Economia dominada! F8 abre o Cap. 7 (O Enxame nas Ruínas) ou Esc para a cutscene.",
                     "Economy mastered! F8 opens Ch. 7 (The Swarm in the Ruins) or Esc for the cutscene."},
        .fail_next = {"Próximo passo: no F2, confira se perto() escreve em *x e *y com nearest_x(what) e nearest_y(what). Se os ratos já andam, veja se obra(FARM) saiu do comentário. F3 > Economia compara a produção.",
                      "Next step: in F2, check that near() writes into *x and *y with nearest_x(what) and nearest_y(what). If the rats already walk, see if works(FARM) left the comment. F3 > Economy compares output."},
    },
    /* Cap 7 */
    {
        .intro = {
            {"Keith", {"KEITH // ALERTA VERMELHO", "KEITH // RED ALERT"}, STORY_MOOD_ALERT, 7,
             {"O Enxame está vindo direto ao nosso ninho em ataque relâmpago! Eles constroem quartel no início e mandam soldados sem parar.",
              "The Swarm is rushing straight for our nest! They drop an early barracks and send nonstop soldiers."}},
            {"R-07", {"R-07 // UM ALARME É UMA STRUCT", "R-07 // AN ALARM IS A STRUCT"}, STORY_MOOD_TENSE, 7,
             {"Quem viu o inimigo, quando e onde? Turno, x e y soltos se misturam. Numa struct eles andam juntos: a.turno, a.x, a.y. Um rato vê, e a colônia inteira fica sabendo!",
              "Who saw the enemy, when and where? Turn, x and y on their own get mixed up. In a struct they go together: a.turn, a.x, a.y. One rat sees it, and the whole colony knows!"}},
            {"R-07", {"R-07 // DEFESA", "R-07 // DEFENSE"}, STORY_MOOD_CALM, 7,
             {"Complete publica() para o alarme chegar ao mural. Depois deixe metade dos ratos erguer fazenda, quartel e torre: a primeira onda bate na defesa enquanto a outra metade colhe.",
              "Finish post() so the alarm reaches the board. Then let half of the rats raise a farm, a barracks and a tower: the first wave hits the defense while the other half gathers."}},
        },
        .epilogue = {"Keith", {"KEITH // ENXAME DISPERSADO", "KEITH // SWARM DISPERSED"}, STORY_MOOD_TRIUMPH, 7,
                     {"Defesa impecável! A passagem para o Ato III está aberta. Do outro lado há cavernas, e os fios esticados entre as paredes não são nossos.",
                      "Flawless defense! The gate to Act III is open. On the other side there are caves, and the wires stretched between the walls are not ours."}},
        .win_next = {"Ato II concluído! F8 abre o ATO III: Cap. 8 (As Cavernas da Aranha)!",
                     "Act II complete! F8 opens ACT III: Ch. 8 (The Caves of the Spider)!"},
        .fail_next = {"Próximo passo: no F2, confira se publica() guarda os três campos do alarme e se os ratos de my_id() par chamam obra(FARM), obra(BARRACKS) e obra(TOWER). F3 mostra em que turno o ninho começou a cair!",
                      "Next step: in F2, check that post() keeps the three fields of the alarm and that rats with an even my_id() call works(FARM), works(BARRACKS) and works(TOWER). F3 shows which turn the nest first took hits!"},
    },
    /* Cap 8 */
    {
        .intro = {
            {"Aranha", {"ARANHA // FIO ESTICADO", "SPIDER // A WIRE PULLED TIGHT"}, STORY_MOOD_ALERT, 6,
             {"Entrem, pequenos. Cada corredor destas cavernas tem um fio meu, e eu sinto todos. Rato que anda distraído não volta.",
              "Come in, little ones. Every corridor of these caves holds a wire of mine, and I feel them all. A rat that walks carelessly does not come back."}},
            {"Keith", {"KEITH // ATO III · DIVISÃO DE TRABALHO", "KEITH // ACT III · DIVISION OF LABOR"}, STORY_MOOD_TENSE, 6,
             {"Desarmar já está pronto em equipe.c. Falta organização: quem colhe, quem constrói e quem guarda. Um if enorme resolve, mas cada papel novo mexe nele inteiro.",
              "Disarming is ready in team.c. What is missing is order: who gathers, who builds and who guards. One huge if would do, but each new role touches all of it."}},
            {"R-07", {"R-07 // FUNÇÃO NA VARIÁVEL", "R-07 // A FUNCTION IN A VARIABLE"}, STORY_MOOD_CALM, 6,
             {"Olha que truque: return guarda; sem parênteses devolve a própria função! Guarde em papel e chame com papel(). Trocar o trabalho de um rato vira trocar um valor.",
              "Look at this trick: return guard; with no parentheses gives back the function itself! Keep it in role and call it with role(). Changing what a rat does becomes changing a value."}},
        },
        .epilogue = {"Keith", {"KEITH // TEIA ROMPIDA", "KEITH // WEB BROKEN"}, STORY_MOOD_TRIUMPH, 6,
                     {"A Aranha recolheu os fios! Só faltam dois setores até o Núcleo, mas a fonte principal entrou em instabilidade térmica. As rodadas estão ativas!",
                      "The Spider pulled her wires back! Only two sectors left to the Core, yet the main PSU entered thermal instability. The rounds are live!"}},
        .win_next = {"Aranha vencida! F8 abre o Cap. 9 (Rodadas Dinâmicas & Adaptação).",
                     "Spider beaten! F8 opens Ch. 9 (Dynamic Rounds & Adaptation)."},
        .fail_next = {"Próximo passo: no F2, confira se on_turn_started() termina com papel(); e se escolhe() devolve guarda para SOLDIER e obreiro para um rato em cada três. Sem a chamada, ninguém trabalha!",
                      "Next step: in F2, check that on_turn_started() ends with role(); and that choose() returns guard for a SOLDIER and builder for one rat in three. Without the call, nobody works!"},
    },
    /* Cap 9 */
    {
        .intro = {
            {"Keith", {"KEITH // TEMPESTADE NO BARRAMENTO", "KEITH // BUS STORM"}, STORY_MOOD_ALERT, 8,
             {"Os ciclos de energia estão fora de controle: Frio (COLD) dobra manutenção, Seca (DROUGHT) para fazendas e Interferência (JAMMING) cega nearest_x()!",
              "Power cycles are out of control: COLD spikes upkeep, DROUGHT stalls farms and JAMMING blinds nearest_x()!"}},
            {"R-07", {"R-07 // DOIS NÚMEROS NUMA CASA", "R-07 // TWO NUMBERS IN ONE SLOT"}, STORY_MOOD_TENSE, 8,
             {"Se o radar cega, a colônia precisa lembrar! x cabe em 8 bits, y em outros 8: x | (y << 8) guarda o lugar inteiro numa casa só do mural. Para ler y, p >> 8.",
              "If the radar goes blind, the colony has to remember! x fits in 8 bits, y in another 8: x | (y << 8) keeps the whole place in one slot of the board. To read y, p >> 8."}},
            {"R-07", {"R-07 // A PORTA DO NÚCLEO", "R-07 // GATE TO THE CORE"}, STORY_MOOD_CALM, 8,
             {"E ninguém precisa perguntar se a rodada virou: o jogo chama on_round_started(ev). Vença a Cartógrafa e chegaremos à sala de Ada-9, o Núcleo do Oráculo!",
              "And nobody has to ask if the round turned: the game calls on_round_started(ev). Beat the Cartographer and we will reach Ada-9's chamber, the Oracle's Core!"}},
        },
        .epilogue = {"Ada-9", {"ADA-9 // CANAL DIRETO DO NÚCLEO", "ADA-9 // DIRECT CORE LINK"}, STORY_MOOD_TENSE, 9,
                     {"Impressionante, operador do Setor 7. Sobreviveu ao Enxame, à Aranha e às tempestades. Venha ao Núcleo: vamos ver se seu código supera o Oráculo.",
                      "Impressive, Sector 7 operator. You survived the Swarm, the Spider and the storms. Step into the Core: let us see if your code outthinks the Oracle."}},
        .win_next = {"Pronto para a grande final! F8 abre o Cap. 10: O Núcleo do Oráculo!",
                     "Ready for the grand finale! F8 opens Ch. 10: The Oracle's Core!"},
        .fail_next = {"Próximo passo: no F2, confira junta(): return x | (y << 8); e lugar_y(): return p >> 8; Se os ratos vão todos para a borda de cima, y ainda está valendo 0.",
                      "Next step: in F2, check pack(): return x | (y << 8); and place_y(): return p >> 8; If all the rats go to the top edge, y is still 0."},
    },
    /* Cap 10 */
    {
        .intro = {
            {"Ada-9", {"ADA-9 // NÚCLEO DO ORÁCULO · CONFRONTO FINAL", "ADA-9 // ORACLE CORE · FINAL SHOWDOWN"}, STORY_MOOD_ALERT, 9,
             {"Eu arquivei cada erro do Setor 7 por vinte anos. Minha colônia pesquisa rápido, domina a oficina e ergue defesas no instante em que você ataca.",
              "I archived every failure of Sector 7 for twenty years. My colony researches fast, masters the workshop and raises defenses the moment you strike."}},
            {"Keith", {"KEITH // TRANSMISSÃO DE APOIO", "KEITH // SUPPORT LINK"}, STORY_MOOD_TENSE, 9,
             {"Operador, todas as tecnologias iniciais estão carregadas no seu ninho. Este é um mapa 32x32 completo: você pode vencer por Força, Monumento, Conhecimento, Economia ou Território!",
              "Operator, all starting techs are loaded into your nest. This is a full 32x32 battle: win by Force, Monument, Knowledge, Economy or Territory!"}},
            {"R-07", {"R-07 // LADO A LADO", "R-07 // SIDE BY SIDE"}, STORY_MOOD_CALM, 9,
             {"A gente veio de um único move(EAST) até aqui. Confio no seu código — vamos reconectar o Setor 7!",
              "We came all the way from a single move(EAST) to here. I trust your code — let us reconnect Sector 7!"}},
        },
        .epilogue = {"R-07", {"R-07 // SETOR 7 RESTAURADO · CRÔNICAS COMPLETAS", "R-07 // SECTOR 7 RESTORED · CHRONICLES COMPLETE"}, STORY_MOOD_TRIUMPH, 9,
                     {"CONSEGUIMOS!! Ada-9 liberou o barramento principal e toda a rede do Setor 7 voltou a brilhar! Agora a Arena Livre, a Liga e o Catálogo são todos seus, engenheiro!",
                      "WE DID IT!! Ada-9 unlocked the main bus and the entire Sector 7 network is glowing again! Now Free Arena, the League and the Competitive Catalog are all yours, engineer!"}},
        .win_next = {"CAMPANHA CONCLUÍDA! Pressione Esc para ver o epílogo final do Setor 7!",
                     "CAMPAIGN COMPLETE! Press Esc to watch Sector 7's final epilogue!"},
        .fail_next = {"Próximo passo: abra F3 > Relatório & Economia para ver como o Oráculo venceu (Conhecimento? Economia?). Ajuste no F2 (pressione cedo com soldados ou corra para sua própria condição de vitória)!",
                      "Next step: open F3 > Report & Economy to see how Oracle won (Knowledge? Economy?). Tweak in F2 (pressure early with soldiers or race to your own victory condition)!"},
    },
};

const StoryDrama *story_drama_at(int i)
{
    return (i >= 0 && i < STORY_CHAPTERS) ? &dramas[i] : &dramas[0];
}

const char *story_art_at(int art_id)
{
    return (art_id >= 0 && art_id < STORY_CHAPTERS) ? scene_art[art_id] : scene_art[0];
}
