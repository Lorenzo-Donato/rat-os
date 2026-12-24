/* Slips and texts of act 11 on memory. */
#include <stdio.h>

#include "core/kernel_memory.h"
#include "core/teaching_parts.h"

/* --- paginas ------------------------------------------------------------------ */

OUTPUT(paginas_loose) { memory_pages(in, PAGES_LOOSE, out, size); }
OUTPUT(paginas_any) { memory_pages(in, PAGES_ANY_TYPE, out, size); }
OUTPUT(paginas_negative) { memory_pages(in, PAGES_NEGATIVE, out, size); }

static const Slip paginas_slips[] = {
    {paginas_loose,
     {"Onde começa a primeira página inteira desta região?", "Where does the first whole page of this region start?"},
     {"tamanho / PAGINA supõe que a região começa num múltiplo de PAGINA. Arredonde o começo para cima e o fim para baixo, e só depois subtraia.",
      "tamanho / PAGINA assumes that the region starts at a multiple of PAGINA. Round the start up and the end down, and only then subtract."}},
    {paginas_any,
     {"Todas estas regiões são suas?", "Are all these regions yours?"},
     {"As de outro tipo são da BIOS ou de aparelhos. Escrever nelas derruba a máquina: conte só as de tipo LIVRE.",
      "Those of another type belong to the BIOS or to devices. Writing to them brings the machine down: count only those of type LIVRE."}},
    {paginas_negative,
     {"Quantas páginas inteiras cabem em 100 bytes?", "How many whole pages fit in 100 bytes?"},
     {"Numa região pequena, o começo arredondado passa do fim, e a diferença fica negativa. Some só quando ela é positiva.",
      "In a small region, the rounded start goes past the end, and the difference is negative. Add it only when it is positive."}},
};

static void paginas_explain(const MissionInput *in, char *out, size_t size)
{
    if (in->count < 4) {
        snprintf(out, size, "%s", tell_english() ? "No region, no page." : "Sem região, sem página.");
        return;
    }
    int start = (int)in->v[1], end = start + (int)in->v[2];
    snprintf(out, size, tell_english() ? "The 1st region goes from %d to %d; pages from %d to %d."
                                       : "A 1ª região vai de %d a %d; páginas de %d a %d.",
             start, end, (start + PAGE_BYTES - 1) / PAGE_BYTES * PAGE_BYTES, end / PAGE_BYTES * PAGE_BYTES);
}

/* --- quadro ------------------------------------------------------------------- */

OUTPUT(quadro_forgets) { memory_frames(in, FRAME_FORGETS, out, size); }
OUTPUT(quadro_past) { memory_frames(in, FRAME_PAST, out, size); }

static const Slip quadro_slips[] = {
    {quadro_forgets,
     {"O que o próximo pedido vai encontrar no mapa?", "What will the next request find in the map?"},
     {"A mesma página saiu mais de uma vez: dois donos escreveriam um por cima do outro. Acenda o bit antes de devolver.",
      "The same page came out more than once: two owners would write over each other. Light the bit before returning."}},
    {quadro_past,
     {"Quantas páginas existem?", "How many pages are there?"},
     {"O mapa anda de 8 em 8, mas total pode acabar no meio de um byte. Confira i < total e devolva -1 se não achou.",
      "The map goes by eights, but total may end in the middle of a byte. Check i < total and return -1 if none was found."}},
};

static void quadro_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "%d pages in %d bytes of map; three requests in a row."
                                       : "%d páginas em %d bytes de mapa; três pedidos seguidos.",
             (int)in->v[0], ((int)in->v[0] + 7) / 8);
}

/* --- kmalloc ------------------------------------------------------------------ */

OUTPUT(kmalloc_nothing) { memory_take_blocks(in, TAKE_NOTHING, out, size); }
OUTPUT(kmalloc_unrounded) { memory_take_blocks(in, TAKE_UNROUNDED, out, size); }
OUTPUT(kmalloc_whole) { memory_take_blocks(in, TAKE_WHOLE, out, size); }

static const Slip kmalloc_slips[] = {
    {kmalloc_nothing,
     {"Quando um bloco serve?", "When will a block do?"},
     {"Ninguém recebeu nada. Um bloco serve se c->livre e c->tamanho >= bytes. Marque-o como usado e devolva c + 1, logo depois do cabeçalho.",
      "Nobody got anything. A block will do if c->livre and c->tamanho >= bytes. Mark it as used and return c + 1, right after the header."}},
    {kmalloc_unrounded,
     {"Em que endereço cai o próximo cabeçalho?", "At which address does the next header land?"},
     {"Sem arredondar, o cabeçalho seguinte cai num endereço que não é múltiplo de 8. Use (bytes + 7) / 8 * 8 antes de procurar.",
      "Without rounding, the next header lands at an address that is not a multiple of 8. Use (bytes + 7) / 8 * 8 before looking."}},
    {kmalloc_whole,
     {"O que sobrou do bloco para o segundo pedido?", "What was left of the block for the second request?"},
     {"O primeiro levou tudo. Se sobram 16 bytes ou mais, ponha um cabeçalho livre depois do pedido e diminua o tamanho deste.",
      "The first one took it all. If 16 bytes or more are left, put a free header after the request and shrink the size of this one."}},
};

static void kmalloc_explain(const MissionInput *in, char *out, size_t size)
{
    int bytes = (int)in->v[1];
    snprintf(out, size, tell_english() ? "The 1st request, %d, takes 8 + %d bytes. L is free, U is in use."
                                       : "O 1º pedido, %d, ocupa 8 + %d bytes. L é livre, U é em uso.",
             bytes, (bytes + 7) / 8 * 8);
}

