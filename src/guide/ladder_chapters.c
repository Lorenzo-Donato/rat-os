/* The ladder of hints: the chapters of the story. */
#include "guide/ladder_parts.h"

const LadderRow ladder_chapters[] = {
    {.id = "cap01",
     .concept = {"A comida só conta quando chega ao ninho. O rato vive um ciclo: ir, encher a bochecha, voltar e entregar.",
      "Food only counts when it reaches the nest. The rat lives a cycle: go, fill its cheeks, come back and deliver."},
     .strategy = {"O rato já faz a ida. A volta é a mesma coisa num espelho, com o oeste no lugar do leste.",
      "The rat already does the way there. The way back is the same in a mirror, with west in place of east."},
     .structure = {"Nenhuma variável: my_cargo() diz se é hora de voltar.",
      "No variable: my_cargo() tells when it is time to come back."},
     .steps = {"1. com a bochecha cheia: se a casa a oeste é o ninho, entregue a oeste\n"
      "2. senão, ande para oeste",
      "1. with full cheeks: if the cell to the west is the nest, deliver to the west\n"
      "2. else, walk west"}},
    {.id = "cap02",
     .concept = {"As direções são os números de 0 a 3. Um laço passa pelas quatro, e dx(d) e dy(d) dizem qual casa fica em cada uma.",
      "Directions are the numbers 0 to 3. A loop goes through all four, and dx(d) and dy(d) tell which cell lies in each."},
     .strategy = {"Olhe em volta antes de andar. Quem morde não anda no mesmo turno.",
      "Look around before walking. Whoever bites does not walk on the same turn."},
     .structure = {"Um contador d, que também é a direção do ataque.",
      "A counter d, which is also the direction of the attack."},
     .steps = {"1. para cada direção d de 0 a 3: se há um inimigo na casa vizinha, morda em d e encerre o turno\n"
      "2. se nenhum estava ao lado: siga a patrulha",
      "1. for each direction d from 0 to 3: if there is an enemy in the next cell, bite towards d and end the turn\n"
      "2. if none was beside: go on patrolling"}},
    {.id = "cap03",
     .concept = {"Um rato novo custa bytes agora e devolve bytes depois. Quanto mais cedo ele nasce, mais viagens faz.",
      "A new rat costs bytes now and gives bytes back later. The earlier it is born, the more trips it makes."},
     .strategy = {"Gaste o estoque em operários enquanto houver lugar. Colher bem vem antes de lutar.",
      "Spend the stock on workers while there is room. Gathering well comes before fighting."},
     .structure = {"Nenhuma variável: population(), population_max(), stored() e price() dão os números.",
      "No variable: population(), population_max(), stored() and price() give the numbers."},
     .steps = {"A cada turno da colônia: se há lugar para mais um rato e o estoque paga o preço, recrute um operário.",
      "On each turn of the colony: if there is room for one more rat and the stock pays the price, recruit a worker."}},
    {.id = "cap04",
     .concept = {"Quem mantém uma parede sempre do mesmo lado percorre o corredor inteiro sem repetir o círculo. Para isso, basta lembrar a última direção.",
      "Whoever keeps a wall always on the same side covers the whole corridor without repeating the circle. Remembering the last direction is enough."},
     .strategy = {"Tente virar para o lado da parede antes de seguir em frente.",
      "Try turning towards the wall before going ahead."},
     .structure = {"Uma casa da memória com a direção e um vetor com a ordem das tentativas.",
      "One memory slot with the direction and an array with the order of the attempts."},
     .steps = {"1. d = última direção\n"
      "2. tente direita, em frente, esquerda e volta: d + 1, d, d + 3, d + 2\n"
      "3. ande na primeira livre e lembre-se dela",
      "1. d = last direction\n"
      "2. try right, ahead, left and back: d + 1, d, d + 3, d + 2\n"
      "3. walk in the first free one and remember it"}},
    {.id = "cap05",
     .concept = {"O limite é de turnos, e não de método: qualquer caminho de até 22 passos serve. A busca em largura acha o mais curto em qualquer mapa.",
      "The limit is on turns, not on the method: any path of up to 22 steps will do. Breadth-first search finds the shortest one on any map."},
     .strategy = {"Se a busca ainda parece difícil, conte os passos no mapa e siga uma rota escrita num vetor. Para um programa que sirva a outros mapas, complete a busca.",
      "If the search still looks hard, count the steps on the map and follow a route written in an array. For a program that works on other maps, finish the search."},
     .structure = {"Uma fila de casas (um vetor, inicio e fim) e um vetor com o primeiro passo até cada casa.",
      "A queue of cells (an array, a head and a tail) and an array with the first step to each cell."},
     .steps = {"1. para cada vizinha livre e ainda sem primeiro passo:\n"
      "2. se saiu da origem, o primeiro passo é esta direção; senão, é o mesmo da casa de onde veio\n"
      "3. ponha a vizinha no fim da fila",
      "1. for each free neighbor with no first step yet:\n"
      "2. if it came from the origin, the first step is this direction; else, it is the same as the cell it came from\n"
      "3. put the neighbor at the tail of the queue"}},
    {.id = "cap06",
     .concept = {"Uma função devolve um valor só. Para responder x e y, ela escreve nos endereços que recebeu.",
      "A function returns a single value. To answer x and y, it writes to the addresses it received."},
     .strategy = {"Primeiro faça a procura responder. Só depois ligue as obras.",
      "First make the search answer. Only then turn on the building."},
     .structure = {"Dois ponteiros para int e um bool que diz se achou.",
      "Two pointers to int and a bool that tells whether it was found."},
     .steps = {"1. escreva a coluna do mais próximo no endereço x e a linha no endereço y\n"
      "2. devolva verdadeiro se a coluna não é negativa",
      "1. write the column of the nearest at address x and its row at address y\n"
      "2. return true if the column is not negative"}},
    {.id = "cap07",
     .concept = {"Valores que só fazem sentido juntos ficam numa struct. O mural só guarda números, então cada campo vai para uma casa.",
      "Values that only make sense together go in a struct. The board only keeps numbers, so each field goes in one slot."},
     .strategy = {"Avise primeiro e defenda depois: sem o alarme no mural, só quem viu o inimigo reage.",
      "Warn first and defend afterwards: with no alarm on the board, only whoever saw the enemy reacts."},
     .structure = {"A struct do alarme, com turno, x e y, e três casas do mural.",
      "The struct of the alarm, with turn, x and y, and three slots of the board."},
     .steps = {"1. publique cada campo do alarme numa casa\n"
      "2. metade dos ratos, quando estão sem carga, trabalha nas obras antes de colher",
      "1. post each field of the alarm in a slot\n"
      "2. half the rats, when carrying nothing, work on the buildings before gathering"}},
    {.id = "cap08",
     .concept = {"Uma função também é um valor: pode ser devolvida, guardada numa variável e chamada depois.",
      "A function is a value too: it can be returned, kept in a variable and called later."},
     .strategy = {"Separe quem guarda, quem constrói e quem colhe. A escolha é por rato, e não por turno.",
      "Split who guards, who builds and who gathers. The choice is by rat, not by turn."},
     .structure = {"Um ponteiro para função e o resto da divisão do número do rato.",
      "A pointer to a function and the remainder of the rat's number."},
     .steps = {"1. se é soldado: guarda\n"
      "2. se o número do rato é múltiplo de 3: obreiro\n"
      "3. senão: coletor\n"
      "4. no fim do turno: chame a função escolhida",
      "1. if a soldier: guard\n"
      "2. if the rat's number is a multiple of 3: builder\n"
      "3. else: gatherer\n"
      "4. at the end of the turn: call the chosen function"}},
    {.id = "cap09",
     .concept = {"Um int tem 32 bits, e uma coordenada de 0 a 31 usa só 5. Dois números pequenos cabem em um só.",
      "An int has 32 bits, and a coordinate from 0 to 31 uses only 5. Two small numbers fit in one."},
     .strategy = {"Guarde o lugar da comida quando ainda a vê. Na interferência, leia o que está no mural.",
      "Keep the place of the food while you still see it. Under jamming, read what is on the board."},
     .structure = {"Um número só, com x nos 8 bits de baixo e y nos 8 seguintes.",
      "A single number, with x in the lower 8 bits and y in the next 8."},
     .steps = {"1. juntar: empurre y 8 casas para a esquerda e junte x\n"
      "2. separar x: fique com os 8 bits de baixo\n"
      "3. separar y: empurre 8 casas para a direita",
      "1. pack: push y 8 places to the left and join x\n"
      "2. take x out: keep the lower 8 bits\n"
      "3. take y out: push 8 places to the right"}},
    {.id = "cap10",
     .concept = {"A última batalha não pede nada novo. Ela pede que as peças dos outros capítulos trabalhem juntas.",
      "The last battle asks for nothing new. It asks for the pieces of the other chapters to work together."},
     .strategy = {"Comece pela economia, que paga o resto. Acrescente uma peça por vez e compare os resultados.",
      "Start with the economy, which pays for the rest. Add one piece at a time and compare the results."},
     .structure = {"Papéis por função (capítulo 8), o mural para avisos (7 e 9) e o estoque para decidir o que comprar (3 e 6).",
      "Roles by function (chapter 8), the board for warnings (7 and 9) and the stock to decide what to buy (3 and 6)."},
     .steps = {"1. no turno da colônia: recrute enquanto o estoque cresce; depois, pesquise\n"
      "2. cada rato: escolhe o papel; defende se há alarme recente; constrói se há material; senão, colhe\n"
      "3. a cada rodada nova: reveja só o que a regra mudou",
      "1. on the colony's turn: recruit while the stock grows; then, research\n"
      "2. each rat: chooses its role; defends if there is a recent alarm; builds if there is material; else, gathers\n"
      "3. on each new round: revise only what the rule changed"}},
};
const int ladder_chapters_count = (int)(sizeof ladder_chapters / sizeof ladder_chapters[0]);
