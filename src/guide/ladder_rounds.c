/* The ladder of hints: the rounds of a battle, by the name of their kind. */
#include "guide/ladder_parts.h"

const LadderRow ladder_rounds[] = {
    {.id = "calm",
     .concept = {"Nenhuma regra mudou. É a hora de investir, porque o que você compra agora rende nas próximas rodadas.",
      "No rule has changed. It is the time to invest, because what you buy now pays off in the next rounds."},
     .strategy = {"Faça a entrega ficar mais rápida: menos turnos entre encher a bochecha e chegar ao ninho.",
      "Make deliveries faster: fewer turns between filling the cheeks and reaching the nest."},
     .structure = {"Nenhuma nova. Para repartir trabalho entre muitos ratos, uma lista de ordens no mural é opcional.",
      "None new. To share work among many rats, a list of orders on the board is optional."},
     .steps = {"1. se há lugar e estoque: recrute\n"
      "2. cada rato: vazio, colhe; cheio, entrega",
      "1. if there is room and stock: recruit\n"
      "2. each rat: empty, gathers; full, delivers"},
     .partial = {"if (my_cargo() == cargo_max()) { walk_to(nest_x(), nest_y()); return; }",
      "if (my_cargo() == cargo_max()) { walk_to(nest_x(), nest_y()); return; }"}},
    {.id = "cavein",
     .concept = {"Um desabamento pôs paredes novas no mapa. O caminho decorado pode estar fechado, mas quem olha a casa da frente antes de andar não trava.",
      "A cave-in put new walls on the map. A learned path may be closed, but whoever looks at the next cell before walking does not get stuck."},
     .strategy = {"Olhe antes de andar. Se está fechado, tente o outro eixo; se também está, dê a volta na parede.",
      "Look before walking. If closed, try the other axis; if that is closed too, go around the wall."},
     .structure = {"Uma casa da memória com a última direção basta. Para o caminho mais curto, uma busca com fila é opcional.",
      "One memory slot with the last direction is enough. For the shortest path, a search with a queue is optional."},
     .steps = {"1. d = direção do destino\n"
      "2. se a casa em d está livre: ande\n"
      "3. senão: tente d + 1, d + 3 e d + 2 (com o resto por 4) e ande na primeira livre",
      "1. d = direction of the destination\n"
      "2. if the cell in d is free: walk\n"
      "3. else: try d + 1, d + 3 and d + 2 (remainder by 4) and walk in the first free one"},
     .partial = {"if (look(my_x() + dx(d), my_y() + dy(d)) == WALL) { d = (d + 1) % 4; }",
      "if (look(my_x() + dx(d), my_y() + dy(d)) == WALL) { d = (d + 1) % 4; }"}},
    {.id = "opening",
     .concept = {"Uma parede caiu, e pode haver um caminho mais curto. O seu programa continua funcionando: aproveitar o atalho é uma melhora, e não uma obrigação.",
      "A wall fell, and there may be a shorter path. Your program still works: using the shortcut is an improvement, not a duty."},
     .strategy = {"Olhe o mapa e veja se a abertura fica entre a comida e o ninho. Se não fica, não mude nada.",
      "Look at the map and see if the opening lies between the food and the nest. If not, change nothing."},
     .structure = {"Nenhuma para uma regra simples. Uma busca com fila acha o atalho em qualquer mapa e é opcional.",
      "None for a simple rule. A search with a queue finds the shortcut on any map and is optional."},
     .steps = {"1. se a casa na direção do destino está livre: ande por ela\n"
      "2. só contorne quando houver parede",
      "1. if the cell towards the destination is free: walk through it\n"
      "2. only go around when there is a wall"},
     .partial = {"if (can_step(d)) { move(d); return; }",
      "if (can_step(d)) { move(d); return; }"}},
    {.id = "feast",
     .concept = {"Apareceu comida nova. Ela é de quem chega primeiro, então a distância vale mais do que a quantidade.",
      "New food appeared. It belongs to whoever arrives first, so distance is worth more than amount."},
     .strategy = {"Mande cada rato vazio à comida mais próxima dele, e não todos à mesma.",
      "Send each empty rat to the food nearest to it, not all to the same one."},
     .structure = {"Um int para a menor distância até agora. Uma fila de prioridade é opcional, para muitos depósitos.",
      "One int for the shortest distance so far. A priority queue is optional, for many deposits."},
     .steps = {"1. para cada depósito à vista: distância = colunas + linhas até ele\n"
      "2. fique com o de menor distância\n"
      "3. ande até lá",
      "1. for each deposit in sight: distance = columns + rows to it\n"
      "2. keep the one with the shortest distance\n"
      "3. walk there"},
     .partial = {"int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS); if (x >= 0) { walk_to(x, y); return; }",
      "int x = nearest_x(CRUMBS), y = nearest_y(CRUMBS); if (x >= 0) { walk_to(x, y); return; }"}},
    {.id = "drought",
     .concept = {"As fazendas pararam de render, e a manutenção continua. O estoque só cresce com o que os ratos trazem.",
      "The farms stopped yielding, and upkeep goes on. The stock only grows with what the rats bring."},
     .strategy = {"Pare de comprar o que não rende logo e ponha os ratos das fazendas para colher.",
      "Stop buying what does not pay off soon and set the farm rats to gather."},
     .structure = {"Nenhuma: stored() e event() bastam.",
      "None: stored() and event() are enough."},
     .steps = {"1. se é seca: guarde bytes para a manutenção\n"
      "2. quem ia plantar: colhe no depósito mais próximo",
      "1. if there is a drought: keep bytes for upkeep\n"
      "2. whoever was going to farm: gathers at the nearest deposit"},
     .partial = {"if (event() == DROUGHT && stored() < 2 * price(WORKER)) { return; }",
      "if (event() == DROUGHT && stored() < 2 * price(WORKER)) { return; }"}},
    {.id = "blackout",
     .concept = {"Os ratos veem menos longe. Quem depende de ver a comida para escolher o caminho fica parado; quem se lembra do lugar continua.",
      "The rats see less far. Whoever needs to see the food to choose the way stands still; whoever remembers the place goes on."},
     .strategy = {"Quando achar comida, anote onde ela fica. No apagão, vá ao último lugar anotado.",
      "When you find food, note where it is. In the blackout, go to the last place noted."},
     .structure = {"Duas casas de memória, para x e y. Uma tabela com muitos lugares é opcional.",
      "Two memory slots, for x and y. A table with many places is optional."},
     .steps = {"1. se vejo comida: lembre x + 1 e y + 1 (o 0 quer dizer nada anotado)\n"
      "2. senão, se há algo anotado: ande até lá\n"
      "3. ao chegar lá sem ver comida: apague a nota, e siga explorando",
      "1. if I see food: remember x + 1 and y + 1 (0 means nothing noted)\n"
      "2. else, if something is noted: walk there\n"
      "3. on arriving with no food in sight: clear the note, and go on exploring"},
     .partial = {"if (nearest_x(CRUMBS) >= 0) { remember(0, nearest_x(CRUMBS) + 1); remember(1, nearest_y(CRUMBS) + 1); }",
      "if (nearest_x(CRUMBS) >= 0) { remember(0, nearest_x(CRUMBS) + 1); remember(1, nearest_y(CRUMBS) + 1); }"}},
    {.id = "jamming",
     .concept = {"As funções que procuram pelo mapa pararam de responder. look continua funcionando nas casas que o rato vê.",
      "The functions that search the map stopped answering. look still works on the cells the rat sees."},
     .strategy = {"Compare a sua posição com a do ninho, que não mudou, e ande um eixo por vez.",
      "Compare your position with the nest's, which has not changed, and walk one axis at a time."},
     .structure = {"Nenhuma para voltar ao ninho. Uma busca própria, com fila, é opcional.",
      "None to come back to the nest. A search of your own, with a queue, is optional."},
     .steps = {"1. se o ninho está à direita: leste; à esquerda: oeste\n"
      "2. na mesma coluna: sul ou norte\n"
      "3. se a casa está fechada: dê a volta",
      "1. if the nest is to the right: east; to the left: west\n"
      "2. in the same column: south or north\n"
      "3. if the cell is closed: go around"},
     .partial = {"int d = nest_x() > my_x() ? EAST : nest_x() < my_x() ? WEST : nest_y() > my_y() ? SOUTH : NORTH;",
      "int d = nest_x() > my_x() ? EAST : nest_x() < my_x() ? WEST : nest_y() > my_y() ? SOUTH : NORTH;"}},
    {.id = "cold",
     .concept = {"O frio gasta mais fôlego a cada ação. Um rato sem fôlego não age, e um rato parado no caminho atrapalha os outros.",
      "The cold takes more breath for each action. A rat with no breath does not act, and one standing in the way hinders the others."},
     .strategy = {"Faça viagens mais curtas e volte antes de o fôlego acabar. Entregar também descansa.",
      "Make shorter trips and come back before the breath runs out. Delivering is also resting."},
     .structure = {"Nenhuma: breath() e a distância até o ninho bastam.",
      "None: breath() and the distance to the nest are enough."},
     .steps = {"1. d = colunas + linhas até o ninho\n"
      "2. com carga, se o fôlego não passa muito de d: volte e entregue\n"
      "3. senão: siga colhendo",
      "1. d = columns + rows to the nest\n"
      "2. when loaded, if the breath is not much above d: come back and deliver\n"
      "3. else: go on gathering"},
     .partial = {"if (my_cargo() > 0 && breath() <= distance(nest_x(), nest_y()) + 2) { walk_to(nest_x(), nest_y()); return; }",
      "if (my_cargo() > 0 && breath() <= distance(nest_x(), nest_y()) + 2) { walk_to(nest_x(), nest_y()); return; }"}},
    {.id = "swarm",
     .concept = {"Insetos entram no mapa e atacam as duas colônias. Um rato carregado que morre perde a viagem inteira.",
      "Bugs enter the map and attack both colonies. A loaded rat that dies loses the whole trip."},
     .strategy = {"Antes de andar, olhe as quatro casas vizinhas. Morda se houver inseto; carregado, prefira voltar.",
      "Before walking, look at the four cells around. Bite if there is a bug; when loaded, prefer to come back."},
     .structure = {"Um contador de 0 a 3 para as direções. Um alarme no mural é opcional.",
      "A counter from 0 to 3 for the directions. An alarm on the board is optional."},
     .steps = {"1. para cada direção d: se há inimigo ao lado, morda em d e encerre o turno\n"
      "2. senão: siga o plano de antes",
      "1. for each direction d: if there is an enemy beside, bite towards d and end the turn\n"
      "2. else: follow the plan from before"},
     .partial = {"if (unit_at(my_x() + dx(d), my_y() + dy(d)) == ENEMY) { attack(d); return; }",
      "if (unit_at(my_x() + dx(d), my_y() + dy(d)) == ENEMY) { attack(d); return; }"}},
    {.id = "sale",
     .concept = {"Os preços caíram nesta rodada. Uma compra que já estava no plano sai mais barata agora.",
      "Prices fell on this round. A purchase already in the plan is cheaper now."},
     .strategy = {"Compre o que ainda vai render: mais ratos, se há lugar para eles. Guarde o bastante para a manutenção.",
      "Buy what will still pay off: more rats, if there is room for them. Keep enough for upkeep."},
     .structure = {"Nenhuma: price() e stored() dão os números.",
      "None: price() and stored() give the numbers."},
     .steps = {"1. sobra = estoque - manutenção\n"
      "2. se a sobra paga um operário e há lugar: recrute",
      "1. spare = stock - upkeep\n"
      "2. if the spare pays for a worker and there is room: recruit"},
     .partial = {"if (stored() - 4 >= price(WORKER) && population() < population_max()) recruit(WORKER);",
      "if (stored() - 4 >= price(WORKER) && population() < population_max()) recruit(WORKER);"}},
};
const int ladder_rounds_count = (int)(sizeof ladder_rounds / sizeof ladder_rounds[0]);
