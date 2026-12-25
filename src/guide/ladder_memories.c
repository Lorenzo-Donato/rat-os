/* The ladder of hints: the exercises of Rat Memories that ask for code. */
#include "guide/ladder_parts.h"

const LadderRow ladder_memories[] = {
    {.id = "mem_narrow",
     .strategy = {"A soma está certa até certo valor. Veja qual variável é pequena demais para o resultado.",
      "The sum is right up to a certain value. See which variable is too small for the result."},
     .structure = {"Uma variável com mais bytes para o total.",
      "A variable with more bytes for the total."},
     .steps = {"1. total num tipo em que caiba a maior soma\n"
      "2. some cada peso\n"
      "3. mostre",
      "1. total in a type that holds the largest sum\n"
      "2. add each weight\n"
      "3. print"}},
    {.id = "mem_byte_of",
     .strategy = {"Troque o tipo do endereço por um que ande de byte em byte. Depois cuide do sinal.",
      "Change the type of the address to one that moves byte by byte. Then take care of the sign."},
     .structure = {"Um const char * e um int para o resultado.",
      "A const char * and an int for the result."},
     .steps = {"1. b = endereço visto como bytes\n"
      "2. valor = b[k]\n"
      "3. se é negativo: some 256",
      "1. b = the address seen as bytes\n"
      "2. value = b[k]\n"
      "3. if negative: add 256"}},
    {.id = "mem_copy_bytes",
     .strategy = {"A função não precisa saber o que copia. Copie a quantidade pedida, sem olhar o conteúdo.",
      "The function need not know what it copies. Copy the amount asked for, without looking at the content."},
     .structure = {"Dois ponteiros para bytes e um contador.",
      "Two pointers to bytes and a counter."},
     .steps = {"Para cada byte k de 0 a n - 1: destino[k] = origem[k].",
      "For each byte k from 0 to n - 1: target[k] = source[k]."}},
    {.id = "mem_decode",
     .strategy = {"Confira a marca antes de tudo. Ela diz em que ordem os quatro bytes se juntam.",
      "Check the mark first of all. It tells in which order the four bytes are joined."},
     .structure = {"Um índice para o começo de cada número e os bytes sem sinal.",
      "One index for the start of each number and the bytes with no sign."},
     .steps = {"1. marca desconhecida: -1\n"
      "2. para cada número: junte os 4 bytes; o que vale menos primeiro em 'I', por último em 'M'",
      "1. unknown mark: -1\n"
      "2. for each number: join the 4 bytes; the least one first in 'I', last in 'M'"}},
    {.id = "mem_dead_frame",
     .strategy = {"Pergunte quem ainda precisa do vetor depois que a função acaba.",
      "Ask who still needs the array after the function ends."},
     .structure = {"Um vetor da main, passado como parâmetro, ou um bloco do heap.",
      "An array of main, passed as a parameter, or a block of the heap."},
     .steps = {"1. a main cria o vetor\n"
      "2. passa-o à função, que o preenche\n"
      "3. a main mostra",
      "1. main creates the array\n"
      "2. passes it to the function, which fills it\n"
      "3. main prints it"}},
    {.id = "mem_read_only",
     .strategy = {"O texto não pode mudar onde está. Trabalhe numa cópia sua.",
      "The text cannot change where it is. Work on a copy of your own."},
     .structure = {"Um vetor de char, em vez de um ponteiro.",
      "An array of char, instead of a pointer."},
     .steps = {"1. crie um vetor iniciado com o texto\n"
      "2. troque a letra nele\n"
      "3. mostre",
      "1. create an array started with the text\n"
      "2. change the letter in it\n"
      "3. print"}},
    {.id = "mem_history",
     .strategy = {"Conte quantos valores já passaram. O resto por 8 diz a casa de cada um.",
      "Count how many values have passed. The remainder by 8 tells the cell of each."},
     .structure = {"Um vetor circular de 8 casas e um contador, os dois estáticos.",
      "A circular array of 8 cells and a counter, both static."},
     .steps = {"1. registra: grave na casa total % 8; some 1 ao total\n"
      "2. lembra: se k é negativo, passa de 7 ou não chegou a existir, -1\n"
      "3. senão: a casa (total - 1 - k) % 8",
      "1. record: write in cell total % 8; add 1 to total\n"
      "2. recall: if k is negative, above 7 or never existed, -1\n"
      "3. else: cell (total - 1 - k) % 8"}},
    {.id = "mem_scratch",
     .strategy = {"O tamanho do rascunho é conhecido antes de rodar. Então ele não precisa do heap.",
      "The size of the scratch space is known before running. So it does not need the heap."},
     .structure = {"Um vetor pequeno na pilha, ou só uma soma.",
      "A small array on the stack, or just a sum."},
     .steps = {"1. para cada número: separe os algarismos num vetor fixo; some\n"
      "2. nenhum malloc",
      "1. for each number: split the digits into a fixed array; add\n"
      "2. no malloc"}},
    {.id = "mem_map",
     .strategy = {"Uma faixa inclui o começo e não inclui o fim.",
      "A range includes its start and does not include its end."},
     .structure = {"O vetor de faixas e um índice.",
      "The array of ranges and an index."},
     .steps = {"1. para cada faixa: se o endereço não vem antes do início e vem antes de início + bytes, devolva a letra\n"
      "2. devolva '?'",
      "1. for each range: if the address is not before the start and is before start + bytes, return the letter\n"
      "2. return '?'"}},
    {.id = "mem_param_size",
     .strategy = {"Dentro da função só chega um endereço. Quem conhece o tamanho precisa contá-lo.",
      "Only an address arrives inside the function. Whoever knows the size must tell it."},
     .structure = {"Mais um parâmetro, com a quantidade.",
      "One more parameter, with the amount."},
     .steps = {"1. na main: passe o vetor e o tamanho\n"
      "2. na função: some de 0 até a quantidade",
      "1. in main: pass the array and the size\n"
      "2. in the function: add from 0 up to the amount"}},
    {.id = "mem_nowhere",
     .strategy = {"Um ponteiro precisa de um alvo antes de ser lido.",
      "A pointer needs a target before it is read."},
     .structure = {"Um ponteiro que começa na primeira casa.",
      "A pointer that starts at the first cell."},
     .steps = {"1. maior aponta para a casa 0\n"
      "2. para cada outra: se vale mais, aponte para ela\n"
      "3. a posição é a diferença entre maior e o começo",
      "1. largest points to cell 0\n"
      "2. for each other one: if worth more, point to it\n"
      "3. the position is the difference between largest and the start"}},
    {.id = "mem_lost_block",
     .strategy = {"A função recebe uma cópia do ponteiro. Dê a ela o endereço do original.",
      "The function receives a copy of the pointer. Give it the address of the original."},
     .structure = {"Um int ** no parâmetro.",
      "An int ** in the parameter."},
     .steps = {"1. na main: passe o endereço do ponteiro\n"
      "2. na função: grave o bloco nesse endereço; confira; preencha por ele",
      "1. in main: pass the address of the pointer\n"
      "2. in the function: write the block at that address; check; fill through it"}},
    {.id = "mem_range",
     .strategy = {"Pare quando chegar em fim, e antes de ler.",
      "Stop on reaching end, and before reading."},
     .structure = {"O próprio ponteiro inicio.",
      "The pointer start itself."},
     .steps = {"1. enquanto inicio não é fim: se o valor é o alvo, devolva inicio; avance\n"
      "2. devolva fim",
      "1. while start is not end: if the value is the target, return start; move on\n"
      "2. return end"}},
    {.id = "mem_overlap",
     .strategy = {"Descubra de que lado começar para não apagar o que ainda será lido.",
      "Find out from which side to start so as not to erase what is still to be read."},
     .structure = {"Dois ponteiros para bytes. Um contador que sobe ou desce.",
      "Two pointers to bytes. A counter that goes up or down."},
     .steps = {"1. se destino vem depois da origem: copie do último ao primeiro\n"
      "2. senão: do primeiro ao último",
      "1. if the target comes after the source: copy from last to first\n"
      "2. else: from first to last"}},
    {.id = "mem_two_stars",
     .strategy = {"Tirar um nó é mudar o elo que levava a ele. Trate o primeiro como qualquer outro.",
      "Removing a node is changing the link that led to it. Treat the first like any other."},
     .structure = {"Um ponteiro para o elo atual, e um para o nó que sai.",
      "A pointer to the current link, and one to the node that leaves."},
     .steps = {"1. enquanto o elo leva a um nó: se tem o valor: guarde o nó; o elo pula para o próximo; libere o nó\n"
      "2. senão: o elo passa a ser o campo prox desse nó",
      "1. while the link leads to a node: if it has the value: keep the node; the link skips to the next; free the node\n"
      "2. else: the link becomes that node's prox field"}},
    {.id = "mem_four",
     .strategy = {"Peça o espaço, encha, mostre ao contrário e devolva.",
      "Ask for the space, fill it, print it backwards and give it back."},
     .structure = {"Um bloco para quatro int.",
      "A block for four int."},
     .steps = {"1. peça 4 inteiros; confira\n"
      "2. de 0 a 3: guarde uma leitura\n"
      "3. de 3 a 0: mostre\n"
      "4. libere",
      "1. ask for 4 integers; check\n"
      "2. from 0 to 3: keep a reading\n"
      "3. from 3 to 0: print\n"
      "4. free it"}},
    {.id = "mem_sizeof",
     .strategy = {"malloc conta bytes, e o programa conta números. Converta um no outro.",
      "malloc counts bytes, and the program counts numbers. Convert one into the other."},
     .structure = {"O mesmo bloco, com o pedido certo.",
      "The same block, with the right request."},
     .steps = {"1. bytes = quantidade vezes o tamanho de um elemento\n"
      "2. peça esses bytes",
      "1. bytes = amount times the size of one element\n"
      "2. ask for those bytes"}},
    {.id = "mem_refusal",
     .strategy = {"Trate a recusa antes de escrever qualquer coisa.",
      "Deal with the refusal before writing anything."},
     .structure = {"O ponteiro devolvido, que pode ser NULL.",
      "The returned pointer, which may be NULL."},
     .steps = {"1. peça n inteiros\n"
      "2. se veio NULL: devolva NULL\n"
      "3. ponha valor em todos\n"
      "4. devolva o endereço",
      "1. ask for n integers\n"
      "2. if NULL came: return NULL\n"
      "3. put value in all\n"
      "4. return the address"}},
    {.id = "mem_census",
     .strategy = {"Contar é somar ao que já havia. Garanta que havia zero.",
      "Counting is adding to what was there. Make sure there was zero."},
     .structure = {"Um bloco de contadores que nasce zerado.",
      "A block of counters born at zero."},
     .steps = {"1. peça os contadores já em 0\n"
      "2. para cada rato: some 1 ao setor dele\n"
      "3. mostre; libere",
      "1. ask for the counters already at 0\n"
      "2. for each rat: add 1 to its sector\n"
      "3. print; free"}},
    {.id = "mem_stale",
     .strategy = {"Depois de crescer, só o endereço novo vale.",
      "After growing, only the new address holds."},
     .structure = {"Dois ponteiros por um instante: o antigo e o novo.",
      "Two pointers for an instant: the old and the new."},
     .steps = {"1. maior = o bloco aumentado\n"
      "2. se deu certo: v passa a ser maior\n"
      "3. escreva em v",
      "1. larger = the grown block\n"
      "2. if it worked: v becomes larger\n"
      "3. write to v"}},
    {.id = "mem_until_zero",
     .strategy = {"Antes de guardar cada número, veja se ainda há lugar.",
      "Before keeping each number, see whether there is still room."},
     .structure = {"Um bloco, quantos estão em uso e quantos cabem.",
      "A block, how many are in use and how many fit."},
     .steps = {"1. leia x\n"
      "2. enquanto x não é 0: se está cheio, aumente o bloco; guarde x; leia outro\n"
      "3. mostre a quantidade e os números ao contrário; libere",
      "1. read x\n"
      "2. while x is not 0: if full, grow the block; keep x; read another\n"
      "3. print the amount and the numbers backwards; free"}},
    {.id = "mem_raise",
     .strategy = {"O pedido pode ser negado. Não perca o único endereço do bloco antigo.",
      "The request may be refused. Do not lose the only address of the old block."},
     .structure = {"Um segundo ponteiro para receber a resposta.",
      "A second pointer to take the answer."},
     .steps = {"1. novo = resposta do pedido\n"
      "2. se não é NULL: v = novo\n"
      "3. some pelos endereços de v\n"
      "4. libere v",
      "1. new = the answer to the request\n"
      "2. if not NULL: v = new\n"
      "3. add through v\n"
      "4. free v"}},
    {.id = "mem_doubling",
     .strategy = {"Cada mudança copia tudo. Mude menos vezes, com mais espaço em cada uma.",
      "Each move copies everything. Move fewer times, with more room each time."},
     .structure = {"O mesmo bloco e um contador de capacidade.",
      "The same block and a counter of capacity."},
     .steps = {"1. se está cheio: capacidade passa a ser o dobro, ou 1 se era 0; peça de novo\n"
      "2. guarde o número",
      "1. if full: capacity becomes double, or 1 if it was 0; ask again\n"
      "2. keep the number"}},
    {.id = "mem_release_list",
     .strategy = {"Soltar um nó apaga o caminho para o seguinte. Anote-o antes.",
      "Releasing a node erases the way to the next. Note it first."},
     .structure = {"Um ponteiro a mais, para o próximo.",
      "One more pointer, for the next."},
     .steps = {"Enquanto há nó: guarde o próximo; libere o nó; vá para o guardado.",
      "While there is a node: keep the next; free the node; go to the kept one."}},
    {.id = "mem_refcount",
     .strategy = {"Cada função muda a contagem em 1. Só uma delas pode liberar.",
      "Each function changes the count by 1. Only one of them may free."},
     .structure = {"Um campo da struct com o número de donos.",
      "A field of the struct with the number of owners."},
     .steps = {"1. acende: peça a struct; se veio, donos = 1\n"
      "2. pega: some 1\n"
      "3. solta: se é NULL, 0; tire 1; se chegou a 0, libere; devolva quantos restam",
      "1. light: ask for the struct; if it came, owners = 1\n"
      "2. take: add 1\n"
      "3. drop: if NULL, 0; take 1; if it reached 0, free; return how many are left"}},
    {.id = "mem_early_exit",
     .strategy = {"Siga cada caminho até o return e veja o que ficou alugado.",
      "Follow each path to its return and see what is still leased."},
     .structure = {"O mesmo bloco. Nada novo.",
      "The same block. Nothing new."},
     .steps = {"No caminho do número negativo: mostre -1; libere o bloco; só então saia.",
      "On the path of the negative number: print -1; free the block; only then leave."}},
    {.id = "mem_two_owners",
     .strategy = {"Copiar a struct copia o endereço, e não o bloco. Dê a b o seu próprio.",
      "Copying the struct copies the address, not the block. Give b its own."},
     .structure = {"Um segundo bloco do mesmo tamanho.",
      "A second block of the same size."},
     .steps = {"1. peça um bloco para b; confira\n"
      "2. copie as marcas uma a uma\n"
      "3. libere os dois, cada um uma vez",
      "1. ask for a block for b; check\n"
      "2. copy the marks one by one\n"
      "3. free both, once each"}},
    {.id = "mem_swap_owner",
     .strategy = {"Teste a ordem com um só mapa, de um só dono: quem entra é quem sai.",
      "Test the order with a single map and a single owner: the one coming in is the one leaving."},
     .structure = {"O mesmo contador de donos.",
      "The same counter of owners."},
     .steps = {"1. primeiro pegue o novo\n"
      "2. depois solte o antigo\n"
      "3. então guarde o novo no lugar",
      "1. first take the new one\n"
      "2. then drop the old one\n"
      "3. then keep the new one in the place"}},
    {.id = "mem_loop_leak",
     .strategy = {"Cada volta aluga um bloco. A mesma volta precisa devolvê-lo.",
      "Each round leases a block. The same round must return it."},
     .structure = {"O mesmo ponteiro, que renasce a cada volta.",
      "The same pointer, born again on each round."},
     .steps = {"1. para cada fileira: peça; leia; some; mostre; libere\n"
      "2. depois do laço, não há nada a liberar",
      "1. for each row: ask; read; add; print; free\n"
      "2. after the loop, there is nothing to free"}},
    {.id = "mem_terminator",
     .strategy = {"Conte o que strcpy escreve, e não só as letras.",
      "Count what strcpy writes, not only the letters."},
     .structure = {"Um bloco com uma casa a mais.",
      "A block with one cell to spare."},
     .steps = {"1. peça o tamanho do texto mais 1\n"
      "2. copie; mostre; libere",
      "1. ask for the length of the text plus 1\n"
      "2. copy; print; free"}},
    {.id = "mem_inside",
     .strategy = {"Um endereço dentro do bloco vale enquanto o bloco vale.",
      "An address inside the block holds while the block holds."},
     .structure = {"Um int com a cópia do valor, ou só outra ordem das linhas.",
      "One int with a copy of the value, or just another order of the lines."},
     .steps = {"1. ache o maior\n"
      "2. mostre-o\n"
      "3. só então libere",
      "1. find the largest\n"
      "2. print it\n"
      "3. only then free"}},
    {.id = "mem_safe_copy",
     .strategy = {"Reserve a última casa para o fim do texto. O resto é para as letras.",
      "Reserve the last cell for the end of the text. The rest is for the letters."},
     .structure = {"Um índice, que vale para os dois textos.",
      "One index, which works for both texts."},
     .steps = {"1. enquanto cabe mais uma letra e a origem não acabou: copie\n"
      "2. ponha o fim do texto\n"
      "3. devolva se a origem tinha acabado",
      "1. while one more letter fits and the source has not ended: copy\n"
      "2. put the end of the text\n"
      "3. return whether the source had ended"}},
    {.id = "mem_trusted_size",
     .strategy = {"Não confie no tamanho escrito: compare-o com o que chegou e com o espaço que há.",
      "Do not trust the size written: compare it with what arrived and with the room there is."},
     .structure = {"Dois limites a conferir antes de copiar.",
      "Two limits to check before copying."},
     .steps = {"1. tamanho = primeiro byte\n"
      "2. se é negativo, passa do que chegou ou não cabe com o fim do texto: -1\n"
      "3. senão: copie, feche o texto e mostre",
      "1. size = first byte\n"
      "2. if negative, above what arrived or does not fit with the end of the text: -1\n"
      "3. else: copy, close the text and print"}},
    {.id = "mem_align_up",
     .strategy = {"Passe do próximo múltiplo por pouco e depois corte a sobra.",
      "Go just past the next multiple and then cut off the excess."},
     .structure = {"Nenhuma variável é necessária.",
      "No variable is needed."},
     .steps = {"1. some a - 1 a n\n"
      "2. tire o que passa do múltiplo de a",
      "1. add a - 1 to n\n"
      "2. remove what is above the multiple of a"}},
    {.id = "mem_misaligned",
     .strategy = {"O valor não pode ser lido onde está. Leve os bytes para um lugar que sirva.",
      "The value cannot be read where it is. Take the bytes to a place that fits."},
     .structure = {"Um int local.",
      "A local int."},
     .steps = {"1. crie um int\n"
      "2. copie para ele os 4 bytes a partir do byte 1\n"
      "3. mostre",
      "1. create an int\n"
      "2. copy the 4 bytes from byte 1 into it\n"
      "3. print"}},
    {.id = "mem_compare_holes",
     .strategy = {"Compare o que tem significado. O espaço entre os campos não tem.",
      "Compare what has a meaning. The space between the fields has none."},
     .structure = {"As duas structs, campo a campo.",
      "The two structs, field by field."},
     .steps = {"1. iguais = tipos iguais e valores iguais\n"
      "2. mostre 1 ou 0",
      "1. equal = equal types and equal values\n"
      "2. print 1 or 0"}},
    {.id = "mem_save",
     .strategy = {"Defina a posição de cada byte no arquivo e siga-a nos dois sentidos.",
      "Set the position of each byte in the file and follow it both ways."},
     .structure = {"Um índice nos bytes. Para ler, junte com deslocamentos e refaça o sinal.",
      "An index into the bytes. To read, join with shifts and rebuild the sign."},
     .steps = {"1. gravar: 1 byte do tipo; 4 da vida; 2 do nível, sempre do que vale menos\n"
      "2. ler: junte na mesma ordem\n"
      "3. nível: se passa de 32767, tire 65536",
      "1. write: 1 byte of type; 4 of health; 2 of level, always from the least one\n"
      "2. read: join in the same order\n"
      "3. level: if above 32767, take 65536"}},
    {.id = "mem_aligned_region",
     .strategy = {"Alinhe o endereço, e não a distância desde o começo.",
      "Align the address, not the distance from the start."},
     .structure = {"Um int com o endereço livre e outro com ele arredondado.",
      "One int with the free address and another with it rounded up."},
     .steps = {"1. livre = base + usado\n"
      "2. certo = livre arredondado para cima até um múltiplo de a\n"
      "3. se certo + bytes passa do fim: -1\n"
      "4. usado = certo + bytes - base; devolva certo",
      "1. free = base + used\n"
      "2. right = free rounded up to a multiple of a\n"
      "3. if right + bytes is past the end: -1\n"
      "4. used = right + bytes - base; return right"}},
    {.id = "mem_fragmented",
     .strategy = {"Teste cada começo possível. Só serve se todos os n seguintes estão livres.",
      "Test each possible start. It only works if all the next n are free."},
     .structure = {"O mapa de bits e um contador de livres seguidos.",
      "The bitmap and a counter of free ones in a row."},
     .steps = {"1. seguidos = 0\n"
      "2. para cada bit: se está em uso, seguidos = 0; senão, some 1\n"
      "3. se chegou a n: ligue os n bits e devolva o primeiro\n"
      "4. devolver: desligue os n bits",
      "1. run = 0\n"
      "2. for each bit: if in use, run = 0; else, add 1\n"
      "3. if it reached n: turn the n bits on and return the first\n"
      "4. give back: turn the n bits off"}},
    {.id = "mem_compact",
     .strategy = {"Trate os vivos em ordem e empurre cada um para onde o anterior acabou.",
      "Handle the live ones in order and push each to where the previous one ended."},
     .structure = {"Um marcador com a próxima posição livre.",
      "A marker with the next free position."},
     .steps = {"1. lugar = 0\n"
      "2. para cada bloco vivo: copie os bytes para lugar, do primeiro ao último; inicio = lugar; lugar anda o tamanho\n"
      "3. devolva lugar",
      "1. place = 0\n"
      "2. for each live block: copy its bytes to place, from first to last; start = place; place moves by the size\n"
      "3. return place"}},
    {.id = "mem_arena_alloc",
     .strategy = {"Ache o começo alinhado, confira se cabe e só então marque como usado.",
      "Find the aligned start, check that it fits and only then mark it as used."},
     .structure = {"Um int com o começo do pedaço.",
      "One int with the start of the piece."},
     .steps = {"1. inicio = usado arredondado para 4\n"
      "2. se inicio + bytes passa da capacidade: NULL\n"
      "3. usado = inicio + bytes\n"
      "4. devolva base + inicio",
      "1. start = used rounded up to 4\n"
      "2. if start + bytes is past the capacity: NULL\n"
      "3. used = start + bytes\n"
      "4. return base + start"}},
    {.id = "mem_marks",
     .strategy = {"Voltar a arena é só mudar um número. Recuse as marcas que não fazem sentido.",
      "Rolling the arena back is just changing a number. Refuse the marks that make no sense."},
     .structure = {"O próprio campo usado.",
      "The field used itself."},
     .steps = {"1. marca: devolva usado\n"
      "2. volta: se a marca está entre 0 e usado, usado = marca",
      "1. mark: return used\n"
      "2. back: if the mark is between 0 and used, used = mark"}},
    {.id = "mem_one_lease",
     .strategy = {"Todos os nós vivem e morrem juntos. Um aluguel dá conta de todos.",
      "All the nodes live and die together. One lease covers them all."},
     .structure = {"Um bloco com n nós seguidos.",
      "A block with n nodes in a row."},
     .steps = {"1. peça n nós de uma vez\n"
      "2. o nó i é o elemento i; ligue-o ao anterior\n"
      "3. percorra; libere o bloco",
      "1. ask for n nodes at once\n"
      "2. node i is element i; link it to the previous one\n"
      "3. walk through; free the block"}},
    {.id = "mem_escaped",
     .strategy = {"Voltar à marca devolve o lugar para o próximo que pedir. O resultado precisa sobreviver a isso.",
      "Going back to the mark gives the place to whoever asks next. The result must survive that."},
     .structure = {"A mesma arena. Muda quem marca e quem volta.",
      "The same arena. What changes is who marks and who goes back."},
     .steps = {"1. a função pede o resultado e não volta à marca\n"
      "2. quem chama marca antes de tudo e volta no fim",
      "1. the function asks for the result and does not go back to the mark\n"
      "2. the caller marks before everything and goes back at the end"}},
    {.id = "mem_chain",
     .strategy = {"Só peça outro bloco quando o atual não servir, e não perca o anterior.",
      "Only ask for another block when the current one will not do, and do not lose the previous one."},
     .structure = {"Uma lista de blocos: o atual aponta para o anterior.",
      "A list of blocks: the current one points to the previous."},
     .steps = {"1. se não há bloco ou não cabe: peça um; confira; ligue ao atual; ele vira o atual\n"
      "2. entregue as próximas n casas\n"
      "3. soltar: guarde o anterior, libere, siga",
      "1. if there is no block or it does not fit: ask for one; check; link it to the current; it becomes the current\n"
      "2. hand over the next n cells\n"
      "3. release: keep the previous, free, go on"}},
    {.id = "mem_pool",
     .strategy = {"Uma vaga livre não guarda nada. Use o lugar dela para dizer qual é a próxima.",
      "A free slot keeps nothing. Use its place to tell which is the next."},
     .structure = {"Uma lista de vagas livres, feita de números.",
      "A list of free slots, made of numbers."},
     .steps = {"1. abre: cada vaga aponta para a seguinte; a última, -1\n"
      "2. pede: a primeira sai; livre passa à próxima dela\n"
      "3. devolve: a vaga aponta para livre; livre é a vaga",
      "1. open: each slot points to the next; the last, -1\n"
      "2. ask: the first leaves; free moves to its next\n"
      "3. give back: the slot points to free; free is the slot"}},
    {.id = "mem_pool_twice",
     .strategy = {"Conte quantas vezes a mesma vaga é devolvida.",
      "Count how many times the same slot is given back."},
     .structure = {"Nada novo: uma marca de que o rato já morreu, ou uma linha a menos.",
      "Nothing new: a mark that the rat is already dead, or one line less."},
     .steps = {"1. ao morrer: devolva a vaga uma vez só\n"
      "2. nos golpes seguintes: não devolva de novo",
      "1. on dying: give the slot back only once\n"
      "2. on the next blows: do not give it back again"}},
    {.id = "mem_slot_size",
     .strategy = {"Descubra quantas vagas cada pedido toma, arredondando para cima.",
      "Find out how many slots each request takes, rounding up."},
     .structure = {"Um total e, para comparar, o melhor custo até agora.",
      "A total and, to compare, the best cost so far."},
     .steps = {"1. custo: para cada pedido: vagas = (pedido + vaga - 1) / vaga; some vagas vezes (vaga + 4)\n"
      "2. melhor: teste cada opção; troque só se gasta menos",
      "1. cost: for each request: slots = (request + slot - 1) / slot; add slots times (slot + 4)\n"
      "2. best: test each option; change only if it spends less"}},
    {.id = "mem_slab",
     .strategy = {"Procure a página com espaço, depois a vaga livre dentro dela.",
      "Look for a page with room, then for the free slot in it."},
     .structure = {"Um número por página, em que cada bit é uma vaga.",
      "One number per page, where each bit is a slot."},
     .steps = {"1. para cada página: para cada vaga v: se o bit está desligado: ligue e devolva página * 8 + v\n"
      "2. devolver: página = n / 8; vaga = n % 8; desligue",
      "1. for each page: for each slot v: if the bit is off: turn it on and return page * 8 + v\n"
      "2. give back: page = n / 8; slot = n % 8; turn it off"}},
    {.id = "mem_keith",
     .strategy = {"Uma divisão inteira diz a página. O resto diz a distância dentro dela.",
      "A whole division tells the page. The remainder tells the distance inside it."},
     .structure = {"Nenhuma tabela: só contas com o endereço.",
      "No table: only sums with the address."},
     .steps = {"1. potencia: comece em 16 e dobre até caber\n"
      "2. pagina: endereço menos o resto por 4096\n"
      "3. vaga: o resto dividido pelo tamanho",
      "1. power: start at 16 and double until it fits\n"
      "2. page: address minus the remainder by 4096\n"
      "3. slot: the remainder divided by the size"}},
    {.id = "mem_stack_alloc",
     .strategy = {"Cada pedaço leva um bilhete que diz onde começa o de antes.",
      "Each piece carries a note that tells where the one before starts."},
     .structure = {"Um vetor, o topo e a posição do último cabeçalho.",
      "An array, the top and the position of the last header."},
     .steps = {"1. pede: se topo + 1 + n passa de 64, NULL; grave ultimo em topo; ultimo = topo; topo anda n + 1; devolva a casa depois do cabeçalho\n"
      "2. devolve: se está vazia, nada; topo = ultimo; ultimo = o que estava gravado ali",
      "1. ask: if top + 1 + n is above 64, NULL; write last at top; last = top; top moves n + 1; return the cell after the header\n"
      "2. give back: if empty, nothing; top = last; last = what was written there"}},
    {.id = "mem_fits",
     .strategy = {"São duas buscas: uma para no primeiro que serve; a outra olha todos.",
      "These are two searches: one stops at the first that fits; the other looks at all."},
     .structure = {"Um índice que começa em -1 para o melhor.",
      "An index that starts at -1 for the best."},
     .steps = {"1. primeiro: o primeiro com livres[i] >= bytes\n"
      "2. melhor: entre os que cabem, troque só se for menor que o guardado\n"
      "3. nenhum: -1",
      "1. first: the first with livres[i] >= bytes\n"
      "2. best: among those that fit, change only if smaller than the kept one\n"
      "3. none: -1"}},
    {.id = "mem_coalesce",
     .strategy = {"O vizinho livre pode estar dos dois lados.",
      "The free neighbor may be on either side."},
     .structure = {"O mesmo vetor de blocos.",
      "The same array of blocks."},
     .steps = {"1. marque livre\n"
      "2. se o de depois é livre: some-o a este\n"
      "3. se o de antes é livre: some este a ele",
      "1. mark it free\n"
      "2. if the one after is free: add it to this one\n"
      "3. if the one before is free: add this one to it"}},
    {.id = "mem_buddy_split",
     .strategy = {"Primeiro decida o tamanho. Depois escolha o menor bloco em que ele cabe e corte.",
      "First decide the size. Then choose the smallest block where it fits and cut."},
     .structure = {"O vetor livres, em que a casa i é o byte i * 16.",
      "The array livres, where cell i is byte i * 16."},
     .steps = {"1. precisa = potência de dois que cabe o pedido\n"
      "2. ache o menor livre que serve; tire-o da lista\n"
      "3. enquanto é maior que precisa: corte ao meio; a metade de trás fica livre\n"
      "4. devolva o início",
      "1. need = power of two that holds the request\n"
      "2. find the smallest free one that fits; take it off the list\n"
      "3. while larger than need: cut in half; the back half becomes free\n"
      "4. return the start"}},
    {.id = "mem_buddy",
     .strategy = {"O parceiro está sempre a uma troca de bit de distância. Junte enquanto puder.",
      "The buddy is always one bit flip away. Join while you can."},
     .structure = {"O vetor livres e o operador ^.",
      "The array livres and the operator ^."},
     .steps = {"1. enquanto tamanho é menor que 256: parceiro = inicio ^ tamanho; se ele não está livre com o mesmo tamanho, pare; tire-o; inicio = o menor dos dois; dobre o tamanho\n"
      "2. anote em livres",
      "1. while size is less than 256: buddy = start ^ size; if it is not free with the same size, stop; remove it; start = the smaller of the two; double the size\n"
      "2. note it in livres"}},
    {.id = "mem_size_class",
     .strategy = {"Descubra o passo entre as classes naquela faixa. Depois arredonde para cima.",
      "Find the step between classes in that range. Then round up."},
     .structure = {"Um int com o passo e outro com o topo da faixa.",
      "One int with the step and another with the top of the range."},
     .steps = {"1. passo = 16; topo = 128\n"
      "2. enquanto bytes passa do topo: dobre os dois; o passo começa em 32 na primeira vez\n"
      "3. arredonde bytes para um múltiplo do passo",
      "1. step = 16; top = 128\n"
      "2. while bytes is above top: double both; the step starts at 32 the first time\n"
      "3. round bytes up to a multiple of the step"}},
    {.id = "mem_remote",
     .strategy = {"Antes de recusar, veja se há blocos na lista de quem é de fora.",
      "Before refusing, see whether there are blocks on the outsiders' list."},
     .structure = {"Duas listas: a da dona e a dos outros.",
      "Two lists: the owner's and the others'."},
     .steps = {"1. se livre está vazia: livre recebe a lista de fora; a de fora fica vazia\n"
      "2. só então, se ainda está vazia: recuse",
      "1. if free is empty: free takes the outside list; the outside one becomes empty\n"
      "2. only then, if still empty: refuse"}},
    {.id = "mem_tlsf",
     .strategy = {"Primeiro a potência, depois a fatia dentro dela.",
      "First the power, then the slice inside it."},
     .structure = {"Dois int, entregues pelos endereços fl e sl.",
      "Two int, handed over through the addresses fl and sl."},
     .steps = {"1. fl = 0; enquanto o dobro da potência ainda cabe em bytes: fl + 1\n"
      "2. sl = (bytes - potência) dividido por um quarto da potência",
      "1. fl = 0; while twice the power still fits in bytes: fl + 1\n"
      "2. sl = (bytes - power) divided by a quarter of the power"}},
    {.id = "mem_bitmap",
     .strategy = {"Pergunte se a primeira metade está vazia. Se está, pule-a inteira.",
      "Ask whether the first half is empty. If so, skip it whole."},
     .structure = {"O próprio mapa e um int com a posição.",
      "The map itself and one int with the position."},
     .steps = {"1. apague os bits antes de desde; se sobrou 0: -1\n"
      "2. pos = 0\n"
      "3. para cada tamanho 16, 8, 4, 2, 1: se os bits de baixo são 0: empurre o mapa e some o tamanho a pos",
      "1. erase the bits before the start; if 0 is left: -1\n"
      "2. pos = 0\n"
      "3. for each size 16, 8, 4, 2, 1: if the lower bits are 0: push the map and add the size to pos"}},
    {.id = "mem_cache",
     .strategy = {"Transforme cada endereço em linha, e cada linha em lugar.",
      "Turn each address into a line, and each line into a place."},
     .structure = {"Um vetor com a linha que ocupa cada lugar.",
      "An array with the line that holds each place."},
     .steps = {"1. todos os lugares: vazio (-1)\n"
      "2. para cada endereço: linha = endereço / 64; lugar = linha % casas; se há outra linha ali, conte uma falta e troque",
      "1. every place: empty (-1)\n"
      "2. for each address: line = address / 64; place = line % casas; if another line is there, count a miss and replace it"}},
    {.id = "mem_soa",
     .strategy = {"O mesmo índice vale para todos os vetores: é ele que diz de quem é o dado.",
      "The same index holds for every array: it tells whose data it is."},
     .structure = {"Uma struct com um vetor por campo e um contador.",
      "A struct with one array per field and a counter."},
     .steps = {"1. separa: para cada i: copie x e vida para a casa i; anote n\n"
      "2. anda: para cada i: se a vida é maior que 0, some dx",
      "1. split: for each i: copy x and health to cell i; note n\n"
      "2. walk: for each i: if health is above 0, add dx"}},
    {.id = "mem_dense",
     .strategy = {"Tape o buraco com o último e olhe de novo o mesmo lugar.",
      "Fill the gap with the last one and look at the same place again."},
     .structure = {"Um índice e o contador n, que diminui.",
      "An index and the counter n, which goes down."},
     .steps = {"1. i = 0\n"
      "2. enquanto i é menor que n: se está morto: copie o último para i, nos dois vetores; diminua n; senão: avance i",
      "1. i = 0\n"
      "2. while i is less than n: if dead: copy the last to i, in both arrays; lower n; else: move i on"}},
    {.id = "mem_scan",
     .strategy = {"Não procure uma vaga: lembre-se de quais foram devolvidas.",
      "Do not search for a slot: remember which were given back."},
     .structure = {"Uma pilha de vagas devolvidas e quantas nunca foram usadas.",
      "A stack of slots given back and how many were never used."},
     .steps = {"1. cria: se a pilha tem vaga, use a do topo; senão, se restam novas, use a próxima; senão, -1\n"
      "2. destroi: empilhe a vaga",
      "1. create: if the stack has a slot, use the top one; else, if new ones are left, use the next; else, -1\n"
      "2. destroy: push the slot"}},
    {.id = "mem_worst",
     .strategy = {"Em ordem, as duas respostas têm lugar certo.",
      "In order, both answers have a fixed place."},
     .structure = {"Um vetor com os custos.",
      "An array with the costs."},
     .steps = {"1. guarde os custos; ordene\n"
      "2. mostre o da posição (n - 1) / 2 e o último",
      "1. keep the costs; sort\n"
      "2. print the one at position (n - 1) / 2 and the last"}},
    {.id = "mem_header",
     .strategy = {"Faça a conta em bytes e só depois diga de que tipo é o endereço.",
      "Do the sum in bytes and only then say what type the address is."},
     .structure = {"Um char * para somar e subtrair.",
      "A char * to add and subtract."},
     .steps = {"1. arredonda: some 7 e tire o resto por 8\n"
      "2. cabecalho: p em bytes, menos 8\n"
      "3. vizinho: c em bytes, mais 8 e mais o tamanho do bloco",
      "1. round: add 7 and take off the remainder by 8\n"
      "2. header: p in bytes, minus 8\n"
      "3. neighbor: c in bytes, plus 8 and plus the block's size"}},
    {.id = "mem_my_malloc",
     .strategy = {"Ande de cabeçalho em cabeçalho até um bloco livre em que caiba.",
      "Go from header to header up to a free block where it fits."},
     .structure = {"Um ponteiro para o cabeçalho atual.",
      "A pointer to the current header."},
     .steps = {"1. arredonde o pedido\n"
      "2. enquanto não chegou ao fim do heap: se está livre e cabe: corte se sobram 16 ou mais; marque em uso; devolva o que vem depois do cabeçalho; senão, vá ao vizinho\n"
      "3. NULL",
      "1. round the request\n"
      "2. while the end of the heap is not reached: if free and it fits: cut if 16 or more are left; mark in use; return what comes after the header; else, go to the neighbor\n"
      "3. NULL"}},
    {.id = "mem_my_free",
     .strategy = {"Marque livre e depois faça uma passada que junta os livres seguidos.",
      "Mark it free and then make one pass that joins free ones in a row."},
     .structure = {"Um ponteiro para o cabeçalho atual.",
      "A pointer to the current header."},
     .steps = {"1. se é NULL: nada\n"
      "2. marque livre\n"
      "3. para cada bloco: enquanto ele e o vizinho são livres, some o vizinho a ele",
      "1. if NULL: nothing\n"
      "2. mark it free\n"
      "3. for each block: while it and its neighbor are free, add the neighbor to it"}},
    {.id = "mem_my_realloc",
     .strategy = {"Só solte o antigo quando o novo já estiver pronto e com a cópia feita.",
      "Only release the old one when the new one is ready and the copy is done."},
     .structure = {"Dois ponteiros por um instante e o menor dos dois tamanhos.",
      "Two pointers for an instant and the smaller of the two sizes."},
     .steps = {"1. novo = meu_malloc(tamanho novo)\n"
      "2. se é NULL: devolva NULL, sem tocar no antigo\n"
      "3. copie o menor dos dois tamanhos\n"
      "4. solte o antigo; devolva o novo",
      "1. new = my malloc of the new size\n"
      "2. if NULL: return NULL, without touching the old one\n"
      "3. copy the smaller of the two sizes\n"
      "4. release the old one; return the new"}},
    {.id = "mem_architect",
     .strategy = {"Junte as duas funções que você já escreveu e trate a primeira chamada à parte.",
      "Join the two functions you already wrote and treat the first call apart."},
     .structure = {"Cabeçalhos de 8 bytes dentro do próprio heap.",
      "Headers of 8 bytes inside the heap itself."},
     .steps = {"1. na primeira vez: crie um bloco livre com tudo\n"
      "2. pedir: o primeiro livre em que cabe; corte se a sobra serve\n"
      "3. devolver: marque livre e junte os vizinhos",
      "1. the first time: create one free block with everything\n"
      "2. ask: the first free one where it fits; cut if the rest is of use\n"
      "3. give back: mark it free and join the neighbors"}},
};
const int ladder_memories_count = (int)(sizeof ladder_memories / sizeof ladder_memories[0]);
