/* The ladder of hints: the problems of the Catalog. */
#include "guide/ladder_parts.h"

const LadderRow ladder_problems[] = {
    {.id = "cp_two_sum",
     .concept = {"Para cada número existe um só parceiro que completa o alvo: alvo menos ele.",
      "Each number has a single partner that completes the target: the target minus it."},
     .strategy = {"Comece testando todos os pares. Com até algumas dezenas de números, isso basta.",
      "Start by testing every pair. With a few dozen numbers, that is enough."},
     .structure = {"Um vetor e dois índices, i e j. Uma tabela de valores já vistos é a versão rápida, e é opcional.",
      "An array and two indices, i and j. A table of values already seen is the fast version, and it is optional."},
     .steps = {"1. para cada i: para cada j depois de i: se v[i] + v[j] é o alvo, mostre i e j e pare\n"
      "2. se nenhum serviu: -1 -1",
      "1. for each i: for each j after i: if v[i] + v[j] is the target, print i and j and stop\n"
      "2. if none did: -1 -1"}},
    {.id = "cp_stock",
     .concept = {"O melhor dia para vender hoje depende só do dia mais barato que já passou.",
      "The best result of selling today depends only on the cheapest day already past."},
     .strategy = {"Percorra os dias uma vez e pergunte, em cada um: e se eu vendesse hoje?",
      "Go through the days once and ask, on each: what if I sold today?"},
     .structure = {"Dois int: o menor preço até agora e o melhor lucro até agora.",
      "Two int: the lowest price so far and the best profit so far."},
     .steps = {"1. menor = primeiro preço; lucro = 0\n"
      "2. para cada preço: se preço - menor passa do lucro, guarde; se é mais baixo que menor, troque menor",
      "1. lowest = first price; profit = 0\n"
      "2. for each price: if price - lowest beats the profit, keep it; if below lowest, replace lowest"}},
    {.id = "cp_parens",
     .concept = {"Quem fecha precisa combinar com o último que abriu e ainda não fechou.",
      "Whoever closes must match the last one opened and not yet closed."},
     .strategy = {"Guarde os abertos em ordem e olhe só o mais recente.",
      "Keep the open ones in order and look only at the latest."},
     .structure = {"Uma pilha: um vetor e o contador topo.",
      "A stack: an array and the counter top."},
     .steps = {"1. se abre: empilhe\n"
      "2. se fecha: a pilha vazia ou um topo diferente é erro; senão, desempilhe\n"
      "3. no fim: a pilha precisa estar vazia",
      "1. if it opens: push\n"
      "2. if it closes: an empty stack or a different top is an error; else, pop\n"
      "3. at the end: the stack must be empty"}},
    {.id = "cp_bsearch",
     .concept = {"Numa fila em ordem, comparar com o do meio descarta metade de uma vez.",
      "In an ordered row, comparing with the middle one discards half at once."},
     .strategy = {"Mantenha a faixa em que o alvo ainda pode estar e encolha-a a cada pergunta.",
      "Keep the range where the target may still be and shrink it on each question."},
     .structure = {"Dois índices para as pontas da faixa e um para o meio.",
      "Two indices for the ends of the range and one for the middle."},
     .steps = {"1. enquanto a faixa não é vazia: olhe o meio\n"
      "2. se é o alvo: responda\n"
      "3. se é menor que o alvo: a faixa começa depois do meio; senão, acaba antes dele\n"
      "4. faixa vazia: -1",
      "1. while the range is not empty: look at the middle\n"
      "2. if it is the target: answer\n"
      "3. if less than the target: the range starts after the middle; else, it ends before it\n"
      "4. empty range: -1"}},
    {.id = "cp_kadane",
     .concept = {"Uma soma negativa só atrapalha o que vem depois: é melhor recomeçar.",
      "A negative sum only hurts what comes next: it is better to start over."},
     .strategy = {"Em cada elemento, decida entre continuar o trecho ou começar um novo nele.",
      "At each element, choose between going on with the stretch or starting a new one there."},
     .structure = {"Dois int: a soma do trecho atual e a melhor de todas.",
      "Two int: the sum of the current stretch and the best of all."},
     .steps = {"1. atual = melhor = primeiro valor\n"
      "2. para cada outro x: atual = o maior entre x e atual + x; melhor = o maior entre melhor e atual",
      "1. current = best = first value\n"
      "2. for each other x: current = the larger of x and current + x; best = the larger of best and current"}},
    {.id = "cp_single",
     .concept = {"Existe uma operação em que um valor repetido se anula: x ^ x é 0, em qualquer ordem.",
      "There is an operation in which a repeated value cancels itself: x ^ x is 0, in any order."},
     .strategy = {"Faça os pares se cancelarem. O que sobra é o que estava sozinho.",
      "Make the pairs cancel out. What is left is the one that was alone."},
     .structure = {"Um int só. Não é preciso guardar os números.",
      "A single int. There is no need to keep the numbers."},
     .steps = {"1. resto = 0\n"
      "2. para cada número: combine-o com resto usando ^\n"
      "3. mostre resto",
      "1. rest = 0\n"
      "2. for each number: combine it with rest using ^\n"
      "3. print rest"}},
    {.id = "cp_stairs",
     .concept = {"O último passo foi de 1 ou de 2 degraus. As formas de chegar aqui são as de chegar a esses dois lugares, somadas.",
      "The last step was of 1 or 2 stairs. The ways to get here are the ways to get to those two places, added."},
     .strategy = {"Resolva primeiro os casos pequenos e use cada um para montar o seguinte.",
      "Solve the small cases first and use each to build the next."},
     .structure = {"Dois int com os dois últimos resultados.",
      "Two int with the last two results."},
     .steps = {"1. antes = 1; agora = 1\n"
      "2. repita n - 1 vezes: novo = antes + agora; antes = agora; agora = novo",
      "1. before = 1; now = 1\n"
      "2. repeat n - 1 times: new = before + now; before = now; now = new"}},
    {.id = "cp_move_zeros",
     .concept = {"Quem lê anda sempre. Quem escreve só anda quando guarda alguma coisa.",
      "The reader always moves. The writer only moves when it stores something."},
     .strategy = {"Puxe para a frente os que não são zero e complete com zeros.",
      "Bring forward those that are not zero and fill the rest with zeros."},
     .structure = {"O próprio vetor e dois índices: leitura e escrita.",
      "The array itself and two indices: reading and writing."},
     .steps = {"1. escrita = 0\n"
      "2. para cada valor: se não é 0, ponha-o em escrita e avance escrita\n"
      "3. de escrita até o fim: ponha 0",
      "1. write = 0\n"
      "2. for each value: if it is not 0, put it at write and move write on\n"
      "3. from write to the end: put 0"}},
    {.id = "cp_sieve",
     .concept = {"Um número que é múltiplo de outro maior que 1 não é primo. Riscar os múltiplos deixa só os primos.",
      "A number that is a multiple of another above 1 is not prime. Crossing out the multiples leaves only the primes."},
     .strategy = {"Em vez de testar cada número, risque de uma vez os múltiplos de cada primo.",
      "Instead of testing each number, cross out at once the multiples of each prime."},
     .structure = {"Um vetor de marcas, com uma casa para cada número até n.",
      "An array of marks, with one cell for each number up to n."},
     .steps = {"Para cada p de 2 até n: se p não está riscado: conte-o; risque 2p, 3p, 4p....",
      "For each p from 2 to n: if p is not crossed out: count it; cross out 2p, 3p, 4p...."}},
    {.id = "cp_collatz",
     .concept = {"Não dá para saber antes quantas trocas serão. É o caso de um while, e não de um for com limite.",
      "You cannot know beforehand how many changes there will be. This calls for a while, not a for with a limit."},
     .strategy = {"Aplique a regra e conte, até chegar a 1.",
      "Apply the rule and count, until you reach 1."},
     .structure = {"O próprio n e um contador.",
      "n itself and a counter."},
     .steps = {"1. trocas = 0\n"
      "2. enquanto n não é 1: se n é par, divida por 2; senão, 3n + 1; conte uma troca",
      "1. changes = 0\n"
      "2. while n is not 1: if n is even, divide by 2; else, 3n + 1; count one change"}},
    {.id = "cp_sacks",
     .concept = {"A divisão inteira diz quantos sacos cabem, e o resto diz o que falta repartir.",
      "The whole division tells how many sacks fit, and the remainder tells what is left to share."},
     .strategy = {"Use primeiro o saco maior. Aqui ele nunca atrapalha os menores.",
      "Use the largest sack first. Here it never hurts the smaller ones."},
     .structure = {"Um int com o que falta. Os tamanhos podem ficar num vetor.",
      "One int with what is left. The sizes may go in an array."},
     .steps = {"Para cada tamanho t, do maior ao menor: mostre falta / t; falta = falta % t.",
      "For each size t, from largest to smallest: print left / t; left = left % t."}},
    {.id = "cp_mirror",
     .concept = {"n % 10 é o último algarismo, e n / 10 é o número sem ele. Assim se lê um número de trás para a frente.",
      "n % 10 is the last digit, and n / 10 is the number without it. That is how a number is read backwards."},
     .strategy = {"Monte o número ao contrário e compare com o original.",
      "Build the number backwards and compare it with the original."},
     .structure = {"Dois int: a cópia do original e o número invertido.",
      "Two int: the copy of the original and the reversed number."},
     .steps = {"1. se n é negativo: 0\n"
      "2. enquanto n não é 0: inverso = inverso * 10 + último algarismo; tire o último de n\n"
      "3. compare inverso com o original",
      "1. if n is negative: 0\n"
      "2. while n is not 0: reversed = reversed * 10 + last digit; drop the last from n\n"
      "3. compare reversed with the original"}},
    {.id = "cp_anagram",
     .concept = {"Embaralhar muda a ordem, e não a quantidade de cada letra.",
      "Shuffling changes the order, not how many there are of each letter."},
     .strategy = {"Conte as letras das duas palavras e compare as contagens.",
      "Count the letters of both words and compare the counts."},
     .structure = {"Um vetor de 27 contadores, um para cada código.",
      "An array of 27 counters, one for each code."},
     .steps = {"1. para cada letra da primeira: some 1 ao contador dela\n"
      "2. para cada letra da segunda: tire 1\n"
      "3. se todos voltaram a 0: 1; senão: 0",
      "1. for each letter of the first: add 1 to its counter\n"
      "2. for each letter of the second: take 1\n"
      "3. if all are back to 0: 1; else: 0"}},
    {.id = "cp_majority",
     .concept = {"Se cada voto do vencedor anula um voto diferente, ainda sobra voto dele: são mais da metade.",
      "If each vote for the winner cancels a different one, some are still left: they are more than half."},
     .strategy = {"Contar os votos de cada candidato já resolve. O desafio é fazer isso sem guardar todos.",
      "Counting the votes of each candidate already works. The challenge is doing it without keeping them all."},
     .structure = {"Dois int: o candidato atual e o saldo dele.",
      "Two int: the current candidate and its balance."},
     .steps = {"1. para cada voto: se o saldo é 0, ele vira o candidato\n"
      "2. se é igual ao candidato: saldo + 1; senão: saldo - 1",
      "1. for each vote: if the balance is 0, it becomes the candidate\n"
      "2. if equal to the candidate: balance + 1; else: balance - 1"}},
    {.id = "cp_unique_sorted",
     .concept = {"Numa fila em ordem, os iguais ficam juntos.",
      "In an ordered row, the equal ones stay together."},
     .strategy = {"Compare cada valor só com o anterior.",
      "Compare each value only with the one before."},
     .structure = {"Um int com o último valor mostrado.",
      "One int with the last value printed."},
     .steps = {"1. mostre o primeiro\n"
      "2. para cada outro: se é diferente do anterior, mostre",
      "1. print the first\n"
      "2. for each other one: if different from the one before, print it"}},
    {.id = "cp_missing",
     .concept = {"Você sabe quanto daria a soma se ninguém faltasse. A diferença é quem falta.",
      "You know what the sum would be if nobody were missing. The difference is who is missing."},
     .strategy = {"Compare a soma esperada com a que chegou.",
      "Compare the expected sum with the one that arrived."},
     .structure = {"Um int para a soma. Não é preciso guardar os crachás.",
      "One int for the sum. There is no need to keep the badges."},
     .steps = {"1. esperado = soma de 0 até n\n"
      "2. tire dele cada crachá lido\n"
      "3. mostre o que sobrou",
      "1. expected = sum from 0 to n\n"
      "2. take each badge read from it\n"
      "3. print what is left"}},
    {.id = "cp_hamming",
     .concept = {"a ^ b acende um bit em cada lugar onde os dois são diferentes, e só ali.",
      "a ^ b turns on a bit in each place where the two differ, and only there."},
     .strategy = {"Transforme a comparação de dois números na contagem dos bits de um só.",
      "Turn the comparison of two numbers into counting the bits of a single one."},
     .structure = {"Um int com as diferenças e um contador.",
      "One int with the differences and a counter."},
     .steps = {"1. x = a ^ b\n"
      "2. enquanto x não é 0: some o último bit de x; empurre x uma casa para a direita",
      "1. x = a ^ b\n"
      "2. while x is not 0: add the last bit of x; push x one place to the right"}},
    {.id = "cp_roman",
     .concept = {"O valor de uma letra não muda. O que muda é o sinal, e ele depende da vizinha da direita.",
      "The value of a letter does not change. What changes is the sign, and it depends on the neighbor on the right."},
     .strategy = {"Decida, letra por letra, entre somar e subtrair.",
      "Decide, letter by letter, between adding and subtracting."},
     .structure = {"Um vetor com os valores e um total.",
      "An array with the values and a total."},
     .steps = {"Para cada i: se há uma próxima e ela vale mais, subtraia v[i]; senão, some.",
      "For each i: if there is a next one and it is worth more, subtract v[i]; else, add."}},
    {.id = "cp_pairs",
     .concept = {"Cada duas luvas da mesma cor dão um par. A divisão inteira já joga fora a que sobra.",
      "Every two gloves of the same color make a pair. The whole division already throws away the one left."},
     .strategy = {"Conte por cor primeiro. Só depois forme os pares.",
      "Count by color first. Only then form the pairs."},
     .structure = {"Um vetor com um contador para cada cor.",
      "An array with one counter for each color."},
     .steps = {"1. para cada luva: some 1 ao contador da cor\n"
      "2. para cada cor: some contador / 2 à resposta",
      "1. for each glove: add 1 to the counter of its color\n"
      "2. for each color: add counter / 2 to the answer"}},
    {.id = "cp_caesar",
     .concept = {"O alfabeto é uma roda de 26 lugares. O resto por 26 faz a volta, desde que se conte a partir de 0.",
      "The alphabet is a wheel with 26 places. The remainder by 26 goes around, as long as you count from 0."},
     .strategy = {"Leve a letra para a faixa de 0 a 25, ande e traga de volta para 1 a 26.",
      "Take the letter to the range 0 to 25, move, and bring it back to 1 to 26."},
     .structure = {"Um int para a posição na roda.",
      "One int for the place on the wheel."},
     .steps = {"1. p = (letra - 1 + k) % 26\n"
      "2. se p é negativo: some 26\n"
      "3. mostre p + 1",
      "1. p = (letter - 1 + k) % 26\n"
      "2. if p is negative: add 26\n"
      "3. print p + 1"}},
    {.id = "cp_water",
     .concept = {"A água sobe até a barra mais baixa. Mover a mais alta só diminui a largura, sem nunca ganhar altura.",
      "The water rises to the lower bar. Moving the taller one only reduces the width, never gaining height."},
     .strategy = {"Comece com a maior largura e só troque o lado que limita.",
      "Start with the greatest width and only change the side that limits."},
     .structure = {"Dois índices, um em cada ponta, e a melhor área.",
      "Two indices, one at each end, and the best area."},
     .steps = {"Enquanto esq é menor que dir: área = (dir - esq) vezes a menor altura; guarde a melhor; avance o lado mais baixo.",
      "While left is less than right: area = (right - left) times the lower height; keep the best; move the lower side."}},
    {.id = "cp_prod_except",
     .concept = {"O produto dos outros é o produto de quem está à esquerda vezes o de quem está à direita.",
      "The product of the others is the product of those on the left times that of those on the right."},
     .strategy = {"Faça duas passadas: uma recolhe o lado esquerdo; a outra, o direito.",
      "Make two passes: one gathers the left side; the other, the right."},
     .structure = {"O vetor de respostas e um int com o produto acumulado.",
      "The array of answers and one int with the running product."},
     .steps = {"1. da esquerda para a direita: resposta[i] = acumulado; acumulado vezes v[i]\n"
      "2. recomece o acumulado em 1\n"
      "3. da direita para a esquerda: resposta[i] vezes acumulado; acumulado vezes v[i]",
      "1. left to right: answer[i] = running; running times v[i]\n"
      "2. restart running at 1\n"
      "3. right to left: answer[i] times running; running times v[i]"}},
    {.id = "cp_robber",
     .concept = {"Em cada casa há duas opções: ficar com ela e com o melhor até duas atrás, ou pular e manter o melhor até a anterior.",
      "At each house there are two options: take it plus the best up to two before, or skip it and keep the best up to the previous one."},
     .strategy = {"Responda a pergunta para uma casa, depois para duas, e assim por diante.",
      "Answer the question for one house, then for two, and so on."},
     .structure = {"Dois int: o melhor até a casa anterior e até a de antes dela.",
      "Two int: the best up to the previous house and up to the one before it."},
     .steps = {"Para cada casa: novo = o maior entre anterior e antes + valor; antes = anterior; anterior = novo.",
      "For each house: new = the larger of previous and before + value; before = previous; previous = new."}},
    {.id = "cp_coins",
     .concept = {"A última moeda usada foi uma delas. Sem ela, resta um valor menor, que já foi resolvido.",
      "The last coin used was one of them. Without it, a smaller amount is left, already solved."},
     .strategy = {"Pegar sempre a maior moeda pode falhar. Resolva todos os valores, de 0 até o pedido.",
      "Always taking the largest coin may fail. Solve every amount, from 0 to the one asked."},
     .structure = {"Um vetor com o menor número de moedas para cada valor.",
      "An array with the fewest coins for each amount."},
     .steps = {"1. dp[0] = 0, os outros valem um número enorme\n"
      "2. para cada valor a: para cada moeda c que cabe: dp[a] = o menor entre dp[a] e dp[a - c] + 1\n"
      "3. se ficou enorme: -1",
      "1. dp[0] = 0, the others hold a huge number\n"
      "2. for each amount a: for each coin c that fits: dp[a] = the smaller of dp[a] and dp[a - c] + 1\n"
      "3. if it stayed huge: -1"}},
    {.id = "cp_lis",
     .concept = {"Toda subsequência termina em algum elemento. A melhor que termina em i aumenta uma melhor que termina antes, num valor menor.",
      "Every subsequence ends at some element. The best that ends at i extends a best one that ends earlier, at a smaller value."},
     .strategy = {"Pergunte, para cada i: qual é a maior que termina aqui?",
      "Ask, for each i: what is the longest that ends here?"},
     .structure = {"Um vetor com a resposta para cada fim.",
      "An array with the answer for each ending."},
     .steps = {"1. para cada i: dp[i] = 1; para cada j antes de i com valor menor: dp[i] = o maior entre dp[i] e dp[j] + 1\n"
      "2. a resposta é o maior dp",
      "1. for each i: dp[i] = 1; for each j before i with a smaller value: dp[i] = the larger of dp[i] and dp[j] + 1\n"
      "2. the answer is the largest dp"}},
    {.id = "cp_jump",
     .concept = {"Não importa qual salto foi dado, e sim até onde já é possível chegar.",
      "It does not matter which jump was taken, only how far it is already possible to reach."},
     .strategy = {"Ande pelas posições alcançáveis e veja se alguma estica o alcance.",
      "Walk through the reachable positions and see whether any extends the reach."},
     .structure = {"Um int com o maior índice alcançável.",
      "One int with the largest reachable index."},
     .steps = {"1. alcance = 0\n"
      "2. para cada i: se i passa do alcance, responda 0; alcance = o maior entre alcance e i + salto\n"
      "3. responda 1",
      "1. reach = 0\n"
      "2. for each i: if i is past the reach, answer 0; reach = the larger of reach and i + jump\n"
      "3. answer 1"}},
    {.id = "cp_subarray_k",
     .concept = {"A soma de um trecho é a diferença entre duas somas que começam no início.",
      "The sum of a stretch is the difference between two sums that start at the beginning."},
     .strategy = {"Testar todos os começos e fins já resolve. As somas prefixas são a versão rápida.",
      "Testing every start and end already works. Prefix sums are the fast version."},
     .structure = {"Para a versão simples, dois índices e uma soma. Para a rápida, uma tabela de somas já vistas.",
      "For the simple version, two indices and a sum. For the fast one, a table of sums already seen."},
     .steps = {"Para cada começo: soma = 0; para cada fim a partir dele: some v[fim]; se a soma é k, conte.",
      "For each start: sum = 0; for each end from it on: add v[end]; if the sum is k, count."}},
    {.id = "cp_unique_paths",
     .concept = {"A uma célula só se chega por cima ou pela esquerda. Os caminhos até ela são os das duas, somados.",
      "A cell is only reached from above or from the left. The paths to it are those of the two, added."},
     .strategy = {"Preencha a grade a partir do canto de onde se sai.",
      "Fill the grid starting from the corner you leave from."},
     .structure = {"Uma matriz com o número de caminhos até cada célula.",
      "A matrix with the number of paths to each cell."},
     .steps = {"1. primeira linha e primeira coluna: 1\n"
      "2. cada outra célula: a de cima mais a da esquerda\n"
      "3. a resposta é a última",
      "1. first row and first column: 1\n"
      "2. each other cell: the one above plus the one on the left\n"
      "3. the answer is the last one"}},
    {.id = "cp_josephus",
     .concept = {"Uma roda é uma fila em que depois do último vem o primeiro. O resto da divisão faz essa volta.",
      "A wheel is a row in which the first comes after the last. The remainder makes that turn."},
     .strategy = {"Simule: conte k vivos, tire o último contado e continue do seguinte.",
      "Simulate: count k who are in, take out the last counted and go on from the next."},
     .structure = {"Um vetor que diz quem ainda está na roda.",
      "An array that tells who is still in the wheel."},
     .steps = {"1. enquanto resta mais de um: ande até contar k que ainda estão; tire esse\n"
      "2. mostre quem ficou",
      "1. while more than one is left: walk until you count k who are still in; take that one out\n"
      "2. print who stayed"}},
    {.id = "cp_lcs",
     .concept = {"Se os dois últimos códigos são iguais, eles entram na resposta. Se não, um dos dois pode ser apagado.",
      "If the last two codes are equal, they are part of the answer. If not, one of the two can be erased."},
     .strategy = {"Resolva para os pedaços iniciais das duas fitas, do menor ao maior.",
      "Solve it for the first pieces of the two tapes, from smallest to largest."},
     .structure = {"Uma matriz com uma linha e uma coluna a mais, para o pedaço vazio.",
      "A matrix with one extra row and column, for the empty piece."},
     .steps = {"1. linha 0 e coluna 0: 0\n"
      "2. se os códigos a e b são iguais: 1 + diagonal\n"
      "3. senão: o maior entre o de cima e o da esquerda",
      "1. row 0 and column 0: 0\n"
      "2. if codes a and b are equal: 1 + diagonal\n"
      "3. else: the larger of the one above and the one on the left"}},
    {.id = "cp_puddles",
     .concept = {"Uma poça é um grupo de vizinhos ligados. Cada grupo deve ser contado uma vez só.",
      "A puddle is a group of joined neighbors. Each group must be counted only once."},
     .strategy = {"Ao achar água, conte uma poça e seque o grupo inteiro antes de seguir.",
      "On finding water, count one puddle and dry the whole group before going on."},
     .structure = {"A própria grade serve de marca. A recursão guarda o caminho de volta.",
      "The grid itself works as the mark. Recursion keeps the way back."},
     .steps = {"1. seca(y, x): se está fora ou seco, volte; seque; chame para os quatro vizinhos\n"
      "2. para cada célula: se tem água, conte e seque a partir dela",
      "1. dry(y, x): if outside or dry, return; dry it; call for the four neighbors\n"
      "2. for each cell: if it has water, count and dry from it"}},
    {.id = "cp_turned",
     .concept = {"Cortada ao meio, a fita tem sempre uma metade em ordem. Nela dá para saber se o alvo cabe só olhando as pontas.",
      "Cut in the middle, the tape always has one half in order. In that half, the ends alone tell whether the target fits."},
     .strategy = {"É a busca binária com uma pergunta a mais: qual metade está em ordem?",
      "It is binary search with one more question: which half is in order?"},
     .structure = {"Dois índices para a faixa e um para o meio.",
      "Two indices for the range and one for the middle."},
     .steps = {"1. enquanto há faixa: olhe o meio; se é o alvo, responda\n"
      "2. ache a metade em ordem; se o alvo está entre as pontas dela, vá para ela; senão, para a outra",
      "1. while there is a range: look at the middle; if it is the target, answer\n"
      "2. find the half in order; if the target is between its ends, go there; else, to the other"}},
    {.id = "cp_warmer",
     .concept = {"Um dia fica à espera até aparecer outro mais quente. O mais recente dos que esperam é o primeiro a ser atendido.",
      "A day waits until a warmer one shows up. The latest of those waiting is the first to be answered."},
     .strategy = {"Procurar para a frente a partir de cada dia já resolve. A pilha evita olhar o mesmo dia muitas vezes.",
      "Searching ahead from each day already works. The stack avoids looking at the same day many times."},
     .structure = {"Uma pilha com os índices dos dias que esperam.",
      "A stack with the indices of the days that wait."},
     .steps = {"1. para cada dia: enquanto o do topo é mais frio: a resposta dele é a diferença entre os dias; desempilhe\n"
      "2. empilhe o dia\n"
      "3. quem sobrou: 0",
      "1. for each day: while the one on top is colder: its answer is the difference between the days; pop it\n"
      "2. push the day\n"
      "3. whoever is left: 0"}},
    {.id = "cp_spiral",
     .concept = {"A espiral é feita de voltas. Cada volta tem quatro lados e deixa um retângulo menor.",
      "The spiral is made of rounds. Each round has four sides and leaves a smaller rectangle."},
     .strategy = {"Percorra um lado e tire-o do retângulo que falta.",
      "Go along one side and remove it from the rectangle left."},
     .structure = {"Quatro int: as linhas de cima e de baixo e as colunas da esquerda e da direita.",
      "Four int: the top and bottom rows and the left and right columns."},
     .steps = {"1. enquanto há retângulo: linha de cima; coluna da direita; se ainda há linhas, a de baixo ao contrário; se ainda há colunas, a da esquerda subindo\n"
      "2. aproxime o limite depois de cada lado",
      "1. while there is a rectangle: top row; right column; if rows are left, the bottom one backwards; if columns are left, the left one upwards\n"
      "2. bring the limit closer after each side"}},
    {.id = "cp_shifts",
     .concept = {"Em ordem de início, um turno só pode encostar no grupo que está aberto agora.",
      "In order of start, a shift can only touch the group open now."},
     .strategy = {"Ordene primeiro. Juntar vira uma única passada.",
      "Sort first. Joining becomes a single pass."},
     .structure = {"Dois vetores, início e fim, trocados sempre juntos, e o grupo atual.",
      "Two arrays, start and end, always swapped together, and the current group."},
     .steps = {"1. ordene pelo início\n"
      "2. para cada turno: se começa até o fim do grupo, estique o fim; senão, mostre o grupo e abra outro\n"
      "3. mostre o último",
      "1. sort by start\n"
      "2. for each shift: if it starts by the end of the group, stretch the end; else, print the group and open another\n"
      "3. print the last"}},
    {.id = "cp_three_zero",
     .concept = {"Com um valor fixo, sobra o problema de achar dois que somam o contrário dele.",
      "With one value fixed, what is left is finding two that add up to its opposite."},
     .strategy = {"Ordene para que os iguais fiquem juntos e possam ser pulados.",
      "Sort so that the equal ones stay together and can be skipped."},
     .structure = {"O vetor em ordem e três índices.",
      "The array in order and three indices."},
     .steps = {"1. para cada primeiro, pulando repetidos: esq = o seguinte; dir = o último\n"
      "2. se a soma é menor que 0: avance esq; se é maior: recue dir; se é 0: conte e pule os iguais dos dois lados",
      "1. for each first one, skipping repeats: left = the next; right = the last\n"
      "2. if the sum is below 0: move left on; if above: move right back; if 0: count and skip the equal ones on both sides"}},
    {.id = "cp_no_repeat",
     .concept = {"Um trecho sem repetição só precisa mudar de começo quando chega um código que já está nele.",
      "A stretch with no repeats only needs a new start when a code already in it arrives."},
     .strategy = {"Estique o fim de um em um e só mexa no começo quando for obrigado.",
      "Stretch the end one at a time and only move the start when forced to."},
     .structure = {"Um vetor com a última posição de cada código e o começo da janela.",
      "An array with the last position of each code and the start of the window."},
     .steps = {"1. para cada posição i: se o código já apareceu dentro da janela, o começo vai para logo depois dele\n"
      "2. anote a posição; compare o tamanho com o melhor",
      "1. for each position i: if the code already appeared inside the window, the start goes right after it\n"
      "2. note the position; compare the size with the best"}},
    {.id = "cp_powmod",
     .concept = {"b elevado a 8 é ((b²)²)²: três contas em vez de oito. Os bits do expoente dizem quais potências usar.",
      "b to the 8th is ((b²)²)²: three operations instead of eight. The bits of the exponent tell which powers to use."},
     .strategy = {"Divida o expoente por 2 a cada volta, em vez de tirar 1.",
      "Halve the exponent on each round, instead of taking 1."},
     .structure = {"Três int: a base, o expoente que falta e o resultado.",
      "Three int: the base, the exponent left and the result."},
     .steps = {"1. r = 1\n"
      "2. enquanto e é maior que 0: se e é ímpar, r = r * b % m; b = b * b % m; e = e / 2",
      "1. r = 1\n"
      "2. while e is above 0: if e is odd, r = r * b % m; b = b * b % m; e = e / 2"}},
    {.id = "cp_next_perm",
     .concept = {"O fim da senha que só diminui já está na maior ordem possível. A mudança tem de acontecer logo antes dele.",
      "The end of the password that only decreases is already in its largest order. The change must happen right before it."},
     .strategy = {"Mude o mais à direita que puder e deixe o resto o menor possível.",
      "Change as far to the right as you can and leave the rest as small as possible."},
     .structure = {"O próprio vetor e dois índices.",
      "The array itself and two indices."},
     .steps = {"1. do fim, ache i com v[i] < v[i + 1]; se não há, inverta tudo\n"
      "2. do fim, ache o primeiro maior que v[i] e troque os dois\n"
      "3. inverta o que vem depois de i",
      "1. from the end, find i with v[i] < v[i + 1]; if none, reverse it all\n"
      "2. from the end, find the first larger than v[i] and swap them\n"
      "3. reverse what comes after i"}},
    {.id = "cp_halves",
     .concept = {"Se cada carrinho leva a metade, basta saber se algum grupo de caixas soma a metade.",
      "If each cart takes half, it is enough to know whether some group of boxes adds up to half."},
     .strategy = {"Anote quais somas são possíveis e acrescente uma caixa por vez.",
      "Note which sums are possible and add one box at a time."},
     .structure = {"Um vetor de sim ou não, uma casa para cada soma até a metade.",
      "An array of yes or no, one cell for each sum up to half."},
     .steps = {"1. se a soma é ímpar: 0\n"
      "2. possível[0] = sim\n"
      "3. para cada caixa p: para s da metade até p, descendo: se s - p é possível, s também é\n"
      "4. responda possível[metade]",
      "1. if the sum is odd: 0\n"
      "2. possible[0] = yes\n"
      "3. for each box p: for s from half down to p: if s - p is possible, so is s\n"
      "4. answer possible[half]"}},
    {.id = "cp_trap_rain",
     .concept = {"A água em cima de uma coluna sobe até a menor das duas paredes mais altas, uma de cada lado.",
      "The water over a column rises to the lower of the two tallest walls, one on each side."},
     .strategy = {"Resolva uma coluna de cada vez e some.",
      "Solve one column at a time and add."},
     .structure = {"Dois vetores: a maior altura à esquerda e a maior à direita de cada posição.",
      "Two arrays: the greatest height to the left and to the right of each position."},
     .steps = {"1. preencha maiorEsq da esquerda para a direita e maiorDir da direita para a esquerda\n"
      "2. para cada i: some o menor dos dois menos a altura i",
      "1. fill maxLeft from left to right and maxRight from right to left\n"
      "2. for each i: add the smaller of the two minus height i"}},
    {.id = "cp_edit_dist",
     .concept = {"Para igualar os pedaços, a última operação foi inserir, remover ou trocar. Antes dela, o problema era menor.",
      "To make the pieces equal, the last operation was an insertion, a removal or a change. Before it, the problem was smaller."},
     .strategy = {"Resolva para todos os pedaços iniciais, do vazio até as sequências inteiras.",
      "Solve it for every first piece, from the empty one to the whole sequences."},
     .structure = {"Uma matriz com uma linha e uma coluna a mais.",
      "A matrix with one extra row and column."},
     .steps = {"1. dp[a][0] = a; dp[0][b] = b\n"
      "2. códigos iguais: copie a diagonal\n"
      "3. diferentes: 1 + o menor entre cima, esquerda e diagonal",
      "1. dp[a][0] = a; dp[0][b] = b\n"
      "2. equal codes: copy the diagonal\n"
      "3. different: 1 + the smallest of above, left and diagonal"}},
    {.id = "cp_min_jump",
     .concept = {"Com 1 salto se chega a uma faixa de casas; com 2, a outra maior. Basta contar quantas faixas são precisas.",
      "With 1 jump you reach a range of cells; with 2, a larger one. It is enough to count how many ranges are needed."},
     .strategy = {"Só dê mais um salto quando a faixa atual acabar.",
      "Only take another jump when the current range is over."},
     .structure = {"Dois int: o fim da faixa atual e o mais longe que ela alcança.",
      "Two int: the end of the current range and the farthest it reaches."},
     .steps = {"1. para cada i antes do último: longe = o maior entre longe e i + salto\n"
      "2. se i é o fim da faixa: conte um salto; fim = longe",
      "1. for each i before the last: far = the larger of far and i + jump\n"
      "2. if i is the end of the range: count a jump; end = far"}},
    {.id = "cp_knapsack",
     .concept = {"Cada item entra ou não entra. Se entra, o que sobra da capacidade já foi resolvido com os itens anteriores.",
      "Each item goes in or not. If it does, the capacity left was already solved with the earlier items."},
     .strategy = {"Responda para todas as capacidades e acrescente um item por vez.",
      "Answer for every capacity and add one item at a time."},
     .structure = {"Um vetor com o melhor valor para cada capacidade.",
      "An array with the best value for each capacity."},
     .steps = {"Para cada item (p, v): para c da capacidade até p, descendo: dp[c] = o maior entre dp[c] e dp[c - p] + v.",
      "For each item (p, v): for c from the capacity down to p: dp[c] = the larger of dp[c] and dp[c - p] + v."}},
    {.id = "cp_queens",
     .concept = {"Uma escolha errada numa linha só aparece depois. Por isso é preciso poder desfazer.",
      "A wrong choice on a row only shows later. That is why it must be possible to undo."},
     .strategy = {"Ponha uma rainha por linha. Quando não houver coluna livre, volte e troque a anterior.",
      "Put one queen per row. When no column is free, go back and change the previous one."},
     .structure = {"Três vetores de marcas: colunas e as duas direções de diagonal.",
      "Three arrays of marks: columns and the two directions of diagonal."},
     .steps = {"1. poe(linha): se passou da última, conte 1\n"
      "2. para cada coluna livre: marque; poe(linha + 1); desmarque",
      "1. place(row): if past the last, count 1\n"
      "2. for each free column: mark; place(row + 1); unmark"}},
    {.id = "cp_billboard",
     .concept = {"O maior cartaz tem a altura de algum prédio. Ele se estende enquanto os vizinhos não são mais baixos.",
      "The largest billboard has the height of some building. It extends while the neighbors are not lower."},
     .strategy = {"Para cada prédio, andar para os dois lados já resolve. A pilha faz isso numa passada.",
      "For each building, walking to both sides already works. The stack does it in one pass."},
     .structure = {"Uma pilha com os índices dos prédios em altura crescente.",
      "A stack with the indices of the buildings in growing height."},
     .steps = {"1. para cada prédio, e um último de altura 0: enquanto o topo é mais alto: tire-o; a largura vai do novo topo até aqui; guarde a maior área\n"
      "2. empilhe o prédio",
      "1. for each building, and a last one of height 0: while the top is taller: take it out; the width goes from the new top to here; keep the largest area\n"
      "2. push the building"}},
    {.id = "cp_two_medians",
     .concept = {"O meio das duas filas juntas é o ponto que deixa metade dos valores de cada lado.",
      "The middle of the two rows together is the point that leaves half the values on each side."},
     .strategy = {"Intercalar até a metade já resolve. O corte por busca binária é a versão rápida, e é opcional.",
      "Merging up to the middle already works. The cut by binary search is the fast version, and it is optional."},
     .structure = {"Dois índices, um em cada fila, e os dois últimos valores vistos.",
      "Two indices, one in each row, and the last two values seen."},
     .steps = {"1. repita até passar do meio: pegue o menor dos dois da frente; guarde o anterior e o atual\n"
      "2. total ímpar: duas vezes o do meio; par: a soma dos dois do meio",
      "1. repeat until past the middle: take the smaller of the two in front; keep the previous and the current\n"
      "2. odd total: twice the middle one; even: the sum of the two in the middle"}},
    {.id = "cp_inversions",
     .concept = {"Ao juntar duas metades em ordem, quem vem da direita passa à frente de todos os que ainda esperam na esquerda.",
      "When joining two halves in order, whoever comes from the right passes everyone still waiting on the left."},
     .strategy = {"Testar todos os pares já resolve. Contar durante a ordenação é a versão rápida.",
      "Testing every pair already works. Counting while sorting is the fast version."},
     .structure = {"Um vetor auxiliar para intercalar e um contador.",
      "A spare array for merging and a counter."},
     .steps = {"1. ordena(metade esquerda); ordena(metade direita)\n"
      "2. ao intercalar: se o da direita entra primeiro, some quantos restam na esquerda",
      "1. sort(left half); sort(right half)\n"
      "2. when merging: if the right one goes first, add how many are left on the left"}},
    {.id = "cp_window_peak",
     .concept = {"Uma leitura menor que uma mais nova nunca mais será o pico: a mais nova fica na janela por mais tempo.",
      "A reading lower than a newer one will never be the peak again: the newer one stays in the window longer."},
     .strategy = {"Procurar o maior em cada janela já resolve. A fila evita comparar de novo quem já perdeu.",
      "Finding the largest in each window already works. The queue avoids comparing again those that already lost."},
     .structure = {"Uma fila de índices que perde gente pelos dois lados.",
      "A queue of indices that loses members from both sides."},
     .steps = {"1. para cada i: tire do fim quem tem leitura menor; ponha i no fim; tire da frente quem saiu da janela\n"
      "2. a partir da janela cheia: mostre a leitura da frente",
      "1. for each i: take from the end whoever has a lower reading; put i at the end; take from the front whoever left the window\n"
      "2. from the first full window on: print the reading at the front"}},
    {.id = "cp_chain",
     .concept = {"A última multiplicação divide a cadeia em dois trechos. O custo de cada um não depende do outro.",
      "The last multiplication splits the chain into two stretches. The cost of each does not depend on the other."},
     .strategy = {"Resolva os trechos curtos primeiro e use-os nos longos.",
      "Solve the short stretches first and use them in the long ones."},
     .structure = {"Uma matriz: custo[i][j] é o menor custo do trecho de i até j.",
      "A matrix: cost[i][j] is the lowest cost of the stretch from i to j."},
     .steps = {"1. trecho de uma matriz: custo 0\n"
      "2. para cada tamanho, do menor ao maior: para cada trecho: teste todos os cortes e guarde o mais barato",
      "1. stretch of one matrix: cost 0\n"
      "2. for each size, from smallest to largest: for each stretch: test every cut and keep the cheapest"}},
};
const int ladder_problems_count = (int)(sizeof ladder_problems / sizeof ladder_problems[0]);
