/* Slips and texts of act 11 on paging. */
#include <stdio.h>

#include "core/kernel_paging.h"
#include "core/teaching_parts.h"

/* --- mapeia ------------------------------------------------------------------- */

OUTPUT(mapeia_no_table) { kpaging_map(in, MAP_NO_TABLE, out, size); }
OUTPUT(mapeia_unmarked) { kpaging_map(in, MAP_UNMARKED, out, size); }
OUTPUT(mapeia_no_options) { kpaging_map(in, MAP_NO_OPTIONS, out, size); }

static const Slip mapeia_slips[] = {
    {mapeia_no_table,
     {"De onde vem a primeira tabela?", "Where does the first table come from?"},
     {"O diretório começa vazio, então desistir ali é não mapear nada. Peça uma a nova() e grave no item o que ela devolve, com ESCRITA e PRESENTE.",
      "The directory starts empty, so giving up there maps nothing. Ask nova() for one and write what it returns in the item, with ESCRITA and PRESENTE."}},
    {mapeia_unmarked,
     {"Como o processador sabe que o item vale?", "How does the processor know that the item counts?"},
     {"Sem PRESENTE, ele ignora o resto do item, por mais certo que o endereço esteja. Ponha PRESENTE também na página, não só na tabela.",
      "Without PRESENTE, it ignores the rest of the item, however right the address is. Put PRESENTE on the page too, not only on the table."}},
    {mapeia_no_options,
     {"Quem pode gravar nesta página?", "Who may write to this page?"},
     {"O endereço está certo, mas opcoes se perdeu, e todas ficaram só de leitura. Junte com | opcoes.",
      "The address is right, but opcoes was lost, and all of them became read-only. Join it with | opcoes."}},
};

static void mapeia_explain(const MissionInput *in, char *out, size_t size)
{
    unsigned address = (unsigned)in->v[1];
    snprintf(out, size, tell_english() ? "The first address, %X, uses item %u of the directory and item %u of its table."
                                       : "O primeiro endereço, %X, usa o item %u do diretório e o item %u da tabela dele.",
             address, address >> 22, address >> 12 & 1023);
}

/* --- traduz ------------------------------------------------------------------- */

OUTPUT(traduz_same) { kpaging_walk(in, WALK_SAME, out, size); }
OUTPUT(traduz_no_offset) { kpaging_walk(in, WALK_NO_OFFSET, out, size); }
OUTPUT(traduz_options) { kpaging_walk(in, WALK_OPTIONS, out, size); }
OUTPUT(traduz_trusts) { kpaging_walk(in, WALK_TRUSTS, out, size); }

static const Slip traduz_slips[] = {
    {traduz_same,
     {"Quem decide onde o endereço cai?", "Who decides where the address falls?"},
     {"Você devolveu o mesmo endereço, sem olhar as tabelas. Comece por diretorio[endereco >> 22].",
      "You returned the same address, without looking at the tables. Start at diretorio[endereco >> 22]."}},
    {traduz_no_offset,
     {"Em que byte da página?", "Which byte of the page?"},
     {"Você chegou à página certa e parou no começo dela. Some endereco & 0xFFF, o lugar lá dentro.",
      "You got to the right page and stopped at its start. Add endereco & 0xFFF, the place inside it."}},
    {traduz_options,
     {"O que são os 12 bits de baixo do item?", "What are the low 12 bits of the item?"},
     {"São PRESENTE, ESCRITA e outras opções, e entraram na conta como endereço. Apague-os com & 0xFFFFF000.",
      "They are PRESENTE, ESCRITA and other options, and went in as if they were address. Clear them with & 0xFFFFF000."}},
    {traduz_trusts,
     {"O item da tabela vale?", "Does the table item count?"},
     {"Você só conferiu o diretório. O item da tabela também precisa estar PRESENTE, senão o que há nele não vale.",
      "You only checked the directory. The table item must be PRESENTE too, or what is in it does not count."}},
};

static void traduz_explain(const MissionInput *in, char *out, size_t size)
{
    unsigned address = (unsigned)in->v[0];
    snprintf(out, size, tell_english() ? "%X splits into directory %u, table %u and byte %u of the page."
                                       : "%X se parte em diretório %u, tabela %u e byte %u da página.",
             address, address >> 22, address >> 12 & 1023, address & 0xFFF);
}

/* --- falta -------------------------------------------------------------------- */

OUTPUT(falta_never) { kpaging_fault(in, FAULT_NEVER, out, size); }
OUTPUT(falta_anywhere) { kpaging_fault(in, FAULT_ANYWHERE, out, size); }
OUTPUT(falta_protected) { kpaging_fault(in, FAULT_PROTECTED, out, size); }
OUTPUT(falta_no_page) { kpaging_fault(in, FAULT_NO_PAGE, out, size); }

