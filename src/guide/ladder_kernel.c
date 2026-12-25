/* The ladder of hints: the missions on threads and the kernel. */
#include "guide/ladder_parts.h"

const LadderRow ladder_kernel[] = {
    {.id = "turno",
     .strategy = {"Espere a thread terminar antes de usar o que ela escreve.",
      "Wait for the thread to end before using what it writes."},
     .structure = {"A variável thrd_t, que identifica a thread criada.",
      "The variable thrd_t, which identifies the thread created."},
     .steps = {"1. crie a thread com o endereço de x\n"
      "2. espere ela acabar\n"
      "3. mostre x",
      "1. create the thread with the address of x\n"
      "2. wait for it to end\n"
      "3. print x"}},
    {.id = "metades",
     .strategy = {"Dê a cada thread a sua própria parte, com o seu próprio resultado.",
      "Give each thread its own part, with its own result."},
     .structure = {"Duas structs Parte: começo, fim e soma de cada metade.",
      "Two structs Parte: the start, the end and the sum of each half."},
     .steps = {"1. monte a segunda Parte, de n / 2 até n\n"
      "2. crie as duas threads\n"
      "3. espere as duas\n"
      "4. some os dois resultados",
      "1. set up the second part, from n / 2 to n\n"
      "2. create both threads\n"
      "3. wait for both\n"
      "4. add the two results"}},
    {.id = "cofre",
     .strategy = {"Ache o trecho que não pode ser interrompido no meio. Proteja só ele.",
      "Find the stretch that cannot be interrupted midway. Protect only that."},
     .structure = {"A variável em comum e o mutex que guarda a entrada dela.",
      "The shared variable and the mutex that guards the way in."},
     .steps = {"Em cada volta: tranque a porta; some ao cofre; destranque.",
      "On each round: lock the door; add to the safe; unlock."}},
    {.id = "celula",
     .strategy = {"São dois campos num número só: leve a cor para cima e junte a letra.",
      "They are two fields in one number: move the color up and join the letter."},
     .structure = {"Um número de 16 bits: 8 para a letra, 8 para a cor.",
      "A 16-bit number: 8 for the letter, 8 for the color."},
     .steps = {"1. empurre a cor 8 casas para a esquerda\n"
      "2. junte a letra, vista como número sem sinal",
      "1. push the color 8 places to the left\n"
      "2. join the letter, seen as an unsigned number"}},
    {.id = "escreve",
     .strategy = {"Trate a quebra de linha antes das letras comuns e nunca passe do fim da tela.",
      "Handle the line break before ordinary letters and never go past the end of the screen."},
     .structure = {"Um índice só, pos, na grade achatada.",
      "A single index, pos, on the flattened grid."},
     .steps = {"1. enquanto há letra e pos está na tela: se é quebra de linha, pos vai para o começo da próxima linha\n"
      "2. senão, grave a célula e avance pos\n"
      "3. devolva pos",
      "1. while there is a letter and pos is on the screen: if it is a line break, pos goes to the start of the next line\n"
      "2. else, write the cell and move pos on\n"
      "3. return pos"}},
    {.id = "numero",
     .strategy = {"Os algarismos saem do último para o primeiro. Guarde-os e copie ao contrário.",
      "The digits come out from last to first. Keep them and copy them backwards."},
     .structure = {"Um vetor de rascunho e um contador de algarismos.",
      "A spare array and a counter of digits."},
     .steps = {"1. repita até n ser 0, pelo menos uma vez: guarde o algarismo do resto; divida n pela base\n"
      "2. copie do último ao primeiro\n"
      "3. ponha a marca do fim",
      "1. repeat until n is 0, at least once: keep the digit of the remainder; divide n by the base\n"
      "2. copy from last to first\n"
      "3. put the end mark"}},
    {.id = "rola",
     .strategy = {"A cópia para cima já funciona. Falta o que fica na última linha.",
      "The copy upwards already works. What is missing is what stays on the last line."},
     .structure = {"A mesma grade, vista como um vetor só.",
      "The same grid, seen as a single array."},
     .steps = {"1. copie cada linha para a de cima\n"
      "2. da primeira casa da última linha até o fim: célula em branco",
      "1. copy each line to the one above\n"
      "2. from the first cell of the last line to the end: a blank cell"}},
    {.id = "panico",
     .strategy = {"Use as peças prontas: cada uma diz onde parou, e a próxima continua dali.",
      "Use the ready pieces: each says where it stopped, and the next goes on from there."},
     .structure = {"A posição pos e um texto curto para o número da linha.",
      "The position pos and a short text for the line number."},
     .steps = {"1. escreva o motivo\n"
      "2. desça uma linha\n"
      "3. escreva o arquivo, os dois-pontos e o número em texto",
      "1. write the reason\n"
      "2. go down a line\n"
      "3. write the file, the colon and the number as text"}},
    {.id = "entrada",
     .strategy = {"Divida o endereço em duas metades e ponha cada uma no seu campo.",
      "Split the address into two halves and put each in its field."},
     .structure = {"A struct Entrada, com um campo para cada parte.",
      "The struct Entrada, with one field for each part."},
     .steps = {"1. baixo = os 16 bits de baixo\n"
      "2. alto = o endereço empurrado 16 casas para a direita",
      "1. low = the lower 16 bits\n"
      "2. high = the address pushed 16 places to the right"}},
    {.id = "relogio",
     .strategy = {"Transforme tudo em segundos e separe horas, minutos e segundos com divisão e resto.",
      "Turn it all into seconds and split hours, minutes and seconds with division and remainder."},
     .structure = {"Três números de 0 a 59 ou 23, e o texto de 8 letras.",
      "Three numbers from 0 to 59 or 23, and the 8-letter text."},
     .steps = {"1. s = batidas divididas por BATIDAS\n"
      "2. horas, minutos e segundos saem de s\n"
      "3. cada um vira dois algarismos, com dois-pontos no meio",
      "1. s = ticks divided by BATIDAS\n"
      "2. hours, minutes and seconds come from s\n"
      "3. each becomes two digits, with a colon in between"}},
    {.id = "tecla",
     .strategy = {"Trate os shifts primeiro, pois eles contam tanto ao apertar quanto ao soltar.",
      "Handle the shifts first, since they matter both when pressed and when released."},
     .structure = {"A tabela TECLADO e um bool de quem chamou, por endereço.",
      "The table TECLADO and a bool of the caller, by address."},
     .steps = {"1. separe o bit de soltar do código\n"
      "2. se é um shift: anote se está apertado; devolva 0\n"
      "3. se soltou ou está fora da tabela: 0\n"
      "4. ache a letra; com shift, faça maiúscula",
      "1. split the release bit from the code\n"
      "2. if it is a shift: note whether it is down; return 0\n"
      "3. if released or outside the table: 0\n"
      "4. find the letter; with shift, make it a capital"}},
    {.id = "paginas",
     .strategy = {"Só contam páginas inteiras: arredonde o começo para cima e o fim para baixo.",
      "Only whole pages count: round the start up and the end down."},
     .structure = {"Um acumulador e, para cada região, a primeira e a última página.",
      "One accumulator and, for each region, the first and the last page."},
     .steps = {"1. para cada região livre: primeira = começo arredondado para cima; fim = final arredondado para baixo\n"
      "2. se fim passa da primeira, some a diferença",
      "1. for each free region: first = the start rounded up; end = the end rounded down\n"
      "2. if end is past first, add the difference"}},
    {.id = "quadro",
     .strategy = {"Achar não basta: quem vier depois precisa ver que a página tem dono.",
      "Finding is not enough: whoever comes next must see that the page has an owner."},
     .structure = {"Um vetor de bytes, com um bit para cada página.",
      "An array of bytes, with one bit for each page."},
     .steps = {"1. para cada página: se o bit está apagado, acenda-o e devolva o número\n"
      "2. se nenhuma serve, -1",
      "1. for each page: if the bit is off, turn it on and return the number\n"
      "2. if none will do, -1"}},
    {.id = "kmalloc",
     .strategy = {"Percorra os blocos até um livre em que caiba. Corte só se a sobra servir para algo.",
      "Go through the blocks to a free one where it fits. Cut only if what is left is of use."},
     .structure = {"Uma fila de blocos no próprio heap, cada um com o seu cabeçalho.",
      "A row of blocks in the heap itself, each with its header."},
     .steps = {"1. arredonde o pedido para 8\n"
      "2. para cada bloco: se está livre e cabe: se sobram 16 ou mais, crie o cabeçalho da sobra; marque em uso; devolva o que vem depois do cabeçalho",
      "1. round the request to 8\n"
      "2. for each block: if free and it fits: if 16 or more are left, create the header of the rest; mark it in use; return what comes after the header"}},
    {.id = "kfree",
     .strategy = {"Marque o bloco como livre e depois junte todos os vizinhos livres, numa passada.",
      "Mark the block as free and then join all free neighbors, in one pass."},
     .structure = {"O cabeçalho que mora logo antes do endereço recebido.",
      "The header that lives right before the address received."},
     .steps = {"1. marque livre\n"
      "2. para cada bloco livre: enquanto o seguinte também é livre, some o tamanho dele e o do cabeçalho",
      "1. mark it free\n"
      "2. for each free block: while the next one is free too, add its size and its header's"}},
    {.id = "prepara",
     .strategy = {"Monte a pilha na ordem em que a volta da interrupção vai lê-la.",
      "Build the stack in the order in which the return from the interrupt will read it."},
     .structure = {"A pilha, que cresce para baixo: desça e depois grave.",
      "The stack, which grows downwards: go down and then write."},
     .steps = {"1. empilhe os três valores\n"
      "2. empilhe GUARDADOS zeros\n"
      "3. devolva onde a pilha parou",
      "1. push the three values\n"
      "2. push GUARDADOS zeros\n"
      "3. return where the stack stopped"}},
    {.id = "proxima",
     .strategy = {"Dê a volta começando no vizinho e deixe a tarefa atual por último.",
      "Go around starting at the neighbor and leave the current task for last."},
     .structure = {"O vetor de tarefas, percorrido em círculo com o resto da divisão.",
      "The array of tasks, walked in a circle with the remainder."},
     .steps = {"1. para cada distância k de 1 a n: i = (atual + k) % n; se está pronta, ou dormia e já deu a hora, devolva i\n"
      "2. devolva -1",
      "1. for each distance k from 1 to n: i = (current + k) % n; if ready, or asleep and its time has come, return i\n"
      "2. return -1"}},
    {.id = "edita",
     .strategy = {"Separe os dois casos: apagar e juntar uma letra. Os dois acabam com o 0 no lugar.",
      "Split the two cases: erasing and adding a letter. Both end with the 0 in place."},
     .structure = {"O texto e o contador de letras.",
      "The text and the counter of letters."},
     .steps = {"1. se a tecla apaga: se há letra, diminua n\n"
      "2. senão, se ainda cabe: guarde a letra e aumente n\n"
      "3. ponha o 0 em n; devolva n",
      "1. if the key erases: if there is a letter, lower n\n"
      "2. else, if it still fits: keep the letter and raise n\n"
      "3. put the 0 at n; return n"}},
    {.id = "separa",
     .strategy = {"Pule espaços, anote o começo, ande até o fim da palavra e corte ali.",
      "Skip spaces, note the start, walk to the end of the word and cut there."},
     .structure = {"O ponteiro que anda pela linha e o vetor de endereços.",
      "The pointer that walks the line and the array of addresses."},
     .steps = {"1. repita: pule os espaços; se a linha acabou ou o vetor encheu, pare\n"
      "2. anote o endereço; ande até um espaço; troque-o por 0\n"
      "3. devolva a contagem",
      "1. repeat: skip the spaces; if the line ended or the array is full, stop\n"
      "2. note the address; walk to a space; replace it with 0\n"
      "3. return the count"}},
    {.id = "executa",
     .strategy = {"Compare as letras, e não os endereços. Dois textos iguais moram em lugares diferentes.",
      "Compare the letters, not the addresses. Two equal texts live in different places."},
     .structure = {"A tabela de nomes e funções, e uma função sua que compara textos.",
      "The table of names and functions, and a function of yours that compares texts."},
     .steps = {"1. para cada linha da tabela: se as letras são as mesmas, chame a função dela e devolva true\n"
      "2. devolva false",
      "1. for each row of the table: if the letters are the same, call its function and return true\n"
      "2. return false"}},
    {.id = "mapeia",
     .strategy = {"Garanta primeiro que a tabela existe. Só então grave o endereço nela.",
      "First make sure the table exists. Only then write the address in it."},
     .structure = {"Dois níveis: o item do diretório leva à tabela, e o da tabela, à página.",
      "Two levels: the directory's entry leads to the table, and the table's, to the page."},
     .steps = {"1. ache o item do diretório\n"
      "2. se não está presente: peça uma tabela; se não há, false; ligue-a\n"
      "3. abra a tabela e grave o endereço com as opções\n"
      "4. true",
      "1. find the directory's entry\n"
      "2. if not present: ask for a table; if there is none, false; link it\n"
      "3. open the table and write the address with the options\n"
      "4. true"}},
    {.id = "traduz",
     .strategy = {"Siga os dois níveis e pare se algum não estiver presente.",
      "Follow both levels and stop if either is not present."},
     .structure = {"O item do diretório, o da tabela e os 12 bits que sobram do endereço.",
      "The directory's entry, the table's and the 12 bits left of the address."},
     .steps = {"1. item do diretório: se não está presente, SEM_PAGINA\n"
      "2. item da tabela: idem\n"
      "3. junte o endereço da página aos 12 bits de baixo",
      "1. directory's entry: if not present, SEM_PAGINA\n"
      "2. table's entry: the same\n"
      "3. join the page's address to the lower 12 bits"}},
    {.id = "falta",
     .strategy = {"Recuse primeiro o que não tem conserto. O que sobra é um pedido legítimo.",
      "First refuse what cannot be fixed. What is left is a fair request."},
     .structure = {"Os limites do heap e o bit PRESENTE do erro.",
      "The limits of the heap and the PRESENTE bit of the error."},
     .steps = {"1. se está fora do heap: false\n"
      "2. se a página já existia: false\n"
      "3. peça uma página; se não há, false\n"
      "4. mapeie e devolva o resultado",
      "1. if outside the heap: false\n"
      "2. if the page already existed: false\n"
      "3. ask for a page; if there is none, false\n"
      "4. map it and return the result"}},
    {.id = "pedido",
     .strategy = {"Corte o número do setor em pedaços de 8 bits. O último tem só 4.",
      "Cut the sector's number into pieces of 8 bits. The last has only 4."},
     .structure = {"A struct Pedido, com um campo para cada porta.",
      "The struct Pedido, with one field for each port."},
     .steps = {"1. baixo, meio e alto: os bits 0 a 7, 8 a 15 e 16 a 23\n"
      "2. unidade: MODO_LBA junto com os bits 24 a 27",
      "1. low, middle and high: bits 0 to 7, 8 to 15 and 16 to 23\n"
      "2. unit: MODO_LBA joined with bits 24 to 27"}},
    {.id = "carrega",
     .strategy = {"Trate um segmento por vez: copie o que veio do arquivo e zere o resto.",
      "Handle one segment at a time: copy what came from the file and zero the rest."},
     .structure = {"O vetor de segmentos e dois endereços: de onde e para onde.",
      "The array of segments and two addresses: from where and to where."},
     .steps = {"1. para cada segmento a carregar: para cada byte k até na_memoria: se k está no arquivo, copie; senão, 0\n"
      "2. conte o segmento\n"
      "3. devolva a contagem",
      "1. for each segment to load: for each byte k up to na_memoria: if k is in the file, copy it; else, 0\n"
      "2. count the segment\n"
      "3. return the count"}},
};
const int ladder_kernel_count = (int)(sizeof ladder_kernel / sizeof ladder_kernel[0]);
