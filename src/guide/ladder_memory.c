/* The ladder of hints: the missions on addresses and the heap. */
#include "guide/ladder_parts.h"

const LadderRow ladder_memory[] = {
    {.id = "endereco",
     .strategy = {"Mude o que mora no endereço, e não uma cópia que some no fim da função.",
      "Change what lives at the address, not a copy that is gone when the function ends."},
     .structure = {"O ponteiro p já leva até a variável de quem chamou.",
      "The pointer p already leads to the caller's variable."},
     .steps = {"1. leia o valor em p\n"
      "2. dobre\n"
      "3. escreva o resultado no mesmo endereço",
      "1. read the value at p\n"
      "2. double it\n"
      "3. write the result at the same address"}},
    {.id = "troca",
     .strategy = {"Trocar os ponteiros só muda as suas cópias. Troque o que está na ponta deles.",
      "Swapping the pointers only changes your copies. Swap what is at the end of them."},
     .structure = {"Um int de rascunho, para nenhum dos dois valores se perder.",
      "One spare int, so that neither value is lost."},
     .steps = {"1. guarde o valor em a\n"
      "2. o lugar a recebe o valor em b\n"
      "3. o lugar b recebe o guardado",
      "1. keep the value at a\n"
      "2. place a takes the value at b\n"
      "3. place b takes the kept one"}},
    {.id = "formas",
     .strategy = {"Em cada função, pergunte: esta linha escreve na cópia ou na variável de quem chamou?",
      "In each function, ask: does this line write to the copy or to the caller's variable?"},
     .structure = {"Um valor, um endereço e um vetor, que também chega como endereço.",
      "A value, an address and an array, which arrives as an address too."},
     .steps = {"1. prova: devolva x mais 1\n"
      "2. come: tire 1 do valor no endereço\n"
      "3. reparte: para cada casa, divida por 2 no próprio vetor",
      "1. first: return x plus 1\n"
      "2. second: take 1 from the value at the address\n"
      "3. third: for each cell, halve it in the array itself"}},
    {.id = "extremos",
     .strategy = {"Guarde os dois recordes ao mesmo tempo, numa passada só.",
      "Keep both records at the same time, in a single pass."},
     .structure = {"Os dois endereços recebidos servem de variáveis: *menor e *maior.",
      "The two addresses received work as variables: the smallest and the largest."},
     .steps = {"1. menor e maior começam no primeiro valor\n"
      "2. para cada outro: se é menor que o menor, troque; se é maior que o maior, troque",
      "1. smallest and largest start at the first value\n"
      "2. for each other one: if below the smallest, replace it; if above the largest, replace it"}},
    {.id = "ponteiro_v",
     .strategy = {"Ande com o próprio ponteiro e pare antes de fim, que já está fora da faixa.",
      "Walk with the pointer itself and stop before the end, which is already outside."},
     .structure = {"Um ponteiro que avança e um acumulador.",
      "One pointer that moves on and one accumulator."},
     .steps = {"1. soma = 0\n"
      "2. enquanto inicio não chegou a fim: some o valor apontado; avance o ponteiro\n"
      "3. devolva a soma",
      "1. sum = 0\n"
      "2. while start has not reached end: add the value pointed at; move the pointer on\n"
      "3. return the sum"}},
    {.id = "grita",
     .strategy = {"A conta da maiúscula está certa, mas é feita numa cópia. Escreva no texto.",
      "The uppercase sum is right, but it is done on a copy. Write into the text."},
     .structure = {"O ponteiro s, que passa por todas as letras até a marca do fim.",
      "The pointer s, which goes through every letter up to the end mark."},
     .steps = {"Enquanto a letra em s não é o fim: se está entre a e z, escreva a maiúscula no mesmo lugar; avance s.",
      "While the letter at s is not the end: if it is between a and z, write the capital in the same place; move s on."}},
    {.id = "depois",
     .strategy = {"Ande até achar a letra. O resto do texto, a partir da seguinte, já é a resposta.",
      "Walk until you find the letter. The rest of the text, from the next one on, is the answer."},
     .structure = {"Um ponteiro para char, e NULL para quando não há resposta.",
      "A pointer to char, and NULL for when there is no answer."},
     .steps = {"1. enquanto não é o fim: se a letra é c, devolva o endereço da próxima; senão, avance\n"
      "2. devolva NULL",
      "1. while it is not the end: if the letter is c, return the address of the next; else, move on\n"
      "2. return NULL"}},
    {.id = "seta",
     .strategy = {"Separe em duas partes: achar o maior e avisar quem chamou onde ele está.",
      "Split it in two: finding the largest and telling the caller where it is."},
     .structure = {"Um int * para o maior até agora. O int ** leva à seta de quem chamou.",
      "An int * for the largest so far. The int ** leads to the caller's arrow."},
     .steps = {"1. maior aponta para a primeira casa\n"
      "2. para cada outra: se vale mais, maior aponta para ela\n"
      "3. a seta de quem chamou recebe maior",
      "1. largest points to the first cell\n"
      "2. for each other one: if worth more, largest points to it\n"
      "3. the caller's arrow takes largest"}},
    {.id = "nomes",
     .strategy = {"É a busca linear de antes. Só a comparação muda, porque texto não se compara com ==.",
      "It is the linear search from before. Only the comparison changes, because texts are not compared with ==."},
     .structure = {"A fila de char * e um índice. strcmp compara as letras.",
      "The row of char * and an index. strcmp compares the letters."},
     .steps = {"1. para cada i de 0 a n - 1: se as letras de nomes[i] e de alvo são iguais, devolva i\n"
      "2. devolva -1",
      "1. for each i from 0 to n - 1: if the letters of names[i] and target are the same, return i\n"
      "2. return -1"}},
    {.id = "cada",
     .strategy = {"Chame f para cada valor e não perca o que ela devolve.",
      "Call f for each value and do not lose what it returns."},
     .structure = {"O vetor e a função recebida, usada como qualquer outra.",
      "The array and the function received, used like any other."},
     .steps = {"Para cada casa i: v[i] recebe o que f devolve para v[i].",
      "For each cell i: v[i] takes what f returns for v[i]."}},
    {.id = "duplica",
     .strategy = {"A cópia precisa viver mais do que a função. Escolha onde ela mora.",
      "The copy must outlive the function. Choose where it lives."},
     .structure = {"Um bloco do heap com lugar para n inteiros.",
      "A block of the heap with room for n integers."},
     .steps = {"1. peça um bloco para n inteiros\n"
      "2. copie casa por casa\n"
      "3. devolva o endereço do bloco, sem liberar",
      "1. ask for a block for n integers\n"
      "2. copy cell by cell\n"
      "3. return the block's address, without freeing it"}},
    {.id = "zerado",
     .strategy = {"Use o número do setor como índice do contador dele.",
      "Use the sector's number as the index of its counter."},
     .structure = {"Um bloco de k contadores que já nasce em 0.",
      "A block of k counters that is born at 0."},
     .steps = {"1. peça k contadores zerados\n"
      "2. para cada leitura s: some 1 ao contador s\n"
      "3. mostre todos\n"
      "4. libere o bloco",
      "1. ask for k zeroed counters\n"
      "2. for each reading s: add 1 to counter s\n"
      "3. print them all\n"
      "4. free the block"}},
    {.id = "filtro",
     .strategy = {"Guarde só os pares, em casas seguidas, e percorra o que guardou ao contrário.",
      "Keep only the even ones, in cells side by side, and go through them backwards."},
     .structure = {"Um bloco para até n inteiros e um contador de quantos já entraram.",
      "A block for up to n integers and a counter of how many went in."},
     .steps = {"1. para cada leitura: se é par, guarde na casa cont; aumente cont\n"
      "2. de cont - 1 até 0: mostre\n"
      "3. libere",
      "1. for each reading: if even, keep it in cell count; raise count\n"
      "2. from count - 1 down to 0: print\n"
      "3. free it"}},
    {.id = "mapa_din",
     .strategy = {"Confira se o vizinho está dentro da grade antes de olhar o que há nele.",
      "Check that the neighbor is inside the grid before looking at what it holds."},
     .structure = {"Um bloco só, em que a casa (y, x) é a número y * w + x, e as quatro direções.",
      "A single block, where cell (y, x) is number y * w + x, and the four directions."},
     .steps = {"Para cada direção: calcule ny e nx; se estão dentro da grade e a casa vale 0, conte.",
      "For each direction: work out ny and nx; if they are inside the grid and the cell is 0, count."}},
    {.id = "linhas",
     .strategy = {"Peça primeiro a fila de ponteiros, depois cada linha. Devolva na ordem contrária.",
      "Ask first for the row of pointers, then for each line. Give back in the opposite order."},
     .structure = {"Um bloco de h ponteiros e h blocos de w inteiros.",
      "One block of h pointers and h blocks of w integers."},
     .steps = {"1. cria: peça h ponteiros; para cada linha, peça w inteiros e guarde o endereço\n"
      "2. libera: solte cada linha; depois, a fila de ponteiros",
      "1. create: ask for h pointers; for each line, ask for w integers and keep the address\n"
      "2. free: release each line; then, the row of pointers"}},
    {.id = "pascal",
     .strategy = {"Calcule cada linha a partir da de cima, que já está pronta.",
      "Work out each row from the one above, which is ready."},
     .structure = {"Uma fila de ponteiros e um bloco de i + 1 inteiros para a linha i.",
      "A row of pointers and a block of i + 1 integers for row i."},
     .steps = {"Para cada linha i: peça i + 1 casas; as pontas valem 1; as do meio somam as duas de cima.",
      "For each row i: ask for i + 1 cells; the ends are 1; the middle ones add the two above."}},
    {.id = "batismo",
     .strategy = {"O nome antigo tem dono: solte-o. O novo precisa de um bloco só dele.",
      "The old name has an owner: release it. The new one needs a block of its own."},
     .structure = {"O char ** leva ao ponteiro de quem chamou. O bloco tem as letras e a marca do fim.",
      "The char ** leads to the caller's pointer. The block holds the letters and the end mark."},
     .steps = {"1. solte o bloco antigo\n"
      "2. peça um do tamanho do novo texto, mais 1\n"
      "3. copie as letras para ele",
      "1. release the old block\n"
      "2. ask for one the size of the new text, plus 1\n"
      "3. copy the letters into it"}},
    {.id = "cresce",
     .strategy = {"Antes de guardar, pergunte se ainda cabe. Só então mexa no tamanho.",
      "Before storing, ask whether it still fits. Only then touch the size."},
     .structure = {"Três coisas de quem chamou: o bloco, quantos há e quantos cabem.",
      "Three things of the caller: the block, how many there are and how many fit."},
     .steps = {"1. se está cheio: dobre a capacidade; peça o bloco maior; guarde o endereço novo\n"
      "2. ponha x na primeira casa livre\n"
      "3. some 1 à contagem",
      "1. if full: double the capacity; ask for the larger block; keep the new address\n"
      "2. put x in the first free cell\n"
      "3. add 1 to the count"}},
    {.id = "generica",
     .strategy = {"Esqueça o tipo: todo valor é uma fila de n bytes.",
      "Forget the type: every value is a row of n bytes."},
     .structure = {"Dois ponteiros para bytes e um byte de rascunho.",
      "Two pointers to bytes and one spare byte."},
     .steps = {"Para cada byte i de 0 a n - 1: troque o byte i de a com o byte i de b.",
      "For each byte i from 0 to n - 1: swap byte i of a with byte i of b."}},
};
const int ladder_memory_count = (int)(sizeof ladder_memory / sizeof ladder_memory[0]);