/* --- kfree -------------------------------------------------------------------- */

OUTPUT(kfree_alone) { memory_give_blocks(in, GIVE_ALONE, out, size); }
OUTPUT(kfree_forward) { memory_give_blocks(in, GIVE_FORWARD, out, size); }
OUTPUT(kfree_no_header) { memory_give_blocks(in, GIVE_NO_HEADER, out, size); }

static const Slip kfree_slips[] = {
    {kfree_alone,
     {"Dois blocos livres de 8 servem a um pedido de 16?", "Do two free blocks of 8 serve a request of 16?"},
     {"Separados, não. Vizinhos livres precisam virar um bloco só, ou o heap se quebra em pedaços que não servem a ninguém.",
      "Not apart. Free neighbors need to become a single block, or the heap breaks into pieces that serve no one."}},
    {kfree_forward,
     {"E se o vizinho livre vem antes de p?", "What if the free neighbor comes before p?"},
     {"Só o de depois foi juntado. Como não dá para andar para trás, percorra desde primeiro.",
      "Only the one after was joined. As there is no walking backwards, go through it from primeiro."}},
    {kfree_no_header,
     {"Quantos bytes ocupava o bloco que sumiu?", "How many bytes did the block that went away take?"},
     {"Ele tinha tamanho bytes e mais 8 de cabeçalho. Sem somar esses 8, o próximo passo cai no lugar errado.",
      "It had tamanho bytes plus 8 of header. Without adding those 8, the next step lands in the wrong place."}},
};

static void kfree_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "%d blocks, %d returns. L is free, U is in use." : "%d blocos, %d devoluções. L é livre, U é em uso.",
             (int)in->v[0], (int)in->v[1]);
}

const Teaching kmemory_teachings[KMEMORY_TEACHINGS] = {
    {"paginas",
     {"Ninguém dá memória ao kernel: é ele quem dá aos outros. Antes disso, precisa saber o que existe. A lista do Multiboot tem buracos, porque a BIOS e os aparelhos moram no meio da memória.",
      "Nobody gives memory to the kernel: it is the one that gives it to others. Before that, it needs to know what exists. The Multiboot list has holes, because the BIOS and the devices live in the middle of memory."},
     {"Arredondar o começo para cima e o fim para baixo só joga fora pedaços menores que uma página. Nenhuma página contada sai da região.",
      "Rounding the start up and the end down only throws away pieces smaller than a page. No page counted leaves the region."},
     {"Como PAGINA é potência de 2, inicio & ~(PAGINA - 1) arredonda para baixo sem dividir. É assim que se vê em kernels.",
      "As PAGINA is a power of 2, inicio & ~(PAGINA - 1) rounds down without dividing. That is how you see it in kernels."},
     SLIPS(paginas_slips), paginas_explain, false},
    {"quadro",
     {"Com 32 mil páginas, guardar um int para cada uma gastaria 128 KiB. Um bit basta: em uso ou não. São 4 KiB de mapa para 128 MiB de memória.",
      "With 32 thousand pages, keeping an int for each would take 128 KiB. One bit is enough: in use or not. That is 4 KiB of map for 128 MiB of memory."},
     {"O bit muda antes de a função voltar. Assim, nenhuma página tem dois donos, e o mapa sempre diz a verdade a quem pedir depois.",
      "The bit changes before the function returns. So no page has two owners, and the map always tells the truth to whoever asks next."},
     {"Pule bytes iguais a 0xFF inteiros: são 8 páginas em uso vistas de uma vez. Kernels fazem isso com palavras de 64 bits.",
      "Skip whole bytes equal to 0xFF: those are 8 pages in use seen at once. Kernels do it with 64-bit words."},
     SLIPS(quadro_slips), quadro_explain, true},
    {"kmalloc",
     {"malloc nunca foi mágica: é código que alguém escreveu sobre páginas pedidas ao sistema. Aqui o sistema é você. O kernel pega uma página com quadro e a entrega a kmalloc para repartir.",
      "malloc was never magic: it is code that someone wrote over pages asked from the system. Here the system is you. The kernel takes a page with quadro and hands it to kmalloc to share out."},
     {"Cabeçalhos e blocos cobrem de primeiro a fim sem buraco: de cada um se chega ao próximo. Cortar troca um bloco por dois que, com o novo cabeçalho, somam o mesmo.",
      "Headers and blocks cover primeiro to fim with no hole: from each one you reach the next. Cutting trades one block for two that, with the new header, add up to the same."},
     {"Em vez do primeiro que serve, procure o menor que serve. Sobra menos em cada corte, mas toda busca vai até o fim.",
      "Instead of the first that will do, look for the smallest that will do. Less is left at each cut, but every search goes to the end."},
     SLIPS(kmalloc_slips), kmalloc_explain, true},
    {"kfree",
     {"Um programa que esquece um free é salvo pelo sistema quando termina. O kernel não termina. Sem kfree, ele guarda linha após linha até não sobrar nada.",
      "A program that forgets a free is saved by the system when it ends. The kernel does not end. Without kfree, it keeps line after line until nothing is left."},
     {"Depois de cada kfree não há dois livres vizinhos, então o maior espaço livre é sempre um bloco só.",
      "After each kfree there are never two free neighbors, so the largest free space is always a single block."},
     {"Junte ao pedir, em vez de ao devolver: kfree só marca, e kmalloc une os livres enquanto procura. Digite kernel na mesa e veja os endereços se repetirem.",
      "Join when asking, instead of when returning: kfree only marks, and kmalloc merges free ones while it looks. Type kernel at the desk and see the addresses come back."},
     SLIPS(kfree_slips), kfree_explain, true},
};
