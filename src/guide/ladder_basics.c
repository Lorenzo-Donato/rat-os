/* The ladder of hints: the missions from variables to arrays and bits. */
#include "guide/ladder_parts.h"

const LadderRow ladder_basics[] = {
    {.id = "acordar",
     .strategy = {"Faça a conta no programa, e não de cabeça: assim o número muda se as duplas mudarem.",
      "Do the sum in the program, not in your head: the number then changes if the pairs do."},
     .structure = {"Uma variável int para o resultado. As duas quantidades do enunciado são os fatores.",
      "One int variable for the result. The two amounts in the task are the factors."},
     .steps = {"1. ratos recebe duplas vezes ratos por dupla\n"
      "2. mostre ratos",
      "1. rats takes pairs times rats per pair\n"
      "2. print rats"}},
    {.id = "racao",
     .strategy = {"Primeiro receba os três valores, depois some, e só no fim divida.",
      "First receive the three values, then add them, and only at the end divide."},
     .structure = {"Três variáveis int, uma para cada depósito, ou uma só que vai somando.",
      "Three int variables, one per store, or a single one that keeps adding."},
     .steps = {"1. a, b, c recebem uma leitura cada\n"
      "2. total = soma dos três\n"
      "3. mostre total\n"
      "4. mostre total dividido por 3",
      "1. a, b, c take one reading each\n"
      "2. total = sum of the three\n"
      "3. print total\n"
      "4. print total divided by 3"}},
    {.id = "porta",
     .strategy = {"Separe as três faixas de temperatura e teste uma depois da outra.",
      "Split the temperature into its three ranges and test one after the other."},
     .structure = {"Uma variável int para a leitura. Nenhum vetor: só decisões.",
      "One int variable for the reading. No array: only decisions."},
     .steps = {"1. se t passa de 70: ventilar\n"
      "2. senão, se t está abaixo de 10: aquecer\n"
      "3. senão: ok",
      "1. if t is above 70: ventilate\n"
      "2. else, if t is below 10: heat\n"
      "3. else: ok"}},
    {.id = "saida",
     .strategy = {"Decida a mensagem e o número de saída no mesmo lugar, pois os dois dependem da pressão.",
      "Choose the message and the exit number in the same place, since both depend on the pressure."},
     .structure = {"A leitura num int. O número de saída é o que a main devolve.",
      "The reading in an int. The exit number is what main returns."},
     .steps = {"1. se a pressão passa de 90: mostre falha e devolva 1\n"
      "2. senão: mostre ok e devolva 0",
      "1. if the pressure is above 90: print failure and return 1\n"
      "2. else: print ok and return 0"}},
    {.id = "tipos",
     .strategy = {"Só um resultado sai errado. Descubra em qual conta os dois lados ainda são inteiros.",
      "Only one result comes out wrong. Find the sum where both sides are still integers."},
     .structure = {"Um char para a letra, um int para a divisão inteira e um double para a decimal.",
      "A char for the letter, an int for the whole division and a double for the decimal one."},
     .steps = {"1. inteiro = a dividido por b, os dois int\n"
      "2. decimal = a convertido para double, dividido por b",
      "1. whole = a divided by b, both int\n"
      "2. decimal = a converted to double, divided by b"}},
    {.id = "ronda",
     .strategy = {"Repita a mesma ação n vezes: ler um valor e juntá-lo ao total.",
      "Repeat the same action n times: read a value and add it to the total."},
     .structure = {"Um int para o total, que começa em 0, e um contador para o laço.",
      "An int for the total, which starts at 0, and a counter for the loop."},
     .steps = {"1. soma = 0\n"
      "2. repita n vezes: some a próxima leitura\n"
      "3. mostre a soma",
      "1. sum = 0\n"
      "2. repeat n times: add the next reading\n"
      "3. print the sum"}},
    {.id = "alarme",
     .strategy = {"Teste a leitura antes de usá-la. O -1 encerra e não entra na conta.",
      "Test the reading before using it. The -1 ends it and is not counted."},
     .structure = {"Um int para a leitura de agora e outro para o contador de alarmes.",
      "An int for the current reading and another for the alarm counter."},
     .steps = {"1. leia x\n"
      "2. enquanto x não é -1: se x passa de 100, conte um; leia o próximo x\n"
      "3. mostre o contador",
      "1. read x\n"
      "2. while x is not -1: if x is above 100, count one; read the next x\n"
      "3. print the counter"}},
    {.id = "maior",
     .strategy = {"Compare cada leitura com a maior vista até ali. O começo precisa ser uma leitura de verdade.",
      "Compare each reading with the largest seen so far. It must start from a real reading."},
     .structure = {"Um int para a maior até agora. Não é preciso guardar as outras.",
      "One int for the largest so far. There is no need to keep the others."},
     .steps = {"1. maior = primeira leitura\n"
      "2. repita n - 1 vezes: leia x; se x é maior, maior = x",
      "1. largest = first reading\n"
      "2. repeat n - 1 times: read x; if x is larger, largest = x"}},
    {.id = "escada",
     .strategy = {"Pergunte quantos asteriscos a linha i tem. A resposta é o limite do laço de dentro.",
      "Ask how many asterisks line i has. The answer is the limit of the inner loop."},
     .structure = {"Dois contadores: um para a linha, outro para o caractere dentro dela.",
      "Two counters: one for the line, another for the character inside it."},
     .steps = {"Para cada linha i de 1 a n: mostre i asteriscos; depois, uma quebra de linha.",
      "For each line i from 1 to n: print i asterisks; then one line break."}},
    {.id = "piramide",
     .strategy = {"Escreva uma tabela com a linha, os espaços e as caixas. As fórmulas saem dela.",
      "Write a table with the line, the spaces and the boxes. The formulas come out of it."},
     .structure = {"Um contador de linha e dois laços internos: espaços e caixas.",
      "A line counter and two inner loops: spaces and boxes."},
     .steps = {"Para cada linha i de 0 a n - 1: mostre n - 1 - i espaços; mostre 2 * i + 1 caixas; quebre a linha.",
      "For each line i from 0 to n - 1: print n - 1 - i spaces; print 2 * i + 1 boxes; break the line."}},
    {.id = "terminal",
     .strategy = {"Receba um bit por vez e abra um lugar vazio à direita antes de cada um.",
      "Take one bit at a time and open an empty place on the right before each."},
     .structure = {"Um int que acumula os bits, começando em 0.",
      "One int that gathers the bits, starting at 0."},
     .steps = {"1. codigo = 0\n"
      "2. para cada bit: empurre codigo uma casa para a esquerda; ponha o bit na casa vazia",
      "1. code = 0\n"
      "2. for each bit: push code one place to the left; put the bit in the empty place"}},
    {.id = "area",
     .strategy = {"Quem mostra é a main. A sua função só precisa entregar o resultado a ela.",
      "main does the printing. Your function only has to hand it the result."},
     .structure = {"Os dois parâmetros já são as variáveis de que você precisa.",
      "The two parameters are already the variables you need."},
     .steps = {"1. calcule largura vezes altura\n"
      "2. devolva o resultado, sem mostrar nada",
      "1. work out width times height\n"
      "2. return the result, printing nothing"}},
    {.id = "limita",
     .strategy = {"Resolva primeiro os dois casos fora da faixa. O que sobra já está certo.",
      "Solve the two cases outside the range first. What is left is already right."},
     .structure = {"Nenhuma variável nova: valor, min e max bastam.",
      "No new variable: value, min and max are enough."},
     .steps = {"1. se valor é menor que min: devolva min\n"
      "2. se valor é maior que max: devolva max\n"
      "3. devolva valor",
      "1. if value is below min: return min\n"
      "2. if value is above max: return max\n"
      "3. return value"}},
    {.id = "valor",
     .strategy = {"A função já calcula certo. Procure onde a resposta dela se perde.",
      "The function already works. Look for where its answer gets lost."},
     .structure = {"A variável energia da main, que precisa receber um valor novo a cada custo.",
      "The variable energy of main, which must receive a new value for each cost."},
     .steps = {"Para cada custo: energia passa a ser o que gasta devolve.",
      "For each cost: energy becomes what the function returns."}},
    {.id = "salas",
     .strategy = {"Use as funções prontas sem procurar como foram feitas. Só falta declará-las e contar.",
      "Use the ready functions without looking at how they were made. What is missing is declaring them and counting."},
     .structure = {"Um contador e um laço com o número de salas. O cabeçalho traz as declarações.",
      "A counter and a loop with the number of rooms. The header brings the declarations."},
     .steps = {"1. inclua o cabeçalho sensores.h\n"
      "2. repita uma vez por sala: se a temperatura passa de 30, conte",
      "1. include the header sensores.h\n"
      "2. repeat once per room: if the temperature is above 30, count"}},
    {.id = "mdc",
     .strategy = {"Troque o par (a, b) por outro menor com a mesma resposta, até um deles ser 0.",
      "Swap the pair (a, b) for a smaller one with the same answer, until one of them is 0."},
     .structure = {"Só os dois números. Num laço, mais uma variável para não perder um deles na troca.",
      "Only the two numbers. In a loop, one more variable so that neither is lost in the swap."},
     .steps = {"1. enquanto b não é 0: guarde a % b; a recebe b; b recebe o resto guardado\n"
      "2. devolva a",
      "1. while b is not 0: keep a % b; a takes b; b takes the kept remainder\n"
      "2. return a"}},
    {.id = "losango",
     .strategy = {"A metade de baixo é a de cima ao contrário, sem repetir a linha do meio.",
      "The lower half is the upper one backwards, without repeating the middle line."},
     .structure = {"A função linha já existe. Falta um laço cujo contador desce.",
      "The function line already exists. What is missing is a loop whose counter goes down."},
     .steps = {"Para i de n - 1 descendo até 1: desenhe a linha i com a mesma fórmula da metade de cima.",
      "For i from n - 1 down to 1: draw line i with the same formula as the upper half."}},
    {.id = "senha",
     .strategy = {"O número precisa sobreviver ao fim da chamada. Veja onde ele nasce hoje.",
      "The number must outlive the end of the call. See where it is born today."},
     .structure = {"Uma variável que dura o programa inteiro, mas que só esta função enxerga.",
      "A variable that lasts the whole program, but that only this function sees."},
     .steps = {"1. na primeira vez, numero vale 0\n"
      "2. a cada chamada: some 1 ao mesmo numero e devolva",
      "1. the first time, number is 0\n"
      "2. on each call: add 1 to the same number and return it"}},
    {.id = "quadrado",
     .strategy = {"Escreva no papel o texto que sobra depois da troca. O erro aparece ali.",
      "Write down the text left after the replacement. The mistake shows there."},
     .structure = {"Nenhuma variável: o conserto está nos parênteses do #define.",
      "No variable: the fix is in the parentheses of the #define."},
     .steps = {"1. cada x do texto da macro fica entre parênteses\n"
      "2. o texto inteiro também",
      "1. each x in the macro's text goes between parentheses\n"
      "2. and so does the whole text"}},
    {.id = "portas",
     .strategy = {"Não basta haver um bit em comum: todos os que a porta pede precisam estar no crachá.",
      "One bit in common is not enough: all that the door asks for must be in the badge."},
     .structure = {"Um int serve de lista de sim ou não. A exigência da porta é a máscara.",
      "One int works as a list of yes or no. What the door asks for is the mask."},
     .steps = {"1. comuns = bits que estão no crachá e na porta\n"
      "2. se comuns é igual à porta: 1\n"
      "3. senão: 0",
      "1. common = bits that are in the badge and in the door\n"
      "2. if common equals the door: 1\n"
      "3. else: 0"}},
    {.id = "soma_v",
     .strategy = {"Guarde tudo primeiro. Só depois de ler o limite dá para comparar.",
      "Store everything first. Only after reading the limit can you compare."},
     .structure = {"Um vetor para os números e dois acumuladores: a soma e a contagem.",
      "An array for the numbers and two accumulators: the sum and the count."},
     .steps = {"Para cada i de 0 a n - 1: some v[i]; se v[i] passa do limite, conte.",
      "For each i from 0 to n - 1: add v[i]; if v[i] is above the limit, count."}},
    {.id = "inverter",
     .strategy = {"Ande de trás para a frente e confira qual é a última casa que você preencheu.",
      "Walk backwards and check which was the last cell you filled."},
     .structure = {"O vetor já basta. Muda só o caminho do índice.",
      "The array is enough. Only the way of the index changes."},
     .steps = {"1. i começa na última casa usada, n - 1\n"
      "2. enquanto i não passa de 0 para baixo: mostre v[i]; desça i",
      "1. i starts at the last used cell, n - 1\n"
      "2. while i has not gone below 0: print v[i]; lower i"}},
    {.id = "buscar",
     .strategy = {"Percorra tudo uma vez. Anote só o primeiro lugar e conte todas as vezes.",
      "Go through it all once. Write down only the first place and count every time."},
     .structure = {"Um índice que começa em -1, que quer dizer não achei, e um contador.",
      "An index that starts at -1, which means not found, and a counter."},
     .steps = {"Para cada i: se v[i] é o alvo: conte; se o índice ainda é -1, índice = i.",
      "For each i: if v[i] is the target: count; if the index is still -1, index = i."}},
    {.id = "esteira",
     .strategy = {"Mova começando por um lado em que ninguém seja apagado antes de ser copiado.",
      "Move starting from the side where nobody is erased before being copied."},
     .structure = {"O próprio vetor e uma variável para o último valor.",
      "The array itself and one variable for the last value."},
     .steps = {"1. guarde a última caixa\n"
      "2. da última casa até a segunda: copie a vizinha da esquerda\n"
      "3. ponha a guardada na primeira",
      "1. keep the last box\n"
      "2. from the last cell down to the second: copy the left neighbor\n"
      "3. put the kept one in the first"}},
    {.id = "ordenar",
     .strategy = {"Uma passada leva só o maior ao lugar. Pergunte quantas passadas faltam.",
      "One pass takes only the largest to its place. Ask how many passes are missing."},
     .structure = {"O próprio vetor, um contador de passadas e uma variável para a troca.",
      "The array itself, a counter of passes and one variable for the swap."},
     .steps = {"Repita n - 1 vezes: para cada par de vizinhos: se estão fora de ordem, troque.",
      "Repeat n - 1 times: for each pair of neighbors: if they are out of order, swap."}},
    {.id = "grade",
     .strategy = {"São duas perguntas diferentes: a soma de cada linha e se a casa está na borda.",
      "These are two different questions: the sum of each row, and whether the cell is on the border."},
     .structure = {"Um acumulador que volta a 0 em cada linha, o maior até agora e a soma da borda.",
      "One accumulator that goes back to 0 on each row, the largest so far and the sum of the border."},
     .steps = {"1. para cada linha y: soma = 0; para cada x: some m[y][x]; se a casa é da borda, some também à borda\n"
      "2. no fim da linha, compare a soma com a maior",
      "1. for each row y: sum = 0; for each x: add m[y][x]; if the cell is on the border, add it there too\n"
      "2. at the end of the row, compare the sum with the largest"}},
    {.id = "transposta",
     .strategy = {"A matriz fica como está. Mude só a ordem em que você a visita.",
      "The matrix stays as it is. Change only the order in which you visit it."},
     .structure = {"Os mesmos dois índices, com os laços trocados de lugar.",
      "The same two indices, with the loops swapped around."},
     .steps = {"1. para cada coluna x: para cada linha y: mostre m[y][x]\n"
      "2. depois da coluna, quebre a linha",
      "1. for each column x: for each row y: print m[y][x]\n"
      "2. after the column, break the line"}},
    {.id = "tela",
     .strategy = {"Desenhe tudo na matriz antes de mostrar. O rato vem por último.",
      "Draw everything in the matrix before showing it. The rat comes last."},
     .structure = {"Uma matriz de char, que funciona como uma folha de rascunho.",
      "A matrix of char, which works as a sheet of draft paper."},
     .steps = {"1. para cada casa: se está na primeira ou na última linha ou coluna: parede; senão: chão\n"
      "2. ponha o R na casa dele",
      "1. for each cell: if it is in the first or last row or column: wall; else: floor\n"
      "2. put the R in its cell"}},
    {.id = "tamanho",
     .strategy = {"Pare na marca do fim. O que vem depois dela não é do texto.",
      "Stop at the end mark. What comes after it is not part of the text."},
     .structure = {"Um contador, que também é o índice da letra de agora.",
      "One counter, which is also the index of the current letter."},
     .steps = {"1. n = 0\n"
      "2. enquanto a letra n não é a marca do fim: avance n\n"
      "3. devolva n",
      "1. n = 0\n"
      "2. while letter n is not the end mark: move n on\n"
      "3. return n"}},
    {.id = "habilidades",
     .strategy = {"Teste a ordem de tirar um ofício que o rato já não tinha.",
      "Test the order to take away a trade the rat did not have."},
     .structure = {"Um int, em que cada bit é um ofício, e a máscara f com um só bit aceso.",
      "One int, where each bit is a trade, and the mask f with a single bit on."},
     .steps = {"1. ensinar: acenda o bit\n"
      "2. tirar: mantenha todos, menos esse\n"
      "3. inverter: troque só esse",
      "1. teach: turn the bit on\n"
      "2. take away: keep all but this one\n"
      "3. flip: change only this one"}},
    {.id = "frequencia",
     .strategy = {"Traga cada campo até a casa 0 antes de cortar o resto.",
      "Bring each field to place 0 before cutting off the rest."},
     .structure = {"Um int por campo e, para cada um, a posição e o tamanho em bits.",
      "One int per field and, for each, its position and its size in bits."},
     .steps = {"1. campo = sinal empurrado para a direita até o campo encostar na casa 0\n"
      "2. fique só com os bits do tamanho dele",
      "1. field = signal pushed right until the field touches place 0\n"
      "2. keep only as many bits as its size"}},
};
const int ladder_basics_count = (int)(sizeof ladder_basics / sizeof ladder_basics[0]);