static const Slip falta_slips[] = {
    {falta_never,
     {"Toda falta de página é um erro?", "Is every page fault a mistake?"},
     {"No heap, não: é só a primeira vez que alguém toca ali. Dê uma página ao endereço e devolva true.",
      "Not in the heap: it is only the first time someone touches it. Give the address a page and return true."}},
    {falta_anywhere,
     {"E se alguém tocar no endereço 0?", "What if someone touches address 0?"},
     {"Você deu uma página a um endereço fora do heap, e um ponteiro errado passou por certo. Confira HEAP_INICIO <= endereco e endereco < HEAP_FIM.",
      "You gave a page to an address outside the heap, and a wrong pointer passed for right. Check HEAP_INICIO <= endereco and endereco < HEAP_FIM."}},
    {falta_protected,
     {"A página já existia?", "Was the page already there?"},
     {"Com PRESENTE aceso em erro, ela existe e o acesso é que era proibido. Uma página nova apagaria o que estava lá. Devolva false.",
      "With PRESENTE lit in erro, it exists and the access was what was forbidden. A new page would wipe what was there. Return false."}},
    {falta_no_page,
     {"O que nova() devolve quando acaba a memória?", "What does nova() return when memory runs out?"},
     {"0, e você mapeou o endereço 0 como se fosse uma página livre. Se veio 0, devolva false.",
      "0, and you mapped address 0 as if it were a free page. If 0 came, return false."}},
};

static void falta_explain(const MissionInput *in, char *out, size_t size)
{
    unsigned address = (unsigned)in->v[0];
    bool heap = address >= 0xC0000000u && address < 0xC0100000u;
    bool there = ((unsigned)in->v[1] & MAP_PRESENT) != 0;
    snprintf(out, size, tell_english() ? "%X is %s the heap, and the page %s. %s"
                                       : "%X fica %s do heap, e a página %s. %s",
             address, tell_english() ? (heap ? "inside" : "outside") : (heap ? "dentro" : "fora"),
             tell_english() ? (there ? "exists" : "does not exist") : (there ? "existe" : "não existe"),
             tell_english() ? (in->v[2] > 0 ? "There are free pages." : "There are no free pages.")
                            : (in->v[2] > 0 ? "Há páginas livres." : "Não há páginas livres."));
}

const Teaching kpaging_teachings[KPAGING_TEACHINGS] = {
    {"mapeia",
     {"Com a paginação ligada, o endereço que o programa usa não é mais o da memória: o processador o troca, a cada acesso, pelo que estiver nas tabelas. Uma tabela só, para 4 GiB, ocuparia 4 MiB. Em dois níveis, só existem as tabelas dos pedaços em uso.",
      "With paging on, the address a program uses is no longer the one of the memory: the processor trades it, at each access, for what is in the tables. A single table, for 4 GiB, would take 4 MiB. With two levels, only the tables of the stretches in use exist."},
     {"O endereço já é o caminho: 10 bits, 10 bits e 12 bits. Como toda página começa num múltiplo de 4096, os 12 bits de baixo do item sobram, e é ali que ficam as opções.",
      "The address is already the way: 10 bits, 10 bits and 12 bits. As every page starts at a multiple of 4096, the low 12 bits of the item are left over, and that is where the options live."},
     {"Desfaça: uma desmapeia que apague PRESENTE e, se a tabela ficou vazia, devolva a página dela. No kernel, seria preciso avisar o processador, que guarda traduções recentes.",
      "Undo it: an unmap that clears PRESENTE and, if the table became empty, gives its page back. In the kernel, you would have to tell the processor, which keeps recent translations."},
     SLIPS(mapeia_slips), mapeia_explain, true},
    {"traduz",
     {"O processador faz este caminho sozinho, em cada leitura e gravação, e guarda os últimos resultados num cache, a TLB. Aqui você o refaz em C, para poder perguntar aonde um endereço leva.",
      "The processor walks this way by itself, at each read and write, and keeps the last results in a cache, the TLB. Here you redo it in C, to be able to ask where an address leads."},
     {"Duas conferências e uma soma. Se uma das duas falha, não há endereço físico nenhum: na máquina, esse é o momento da falta de página.",
      "Two checks and a sum. If one of the two fails, there is no physical address at all: in the machine, that is the moment of the page fault."},
     {"No QEMU, digite fisico c0000008 e fisico b8000. Um muda, o outro não. Por quê?",
      "In QEMU, type physical c0000008 and physical b8000. One changes, the other does not. Why?"},
     SLIPS(traduz_slips), traduz_explain, true},
    {"falta",
     {"Uma falta de página nem sempre é um defeito. O kernel pode prometer 1 MiB de endereços sem gastar nada, e só entregar cada página quando alguém a toca. É assim que o malloc do seu computador promete mais do que gasta.",
      "A page fault is not always a flaw. The kernel may promise 1 MiB of addresses and spend nothing, and only hand each page over when someone touches it. That is how your computer's malloc promises more than it spends."},
     {"true faz o processador repetir a instrução que falhou, e agora ela funciona: quem gravou nem percebe. Fora do heap, false vira pânico, com o endereço na tela.",
      "true makes the processor repeat the instruction that failed, and now it works: whoever wrote does not even notice. Outside the heap, false becomes a panic, with the address on the screen."},
     {"Digite enche no kernel e veja as páginas em uso crescerem. Depois, nulo: o endereço 0 agora tem dono, o pânico.",
      "Type fill in the kernel and see the pages in use grow. Then, null: address 0 now has an owner, the panic."},
     SLIPS(falta_slips), falta_explain, true},
};
