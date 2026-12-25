/* The ladder of hints: the missions on texts, structs and data structures. */
#include "guide/ladder_parts.h"

const LadderRow ladder_structs[] = {
    {.id = "apelido",
     .strategy = {"Guarde cada nome como um texto completo e deixe a comparação para a biblioteca.",
      "Keep each name as a complete text and leave the comparison to the library."},
     .structure = {"Dois vetores de char com uma casa a mais, para a marca do fim.",
      "Two char arrays with one cell to spare, for the end mark."},
     .steps = {"1. leia as letras de cada nome\n"
      "2. ponha o 0 depois da última\n"
      "3. compare: negativo, 1; positivo, 2; zero, 0",
      "1. read the letters of each name\n"
      "2. put the 0 after the last\n"
      "3. compare: negative, 1; positive, 2; zero, 0"}},
    {.id = "recado",
     .strategy = {"Conte começos de palavra, e não espaços.",
      "Count the beginnings of words, not the spaces."},
     .structure = {"O índice da letra e um contador. A letra anterior diz se é um começo.",
      "The index of the letter and a counter. The letter before says if it is a beginning."},
     .steps = {"Para cada letra que não é espaço: se é a primeira do texto ou vem depois de um espaço, conte.",
      "For each letter that is not a space: if it is the first of the text or comes after a space, count."}},
    {.id = "cracha",
     .strategy = {"As letras já estão no lugar. Falta dizer onde o texto acaba.",
      "The letters are already in place. What is missing is saying where the text ends."},
     .structure = {"A variável k já aponta para a próxima casa livre.",
      "The variable k already points to the next free cell."},
     .steps = {"1. copie nome; ponha a arroba; copie setor\n"
      "2. na casa seguinte, ponha a marca do fim",
      "1. copy name; put the at sign; copy sector\n"
      "2. in the next cell, put the end mark"}},
    {.id = "chamada",
     .strategy = {"A ordenação está certa. A troca é que recebe cópias dos endereços.",
      "The sorting is right. It is the swap that receives copies of the addresses."},
     .structure = {"Um char ** para cada casa que troca e um char * de rascunho.",
      "A char ** for each cell that swaps and one spare char *."},
     .steps = {"1. troca recebe o endereço de duas casas\n"
      "2. guarde o texto da primeira; a primeira recebe o da segunda; a segunda, o guardado",
      "1. swap receives the address of two cells\n"
      "2. keep the text of the first; the first takes the second's; the second, the kept one"}},
    {.id = "comando",
     .strategy = {"Corte a linha no próprio lugar e anote só os começos.",
      "Cut the line where it is and write down only the beginnings."},
     .structure = {"A linha, o vetor de endereços e um contador de palavras.",
      "The line, the array of addresses and a counter of words."},
     .steps = {"1. para cada letra: se é espaço, troque pela marca do fim\n"
      "2. senão, se está no início ou depois de uma marca, anote o endereço e conte",
      "1. for each letter: if it is a space, replace it with the end mark\n"
      "2. else, if at the start or after a mark, note the address and count"}},
    {.id = "ficha",
     .strategy = {"A função muda uma cópia da ficha. Entregue a ela a ficha de verdade.",
      "The function changes a copy of the record. Give it the real one."},
     .structure = {"Um ponteiro para a struct. Com ele, os campos se leem com ->.",
      "A pointer to the struct. With it, the fields are read with ->."},
     .steps = {"1. na main: passe o endereço de r\n"
      "2. na função: some a dose à vida da ficha apontada; se há fome, tire 1",
      "1. in main: pass the address of r\n"
      "2. in the function: add the dose to the health of the record pointed at; if there is hunger, take 1"}},
    {.id = "turma",
     .strategy = {"Procure o maior, mas guarde onde ele está, e não uma cópia dele.",
      "Look for the largest, but keep where it is, not a copy of it."},
     .structure = {"Um ponteiro para a ficha com mais fome até agora.",
      "A pointer to the hungriest record so far."},
     .steps = {"1. pior aponta para a primeira ficha\n"
      "2. para cada outra: se tem mais fome, pior aponta para ela\n"
      "3. devolva pior",
      "1. worst points to the first record\n"
      "2. for each other one: if hungrier, worst points to it\n"
      "3. return worst"}},
    {.id = "carga",
     .strategy = {"A etiqueta diz como ler o resto. Decida por ela antes de abrir a union.",
      "The label says how to read the rest. Decide by it before opening the union."},
     .structure = {"A struct com um enum, que é a etiqueta, e uma union, que é o conteúdo.",
      "The struct with an enum, which is the label, and a union, which is the content."},
     .steps = {"1. se é queijo: peças vezes 200\n"
      "2. se é água: litros vezes 1000\n"
      "3. se é caixa: largura vezes altura vezes 10",
      "1. if cheese: pieces times 200\n"
      "2. if water: liters times 1000\n"
      "3. if box: width times height times 10"}},
    {.id = "termometro",
     .strategy = {"Não converta o ponteiro. Leve os bytes para uma variável do tipo certo.",
      "Do not convert the pointer. Take the bytes to a variable of the right type."},
     .structure = {"Um float local, do mesmo tamanho dos bits recebidos.",
      "A local float, the same size as the bits received."},
     .steps = {"1. crie um float vazio\n"
      "2. copie para ele os 4 bytes de bits\n"
      "3. devolva o float",
      "1. create an empty float\n"
      "2. copy the 4 bytes of bits into it\n"
      "3. return the float"}},
    {.id = "carta",
     .strategy = {"Some a ficha e o texto num pedido só.",
      "Add the record and the text in a single request."},
     .structure = {"Um bloco só: a struct, as letras e a marca do fim.",
      "A single block: the struct, the letters and the end mark."},
     .steps = {"1. n = tamanho de s\n"
      "2. peça a struct mais n + 1 bytes\n"
      "3. guarde n; copie o texto para o fim da struct\n"
      "4. devolva o bloco",
      "1. n = length of s\n"
      "2. ask for the struct plus n + 1 bytes\n"
      "3. keep n; copy the text to the end of the struct\n"
      "4. return the block"}},
    {.id = "colonia",
     .strategy = {"Limpe o lugar do rato antes de escrever o estado novo nele.",
      "Clear the rat's place before writing the new state in it."},
     .structure = {"Uma máscara de dois bits, levada até a casa do rato.",
      "A two-bit mask, taken to the rat's place."},
     .steps = {"1. casa = 2 vezes o número do rato\n"
      "2. apague os dois bits dessa casa\n"
      "3. acenda neles o estado novo",
      "1. place = 2 times the rat's number\n"
      "2. clear the two bits of that place\n"
      "3. turn the new state on in them"}},
    {.id = "pilha",
     .strategy = {"Quem fecha precisa ser a última que abriu. Pare no primeiro erro.",
      "Whoever closes must be the last that opened. Stop at the first mistake."},
     .structure = {"Uma pilha: um vetor e o contador topo.",
      "A stack: an array and the counter top."},
     .steps = {"1. se x é positivo: empilhe\n"
      "2. se é negativo: se a pilha está vazia ou o topo é outra válvula, é erro; senão, desempilhe",
      "1. if x is positive: push it\n"
      "2. if negative: if the stack is empty or the top is another valve, it is an error; else, pop"}},
    {.id = "rede",
     .strategy = {"Veja quem entra na pilha sem ser marcado.",
      "See who goes on the stack without being marked."},
     .structure = {"Uma pilha de salas por visitar e um vetor de visitadas.",
      "A stack of rooms to visit and an array of visited ones."},
     .steps = {"1. empilhe a sala 0 e marque\n"
      "2. enquanto há salas na pilha: tire uma; para cada vizinha sem marca: marque, empilhe e conte",
      "1. push room 0 and mark it\n"
      "2. while there are rooms on the stack: take one; for each unmarked neighbor: mark, push and count"}},
    {.id = "ilhas",
     .strategy = {"Cada visita consome uma ilha inteira. Conte quantas visitas são necessárias.",
      "Each visit uses up a whole island. Count how many visits are needed."},
     .structure = {"O vetor de visitadas e um contador de ilhas.",
      "The array of visited rooms and a counter of islands."},
     .steps = {"Para cada sala: se ainda não foi vista, conte uma ilha e visite a partir dela.",
      "For each room: if not seen yet, count one island and visit from it."}},
    {.id = "fila",
     .strategy = {"Quem ainda quer mais volta para o fim. Só quem terminou vai embora.",
      "Whoever still wants more goes back to the end. Only those who finished leave."},
     .structure = {"Uma fila: um vetor, o índice de quem sai e o da próxima vaga.",
      "A queue: an array, the index of who leaves and the one of the next free place."},
     .steps = {"1. enquanto há alguém: tire o primeiro; dê 1 byte\n"
      "2. se ainda quer: ponha no fim; senão: mostre",
      "1. while there is someone: take the first; give 1 byte\n"
      "2. if it still wants more: put it at the end; else: print it"}},
    {.id = "labirinto",
     .strategy = {"Olhe tudo o que está a 1 passo, depois a 2. A primeira chegada já é a menor.",
      "Look at all that is 1 step away, then 2. The first arrival is already the shortest."},
     .structure = {"Uma fila de casas (dois vetores, y e x) e a matriz dist, com -1 em quem não foi visto.",
      "A queue of cells (two arrays, y and x) and the matrix dist, with -1 for the unseen."},
     .steps = {"1. dist da partida = 0; ponha-a na fila\n"
      "2. enquanto a fila não acaba: tire a primeira; para cada vizinho dentro, livre e sem distância: dist = a dela + 1; ponha na fila",
      "1. dist of the start = 0; queue it\n"
      "2. while the queue lasts: take the first; for each neighbor inside, free and with no distance: dist = its own + 1; queue it"}},
    {.id = "visitadas",
     .strategy = {"Ache primeiro em qual dos dois números a casa mora. Depois, em que bit.",
      "First find in which of the two numbers the cell lives. Then, in which bit."},
     .structure = {"Dois unsigned vistos como um vetor de 64 bits.",
      "Two unsigned seen as an array of 64 bits."},
     .steps = {"1. onde = casa dividida por 32; bit = o resto\n"
      "2. se o bit já está aceso: 0\n"
      "3. senão: acenda e devolva 1",
      "1. where = cell divided by 32; bit = the remainder\n"
      "2. if the bit is already on: 0\n"
      "3. else: turn it on and return 1"}},
    {.id = "boot",
     .strategy = {"Ligue só quem não espera ninguém. Cada um que liga pode liberar outros.",
      "Start only those who wait for nobody. Each one that starts may release others."},
     .structure = {"Um contador de espera por serviço e a fila dos que já podem ligar.",
      "A waiting counter per service and the queue of those that may start."},
     .steps = {"Para cada regra em que s vem antes: o outro espera um a menos; se chegou a 0, entra na fila.",
      "For each rule where s comes first: the other waits for one less; if it reached 0, it joins the queue."}},
    {.id = "tabela",
     .strategy = {"Gaveta ocupada pode ser de outra etiqueta. Compare o que há nela.",
      "A taken drawer may hold another label. Compare what is in it."},
     .structure = {"Uma tabela de 64 gavetas, em que 0 quer dizer vazia.",
      "A table of 64 drawers, where 0 means empty."},
     .steps = {"1. g = etiqueta % 64\n"
      "2. enquanto a gaveta tem outra etiqueta: vá para a seguinte\n"
      "3. se tem a mesma: devolva; se está vazia: guarde",
      "1. g = label % 64\n"
      "2. while the drawer holds another label: go to the next\n"
      "3. if it holds the same: return it; if empty: store it"}},
    {.id = "lista",
     .strategy = {"Trate à parte quem entra na frente. Nos outros casos, ache o vizinho de trás.",
      "Treat apart whoever goes in at the front. In the other cases, find the neighbor behind."},
     .structure = {"Nós ligados por ponteiros e um ponteiro que caminha por eles.",
      "Nodes joined by pointers and one pointer that walks along them."},
     .steps = {"1. se a lista é vazia ou o novo vem antes do primeiro: ele é o início\n"
      "2. senão: ande enquanto o próximo é menor; o novo aponta para o próximo; o atual aponta para o novo",
      "1. if the list is empty or the new one comes before the first: it is the start\n"
      "2. else: walk while the next is smaller; the new one points to the next; the current one points to the new"}},
    {.id = "arvore",
     .strategy = {"Peça a mesma resposta aos dois lados e fique com a maior.",
      "Ask both sides for the same answer and keep the larger."},
     .structure = {"A recursão faz o caminho. Bastam dois int, um por lado.",
      "Recursion does the walking. Two int are enough, one per side."},
     .steps = {"1. se não há nó: 0\n"
      "2. e = altura da esquerda; d = altura da direita\n"
      "3. devolva 1 mais a maior",
      "1. if there is no node: 0\n"
      "2. l = height of the left; r = height of the right\n"
      "3. return 1 plus the larger"}},
    {.id = "triagem",
     .strategy = {"Ponha o novo no fim e deixe-o subir enquanto vencer o pai.",
      "Put the new one at the end and let it climb while it beats its parent."},
     .structure = {"O heap, que é uma árvore guardada num vetor.",
      "The heap, which is a tree kept in an array."},
     .steps = {"1. i = a primeira casa livre\n"
      "2. enquanto i não é a raiz e o pai é menor que x: o pai desce para i; i vai para o lugar dele\n"
      "3. guarde x em i",
      "1. i = the first free cell\n"
      "2. while i is not the root and the parent is smaller than x: the parent goes down to i; i goes to its place\n"
      "3. store x at i"}},
    {.id = "pesos",
     .strategy = {"Só vale trocar o caminho conhecido quando o novo sai mais barato.",
      "It is only worth replacing the known path when the new one is cheaper."},
     .structure = {"Um vetor com o menor custo até cada casa e outro com as casas terminadas.",
      "An array with the lowest cost to each cell and another with the finished cells."},
     .steps = {"Melhor(atual, novo): se novo é menor que atual, devolva novo; senão, atual.",
      "Best(current, new): if new is less than current, return new; else, current."}},
    {.id = "estrela",
     .strategy = {"Quem olha só a distância que falta esquece o que já pagou. Some os dois.",
      "Whoever looks only at the distance left forgets what was already paid. Add the two."},
     .structure = {"Os mesmos vetores do Dijkstra. Muda só o número que escolhe a próxima casa.",
      "The same arrays as Dijkstra. Only the number that chooses the next cell changes."},
     .steps = {"Prioridade da casa = custo pago até ela + passos que ainda faltam.",
      "Priority of the cell = cost paid up to it + steps still left."}},
    {.id = "cabos",
     .strategy = {"Suba de pai em pai até alguém que seja pai de si mesmo.",
      "Climb from parent to parent up to someone who is its own parent."},
     .structure = {"O vetor de pais, em que cada casa diz quem está acima.",
      "The array of parents, where each cell says who is above."},
     .steps = {"1. enquanto s não é pai de si mesma: s passa a ser o pai de s\n"
      "2. devolva s",
      "1. while s is not its own parent: s becomes the parent of s\n"
      "2. return s"}},
};
const int ladder_structs_count = (int)(sizeof ladder_structs / sizeof ladder_structs[0]);
