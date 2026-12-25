/* The ladder of hints: the fields of the Arena. */
#include "guide/ladder_parts.h"

const LadderRow ladder_fields[] = {
    {.id = "passo",
     .concept = {"Cada chamada de on_turn_started é um turno, e em um turno o rato faz uma ação só. move anda uma casa na direção que você passar.",
      "Each call to on_turn_started is one turn, and in one turn the rat does a single action. move walks one cell in the direction you give it."},
     .strategy = {"Olhe de que lado do rato está a marca e mande-o para esse lado.",
      "See on which side of the rat the mark is and send it that way."},
     .structure = {"Nenhuma variável: basta uma chamada com a direção certa.",
      "No variable: one call with the right direction is enough."},
     .steps = {"A cada turno: ande uma casa para o lado da marca.",
      "Every turn: walk one cell towards the mark."}},
    {.id = "curva",
     .concept = {"look(x, y) conta o que há numa casa sem gastar o turno. Com um if, o rato olha primeiro e decide depois.",
      "look(x, y) tells what is in a cell without spending the turn. With an if, the rat looks first and decides afterwards."},
     .strategy = {"São só dois casos: a casa da direita está livre, ou não está. Dê uma ação a cada um.",
      "There are only two cases: the cell on the right is free, or it is not. Give an action to each."},
     .structure = {"Um if e um else. Quem guarda a posição é o jogo: my_x() e my_y().",
      "An if and an else. The game keeps the position: my_x() and my_y()."},
     .steps = {"1. se a casa à direita é chão: ande para a direita\n"
      "2. senão: ande para baixo",
      "1. if the cell to the right is floor: walk right\n"
      "2. else: walk down"}},
    {.id = "entrega",
     .concept = {"A comida só conta depois de entregue. drop funciona com o rato ao lado do ninho, e não em cima dele.",
      "Food only counts once delivered. drop works with the rat beside the nest, not on top of it."},
     .strategy = {"A volta é a ida num espelho: olhe a casa a oeste e decida entre andar e entregar.",
      "The way back is the way there in a mirror: look at the cell to the west and choose between walking and delivering."},
     .structure = {"my_cargo() já diz se a bochecha está cheia. Falta um if para a volta.",
      "my_cargo() already tells whether the cheeks are full. What is missing is an if for the way back."},
     .steps = {"1. se a bochecha está cheia:\n"
      "2. se a casa a oeste é o ninho: entregue a oeste\n"
      "3. senão: ande para oeste",
      "1. if the cheeks are full:\n"
      "2. if the cell to the west is the nest: deliver to the west\n"
      "3. else: walk west"}},
    {.id = "dentes",
     .concept = {"As quatro direções são os números 0, 1, 2 e 3. dx(d) e dy(d) dizem quanto x e y mudam ao dar um passo na direção d.",
      "The four directions are the numbers 0, 1, 2 and 3. dx(d) and dy(d) tell how much x and y change with one step in direction d."},
     .strategy = {"Em vez de escrever o mesmo teste quatro vezes, faça um laço passar pelas direções.",
      "Instead of writing the same test four times, let a loop go through the directions."},
     .structure = {"Um contador d, de 0 a 3, que também é a direção da mordida.",
      "A counter d, from 0 to 3, which is also the direction of the bite."},
     .steps = {"1. para cada direção d de 0 a 3:\n"
      "2. se há um inimigo na casa vizinha: morda em d e encerre o turno",
      "1. for each direction d from 0 to 3:\n"
      "2. if there is an enemy in the next cell: bite towards d and end the turn"}},
    {.id = "caminho",
     .concept = {"Uma função recebe o destino e devolve uma direção. Quem chama não precisa saber como ela decidiu.",
      "A function receives the destination and returns a direction. Whoever calls need not know how it decided."},
     .strategy = {"Compare a sua coluna com a do destino. Quando forem iguais, compare as linhas.",
      "Compare your column with the destination's. When they are equal, compare the rows."},
     .structure = {"Só os parâmetros tx e ty. Um if para cada lado.",
      "Only the parameters tx and ty. One if for each side."},
     .steps = {"1. se o destino está à direita: leste\n"
      "2. se está à esquerda: oeste\n"
      "3. se está abaixo: sul\n"
      "4. senão: norte",
      "1. if the destination is to the right: east\n"
      "2. if to the left: west\n"
      "3. if below: south\n"
      "4. else: north"}},
    {.id = "rota",
     .concept = {"Um vetor guarda vários valores em fila, contados a partir de 0. O turno também é um número que cresce de um em um, e por isso serve de índice.",
      "An array keeps many values in a row, counted from 0. The turn is also a number that grows by one, so it works as an index."},
     .strategy = {"Percorra o mapa com o dedo e anote uma direção por passo.",
      "Trace the map with a finger and write down one direction per step."},
     .structure = {"Um vetor de int com uma casa para cada passo do caminho.",
      "An int array with one cell for each step of the way."},
     .steps = {"1. conte os passos até a marca\n"
      "2. faça o vetor desse tamanho e escreva as direções em ordem\n"
      "3. a cada turno: ande para a direção da casa turno",
      "1. count the steps to the mark\n"
      "2. make the array that size and write the directions in order\n"
      "3. each turn: walk in the direction kept in cell turn"}},
    {.id = "radar",
     .concept = {"Um return devolve um valor só, e uma posição tem dois números. O endereço de uma variável deixa a função escrever nela.",
      "A return gives back a single value, and a position has two numbers. The address of a variable lets the function write into it."},
     .strategy = {"A função já sabe onde está a comida. Falta contar isso a quem chamou.",
      "The function already knows where the food is. What is missing is telling the caller."},
     .structure = {"Dois ponteiros, px e py, que já chegam como parâmetros.",
      "Two pointers, px and py, which already arrive as parameters."},
     .steps = {"1. ao achar a comida em (x, y): escreva x no endereço px e y no endereço py\n"
      "2. devolva que achou",
      "1. on finding food at (x, y): write x at address px and y at address py\n"
      "2. return that it was found"}},
    {.id = "bilhete",
     .concept = {"Um texto é uma fila de letras com uma marca no fim, o '\\0'. Um vetor de textos tem dois índices: qual texto e qual letra.",
      "A text is a row of letters with a mark at the end, the '\\0'. An array of texts has two indices: which text and which letter."},
     .strategy = {"Descubra quando um bilhete acabou. Só nessa hora mude de bilhete.",
      "Find out when a note is over. Only then change to another note."},
     .structure = {"Dois contadores que o rato lembra: b, o bilhete, e i, a letra.",
      "Two counters the rat remembers: b, the note, and i, the letter."},
     .steps = {"1. se a letra atual é a marca do fim: vá para o próximo bilhete e volte à letra 0\n"
      "2. leia a letra e ande\n"
      "3. avance uma letra",
      "1. if the current letter is the end mark: go to the next note and back to letter 0\n"
      "2. read the letter and walk\n"
      "3. move on one letter"}},
    {.id = "migalhas",
     .concept = {"Um rato que colhe vive um ciclo: ir, encher, voltar, entregar. A carga diz em que parte do ciclo ele está.",
      "A rat that gathers lives a cycle: go, fill up, come back, deliver. Its load tells which part of the cycle it is in."},
     .strategy = {"Decida pela carga. Os três depósitos fáceis bastam para cumprir a meta; os outros são opcionais.",
      "Decide by the load. The three easy deposits are enough for the goal; the others are optional."},
     .structure = {"Nenhuma estrutura é necessária: my_cargo() e as funções que você já tem.",
      "No structure is needed: my_cargo() and the functions you already have."},
     .steps = {"1. se a bochecha está cheia: se o ninho está ao lado, entregue; senão, ande até ele\n"
      "2. senão, se há comida ao lado: colha\n"
      "3. senão: ande até a comida",
      "1. if the cheeks are full: if the nest is beside, deliver; else, walk to it\n"
      "2. else, if there is food beside: gather\n"
      "3. else: walk to the food"}},
    {.id = "desvio",
     .concept = {"Num corredor, basta manter uma parede sempre do mesmo lado para não andar em círculo. As direções são números, e somar 1 é virar à direita.",
      "In a corridor, keeping a wall always on the same side is enough not to walk in circles. Directions are numbers, and adding 1 is turning right."},
     .strategy = {"Mude a ordem das tentativas: direita, em frente, esquerda e, por último, voltar.",
      "Change the order of the attempts: right, ahead, left and, last, back."},
     .structure = {"Um vetor com as quatro tentativas e um número lembrado: a direção de agora.",
      "An array with the four attempts and one remembered number: the current direction."},
     .steps = {"1. direção atual = d\n"
      "2. tente d + 1, d, d + 3 e d + 2, nessa ordem, sempre com o resto por 4\n"
      "3. ande na primeira que estiver livre e lembre-se dela",
      "1. current direction = d\n"
      "2. try d + 1, d, d + 3 and d + 2, in that order, always with the remainder by 4\n"
      "3. walk in the first that is free and remember it"}},
    {.id = "fio",
     .concept = {"Numa pilha, o último a entrar é o primeiro a sair. Para voltar pelo mesmo caminho, é essa a ordem: desfaz-se primeiro o último passo.",
      "On a stack, the last in is the first out. To come back the same way, that is the order: the last step is undone first."},
     .strategy = {"Tire o passo do topo e ande para o lado contrário.",
      "Take the step at the top and walk the opposite way."},
     .structure = {"O mural como pilha: shared(0) é a altura, e os passos ficam nas casas seguintes.",
      "The board as a stack: shared(0) is the height, and the steps sit in the next slots."},
     .steps = {"1. topo = altura da pilha\n"
      "2. passo = o que está no topo\n"
      "3. diminua a altura em 1\n"
      "4. ande para o contrário de passo",
      "1. top = the height of the stack\n"
      "2. step = what is at the top\n"
      "3. lower the height by 1\n"
      "4. walk opposite to step"}},
    {.id = "busca",
     .concept = {"A busca em largura olha tudo o que está a 1 passo, depois a 2, depois a 3. A primeira vez que chega a um lugar é pelo caminho mais curto.",
      "Breadth-first search looks at all that is 1 step away, then 2, then 3. The first time it reaches a place is by the shortest path."},
     .strategy = {"Este é o campo em que a busca é a lição. Descubra o que acontece com uma casa nova depois de marcada.",
      "This is the field where the search is the lesson. Find out what happens to a new cell after it is marked."},
     .structure = {"Uma fila: um vetor e dois números, inicio (quem sai) e fim (onde se entra).",
      "A queue: an array and two numbers, the head (who leaves) and the tail (where to enter)."},
     .steps = {"1. enquanto inicio é menor que fim: tire a casa do inicio\n"
      "2. para cada vizinha livre e sem marca: marque-a, anote o primeiro passo e ponha-a no fim da fila",
      "1. while the head is less than the tail: take the cell at the head\n"
      "2. for each free, unmarked neighbor: mark it, note the first step and put it at the tail of the queue"}},
    {.id = "ordens",
     .concept = {"Quando várias pessoas leem a mesma lista, alguém precisa marcar o que já foi pego. O mural é visto por todos os ratos.",
      "When many read the same list, someone must mark what was taken. The board is seen by all rats."},
     .strategy = {"Pegar uma ordem são dois atos: ler e avisar que ela já tem dono.",
      "Taking an order is two acts: reading it and letting others know it has an owner."},
     .structure = {"Um índice no mural, shared(0), que diz qual é a próxima ordem livre.",
      "An index on the board, shared(0), which tells the next free order."},
     .steps = {"1. proxima = shared(0)\n"
      "2. fique com a ordem proxima\n"
      "3. escreva proxima + 1 no mural",
      "1. next = shared(0)\n"
      "2. keep order next\n"
      "3. write next + 1 on the board"}},
    {.id = "estados",
     .concept = {"Um estado é um número que diz o que o rato está fazendo. Na mesma casa, ele age de um jeito na ida e de outro na volta.",
      "A state is a number that tells what the rat is doing. On the same cell, it acts one way going and another coming back."},
     .strategy = {"Liste as fases da viagem. Uma delas ainda não tem nome no código.",
      "List the phases of the trip. One of them has no name in the code yet."},
     .structure = {"Um enum com as fases e uma casa da memória do rato para a atual.",
      "An enum with the phases and a slot of the rat's memory for the current one."},
     .steps = {"1. ao encher a bochecha: passe para VOLTA\n"
      "2. em VOLTA: ande até a porta; ao chegar, passe para ENTREGA",
      "1. when the cheeks fill up: change to VOLTA, the way back\n"
      "2. in VOLTA: walk to the door; on arriving, change to ENTREGA, the delivery"}},
    {.id = "reflexos",
     .concept = {"Uma função pode ficar guardada num vetor, como um número. Assim o estado escolhe a função sem nenhum switch.",
      "A function can be kept in an array, like a number. The state then chooses the function with no switch."},
     .strategy = {"Cada função já diz qual é o próximo estado. Alguém precisa anotar a resposta.",
      "Each function already tells the next state. Someone must write the answer down."},
     .structure = {"A tabela de funções e uma casa da memória com o índice do estado.",
      "The table of functions and one memory slot with the index of the state."},
     .steps = {"1. estado = o que o rato lembra\n"
      "2. chame a função dessa casa da tabela\n"
      "3. lembre o que ela devolveu",
      "1. state = what the rat remembers\n"
      "2. call the function in that cell of the table\n"
      "3. remember what it returned"}},
    {.id = "papeis",
     .concept = {"Um só programa pode fazer trabalhos diferentes: o número de cada rato escolhe a função dele.",
      "A single program can do different jobs: each rat's number chooses its function."},
     .strategy = {"Decida quantos guardam e quantos colhem. Reparta pelo número do rato.",
      "Decide how many guard and how many gather. Share out by the rat's number."},
     .structure = {"Um vetor de funções e o resto da divisão de my_id() pelo tamanho dele.",
      "An array of functions and the remainder of my_id() by its size."},
     .steps = {"1. monte a tabela: um guarda e dois que colhem\n"
      "2. papel = número do rato % 3\n"
      "3. chame a função desse papel",
      "1. set up the table: one guard and two gatherers\n"
      "2. role = the rat's number % 3\n"
      "3. call the function of that role"}},
    {.id = "alarme",
     .concept = {"O jogo chama on_enemy_detected quando um rato vê um inimigo. O que esse rato sabe só chega aos outros pelo mural.",
      "The game calls on_enemy_detected when a rat sees an enemy. What that rat knows only reaches the others through the board."},
     .strategy = {"Publique quando foi e onde foi. Um lugar sem hora engana quem chega depois.",
      "Post when it was and where it was. A place without a time misleads whoever comes later."},
     .structure = {"Três casas do mural: o turno, x e y. O 0 fica reservado para nunca.",
      "Three slots of the board: the turn, x and y. The 0 is reserved for never."},
     .steps = {"Quando avisarem de um inimigo em (x, y): escreva o turno mais 1 na casa 0, x na casa 1 e y na casa 2.",
      "When told of an enemy at (x, y): write the turn plus 1 in slot 0, x in slot 1 and y in slot 2."}},
    {.id = "planos",
     .concept = {"Um plano é uma função inteira. Trocar de plano é trocar qual delas é chamada, sem mexer em nenhuma.",
      "A plan is a whole function. Changing plans is changing which one is called, touching none of them."},
     .strategy = {"Escolha o sinal que separa a hora de colher da hora de defender.",
      "Choose the sign that separates the time to gather from the time to defend."},
     .structure = {"Um if na função que escolhe. enemy_x() vale -1 quando ninguém vê um inimigo.",
      "One if in the function that chooses. enemy_x() is -1 when nobody sees an enemy."},
     .steps = {"1. se alguém vê um inimigo: defender\n"
      "2. senão: colher",
      "1. if anyone sees an enemy: defend\n"
      "2. else: gather"}},
    {.id = "forte",
     .concept = {"Uma obra tem três fases: subir, consertar e reforçar. O jogo só aceita cada ação na fase certa.",
      "A building goes through three phases: raising, repairing and bracing. The game only takes each action in the right phase."},
     .strategy = {"Pergunte antes de agir: falta obra? Está danificada? Só então reforce.",
      "Ask before acting: is work left? Is it damaged? Only then brace it."},
     .structure = {"Nenhuma variável: work_left e integrity respondem em que fase está.",
      "No variable: work_left and integrity tell which phase it is in."},
     .steps = {"1. se há torre inimiga: destrua\n"
      "2. se falta obra: construa\n"
      "3. se está abaixo de 100%: conserte\n"
      "4. senão: reforce",
      "1. if there is an enemy tower: destroy it\n"
      "2. if work is left: build\n"
      "3. if below 100%: repair\n"
      "4. else: brace"}},
    {.id = "vigia",
     .concept = {"Uma armadilha tem dono. A alheia prende o seu rato; a sua prende o dos outros. O engenheiro desarma sem se ferir.",
      "A trap has an owner. Someone else's holds your rat; yours holds theirs. The engineer disarms without harm."},
     .strategy = {"Faça uma coisa por vez, na ordem do corredor: cola, mochila, guarda.",
      "Do one thing at a time, in the order of the corridor: glue, bag, guard."},
     .structure = {"Nenhuma variável: trap_at diz se há perigo na casa da frente.",
      "No variable: trap_at tells whether there is danger in the next cell."},
     .steps = {"1. se a casa da frente tem armadilha alheia: desarme\n"
      "2. se ainda não tem a mochila: ande e pegue\n"
      "3. senão: arme a sua cola",
      "1. if the next cell has someone else's trap: disarm it\n"
      "2. if you do not have the bag yet: walk and take it\n"
      "3. else: set your own glue"}},
    {.id = "folego",
     .concept = {"Cada ação cansa. Entregar no ninho devolve 10 de fôlego, e ficar parado devolve 4. Entregar cedo também é descansar.",
      "Each action is tiring. Delivering at the nest gives 10 breath back, and standing still gives 4. Delivering early is also resting."},
     .strategy = {"Não espere a bochecha encher: veja o que falta primeiro, espaço ou fôlego.",
      "Do not wait for full cheeks: see which runs out first, room or breath."},
     .structure = {"Nenhuma variável: breath() e my_cargo() decidem.",
      "No variable: breath() and my_cargo() decide."},
     .steps = {"1. se acabou o fôlego e há carga: entregue\n"
      "2. senão, se a bochecha encheu: entregue\n"
      "3. senão: colha",
      "1. if out of breath and carrying something: deliver\n"
      "2. else, if the cheeks are full: deliver\n"
      "3. else: gather"}},
    {.id = "remessa",
     .concept = {"O estoque só cresce na entrega, e o recruta só pode ser pago com o que já está no ninho. A ordem dos dois importa.",
      "The stock only grows on delivery, and a recruit can only be paid with what is already in the nest. The order of the two matters."},
     .strategy = {"Conte de trás para a frente: o recrutamento é no último turno, então a entrega vem antes.",
      "Count backwards: recruiting is on the last turn, so the delivery comes before it."},
     .structure = {"Nenhuma variável: stored(), price e round_left() dizem a hora.",
      "No variable: stored(), price and round_left() tell when."},
     .steps = {"1. se a bochecha encheu: entregue\n"
      "2. se o estoque paga um operário: recrute\n"
      "3. senão: colha",
      "1. if the cheeks are full: deliver\n"
      "2. if the stock pays for a worker: recruit\n"
      "3. else: gather"}},
    {.id = "rodadas",
     .concept = {"Cada rodada muda uma regra, e event() diz qual. Na interferência, nearest_x e nearest_y respondem -1 até a rodada virar.",
      "Each round changes a rule, and event() tells which. In a jamming, nearest_x and nearest_y answer -1 until the round turns."},
     .strategy = {"O que não depende da busca continua valendo: o lugar do ninho e o que o rato guardou. Ache as linhas que ainda perguntam a nearest_x.",
      "What does not depend on the search still holds: where the nest is, and what the rat kept. Find the lines that still ask nearest_x."},
     .structure = {"As casas 0 e 1 da memória do rato já guardam a última comida vista. nest_x() e nest_y() não fazem busca.",
      "Places 0 and 1 of the rat's memory already keep the last food seen. nest_x() and nest_y() do not search."},
     .steps = {"1. se a bochecha está cheia: ande até o lugar fixo do ninho\n"
      "2. se vê comida: guarde x e y\n"
      "3. se não vê: ande até o lugar guardado",
      "1. if the cheeks are full: walk to the fixed place of the nest\n"
      "2. if it sees food: keep x and y\n"
      "3. if it does not: walk to the place kept"}},
    {.id = "achados",
     .concept = {"Dar uma nota a cada opção transforma uma escolha difícil numa comparação de números. A nota depende do trabalho do rato.",
      "Giving each option a score turns a hard choice into a comparison of numbers. The score depends on the rat's job."},
     .strategy = {"Pense no que este rato faz o tempo todo e em qual peça mais ajuda nisso.",
      "Think of what this rat does all the time and of which item helps most with it."},
     .structure = {"Nenhuma variável: uma função que devolve um número para cada peça.",
      "No variable: a function that returns a number for each item."},
     .steps = {"1. mochila: a maior nota\n"
      "2. lâmpada: a segunda\n"
      "3. qualquer outra: 0",
      "1. bag: the highest score\n"
      "2. lamp: the second\n"
      "3. anything else: 0"}},
};
const int ladder_fields_count = (int)(sizeof ladder_fields / sizeof ladder_fields[0]);
