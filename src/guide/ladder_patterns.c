/* The ladder of hints: the missions on functions as values, sorting and data. */
#include "guide/ladder_parts.h"

const LadderRow ladder_patterns[] = {
    {.id = "despacho",
     .strategy = {"Confira se a ordem existe antes de usá-la como índice.",
      "Check that the order exists before using it as an index."},
     .structure = {"Um vetor de ponteiros para função, com 3 casas, e um contador de ignoradas.",
      "An array of function pointers, with 3 cells, and a counter of ignored orders."},
     .steps = {"1. para cada par: se a ordem está fora da tabela, conte como ignorada\n"
      "2. senão, chame a função dessa casa",
      "1. for each pair: if the order is outside the table, count it as ignored\n"
      "2. else, call the function in that cell"}},
    {.id = "humor",
     .strategy = {"Um degrau por vez: quem foge ainda passa pelo alerta antes de se acalmar.",
      "One step at a time: whoever flees still goes through alert before calming down."},
     .structure = {"Um enum para o estado de agora. A resposta é o próximo estado.",
      "An enum for the current state. The answer is the next state."},
     .steps = {"FUGINDO: com perigo, continua fugindo; sem perigo, desce para ALERTA.",
      "FLEEING: with danger, keep fleeing; without danger, go down to ALERT."}},
    {.id = "maquina",
     .strategy = {"Desenhe os três estados e as setas. Uma delas ainda não está no código.",
      "Draw the three states and the arrows. One of them is not in the code yet."},
     .structure = {"O ponteiro g->age, que é o próprio estado.",
      "The pointer g->age, which is the state itself."},
     .steps = {"Investiga: se o ruído passa de 5, vire caça; senão, volte a patrulhar.",
      "Investigate: if the noise is above 5, turn to hunting; else, go back to patrolling."}},
    {.id = "eventos",
     .strategy = {"Todos os que assinaram precisam ser avisados, cada um com o seu contexto.",
      "All who subscribed must be told, each with its own context."},
     .structure = {"Dois vetores lado a lado: as funções e os endereços que elas recebem.",
      "Two arrays side by side: the functions and the addresses they receive."},
     .steps = {"Para cada ouvinte i de 0 até antes de n: chame a função i com o contexto i e o evento.",
      "For each listener i from 0 to before n: call function i with context i and the event."}},
    {.id = "cerebro",
     .strategy = {"Pergunte na ordem da urgência: primeiro o perigo, depois a fome.",
      "Ask in order of urgency: first the danger, then the hunger."},
     .structure = {"O tipo Plano, que é um ponteiro para função.",
      "The type Plano, which is a pointer to a function."},
     .steps = {"1. se há perigo: devolva a função foge\n"
      "2. se a energia é menor que 4: a função come\n"
      "3. senão: a função procura",
      "1. if there is danger: return the function that flees\n"
      "2. if energy is below 4: the one that eats\n"
      "3. else: the one that searches"}},
    {.id = "oficio",
     .strategy = {"Não mexa no laço. Crie o ofício que falta e ponha-o na tabela.",
      "Do not touch the loop. Create the missing trade and put it in the table."},
     .structure = {"Uma struct de funções para cada ofício e um vetor de ponteiros para elas.",
      "A struct of functions for each trade and an array of pointers to them."},
     .steps = {"1. escreva a função que rende e a que come do construtor\n"
      "2. junte as duas numa tabela\n"
      "3. ponha o endereço dela na casa 2",
      "1. write the builder's function that yields and the one that eats\n"
      "2. join both in a table\n"
      "3. put its address in cell 2"}},
    {.id = "diario",
     .strategy = {"Cada letra consome um argumento, inclusive a que ainda não é tratada.",
      "Each letter consumes one argument, including the one not handled yet."},
     .structure = {"A lista va_list e o texto que diz o tipo de cada item.",
      "The va_list and the text that tells the type of each item."},
     .steps = {"Para cada letra: d tira um int; s tira um texto; f tira um double e mostra com 1 casa.",
      "For each letter: d takes an int; s takes a text; f takes a double and prints it with 1 decimal."}},
    {.id = "bolha",
     .strategy = {"A troca já acontece. Falta a função contar o que fez.",
      "The swap already happens. What is missing is counting what the function did."},
     .structure = {"O próprio vetor e um contador de trocas.",
      "The array itself and a counter of swaps."},
     .steps = {"1. para cada par de vizinhos: se estão fora de ordem, troque e conte\n"
      "2. devolva a contagem",
      "1. for each pair of neighbors: if out of order, swap and count\n"
      "2. return the count"}},
    {.id = "selecao",
     .strategy = {"Compare cada valor com o menor visto até ali, e não com o primeiro.",
      "Compare each value with the smallest seen so far, not with the first."},
     .structure = {"Um int com a posição do menor.",
      "One int with the position of the smallest."},
     .steps = {"1. onde = a\n"
      "2. para cada i depois de a: se v[i] é menor que v[onde], onde = i\n"
      "3. devolva onde",
      "1. where = a\n"
      "2. for each i after a: if v[i] is less than v[where], where = i\n"
      "3. return where"}},
    {.id = "encaixe",
     .strategy = {"Um empurrão só não basta: continue até achar alguém menor ou o começo.",
      "A single push is not enough: go on until you find a smaller one or the start."},
     .structure = {"Uma variável com a peça nova e o próprio vetor.",
      "One variable with the new piece and the array itself."},
     .steps = {"1. x = v[i]\n"
      "2. enquanto há vizinho à esquerda e ele é maior: empurre-o para a direita; i anda para a esquerda\n"
      "3. ponha x no buraco",
      "1. x = v[i]\n"
      "2. while there is a left neighbor and it is larger: push it to the right; i moves left\n"
      "3. put x in the gap"}},
    {.id = "salto",
     .strategy = {"É o mesmo encaixe. O vizinho é que mora a salto casas de distância.",
      "It is the same insertion. It is the neighbor that lives a gap away."},
     .structure = {"O próprio vetor e a peça de agora numa variável.",
      "The array itself and the current piece in a variable."},
     .steps = {"1. para cada i a partir de salto: x = v[i]; k = i\n"
      "2. enquanto k alcança o salto e o de trás é maior: ele vem para k; k recua um salto\n"
      "3. x entra em k",
      "1. for each i from the gap on: x = v[i]; k = i\n"
      "2. while k reaches the gap and the one behind is larger: it comes to k; k steps back a gap\n"
      "3. x goes into k"}},
    {.id = "intercala",
     .strategy = {"Copie sempre o menor dos dois da frente. No fim, sobra uma das filas.",
      "Always copy the smaller of the two in front. At the end, one of the rows is left."},
     .structure = {"Um bloco para n + m inteiros e três índices, um para cada vetor.",
      "A block for n + m integers and three indices, one for each array."},
     .steps = {"1. enquanto as duas têm alguém: copie o menor da frente e avance nela\n"
      "2. copie o resto da que sobrou",
      "1. while both have someone: copy the smaller front one and move on in it\n"
      "2. copy the rest of the one left"}},
    {.id = "pivo",
     .strategy = {"O pivô fica no fim até a separação acabar. Depois ele precisa ir para o meio.",
      "The pivot stays at the end until the split is over. Then it must go to the middle."},
     .structure = {"O índice lugar, que marca onde acabam os menores.",
      "The index place, which marks where the smaller ones end."},
     .steps = {"1. para cada valor: se é menor que o pivô, troque com lugar e avance lugar\n"
      "2. no fim, troque o pivô com quem está em lugar",
      "1. for each value: if less than the pivot, swap it with place and move place on\n"
      "2. at the end, swap the pivot with whoever is at place"}},
    {.id = "gavetas",
     .strategy = {"Cada gaveta diz quantas vezes escrever aquele valor, e não só se ele existe.",
      "Each drawer says how many times to write that value, not only whether it exists."},
     .structure = {"Um vetor de 10 contadores.",
      "An array of 10 counters."},
     .steps = {"1. conte cada valor na sua gaveta\n"
      "2. para cada x de 0 a 9: enquanto a gaveta não esvazia, escreva x e tire um",
      "1. count each value in its drawer\n"
      "2. for each x from 0 to 9: while the drawer is not empty, write x and take one out"}},
    {.id = "baldes",
     .strategy = {"Distribua pela dezena e mantenha cada balde em ordem ao receber alguém.",
      "Share out by tens and keep each bucket in order as it receives someone."},
     .structure = {"Uma matriz com 10 baldes e um contador para cada um.",
      "A matrix with 10 buckets and a counter for each."},
     .steps = {"1. para cada x: d = x dividido por 10; empurre os maiores do balde d; ponha x no buraco\n"
      "2. copie os baldes de volta, do 0 ao 9",
      "1. for each x: d = x divided by 10; push the larger ones in bucket d; put x in the gap\n"
      "2. copy the buckets back, from 0 to 9"}},
    {.id = "comparador",
     .strategy = {"A ordem está certa. Falta trocar o elemento inteiro, com todos os bytes.",
      "The order is right. What is missing is swapping the whole element, with all its bytes."},
     .structure = {"Um ponteiro para bytes. O elemento i começa em i * bytes.",
      "A pointer to bytes. Element i starts at i * bytes."},
     .steps = {"Se cmp diz que o primeiro vem depois: para cada byte k do elemento, troque o k de um com o k do outro.",
      "If cmp says the first comes later: for each byte k of the element, swap k of one with k of the other."}},
    {.id = "degraus",
     .strategy = {"Antes de calcular, veja se a resposta já foi guardada.",
      "Before working it out, see whether the answer was already kept."},
     .structure = {"Um vetor com uma casa para cada n, começando em 0.",
      "An array with one cell for each n, starting at 0."},
     .steps = {"1. casos pequenos: responda direto\n"
      "2. se a casa n está vazia: guarde nela a soma dos três degraus anteriores\n"
      "3. devolva a casa n",
      "1. small cases: answer at once\n"
      "2. if cell n is empty: keep in it the sum of the three steps before\n"
      "3. return cell n"}},
    {.id = "colunas",
     .strategy = {"Leve os quatro campos, sempre com o mesmo índice. Depois conte nas colunas.",
      "Take all four fields, always with the same index. Then count in the columns."},
     .structure = {"Uma struct com um vetor para cada campo.",
      "A struct with one array for each field."},
     .steps = {"1. para cada rato i: copie cada campo para a casa i da sua coluna\n"
      "2. famintos: conte os i com fome acima de 5 e energia abaixo de 4",
      "1. for each rat i: copy each field to cell i of its column\n"
      "2. hungry: count each i with hunger above 5 and energy below 4"}},
    {.id = "sistemas",
     .strategy = {"Escreva um laço que faça só uma coisa e chame-o depois dos outros.",
      "Write a loop that does only one thing and call it after the others."},
     .structure = {"Só as colunas energia e vx.",
      "Only the columns energy and vx."},
     .steps = {"1. cansa: para cada rato: se vx não é 0, tire 1 de energia\n"
      "2. passo: move, bate e, por último, cansa",
      "1. tire: for each rat: if vx is not 0, take 1 energy\n"
      "2. step: move, bounce and, last, tire"}},
    {.id = "lotes",
     .strategy = {"Entregue trechos inteiros, e cuide do último, que pode ser menor.",
      "Hand over whole stretches, and mind the last one, which may be shorter."},
     .structure = {"Um índice que avança de lote em lote e o tamanho do trecho.",
      "An index that moves one batch at a time and the size of the stretch."},
     .steps = {"Enquanto i não chegou a n: k = o menor entre lote e o que falta; chame f no trecho; avance i.",
      "While i has not reached n: k = the smaller of batch and what is left; call f on the stretch; move i on."}},
};
const int ladder_patterns_count = (int)(sizeof ladder_patterns / sizeof ladder_patterns[0]);
