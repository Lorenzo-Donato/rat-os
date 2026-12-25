/* Slips and texts of act 11 on the boot from the disk. */
#include <stdio.h>

#include "core/kernel_boot.h"
#include "core/teaching_parts.h"

/* --- pedido ------------------------------------------------------------------- */

OUTPUT(pedido_low) { kboot_ask(in, ASK_LOW, out, size); }
OUTPUT(pedido_no_mode) { kboot_ask(in, ASK_NO_MODE, out, size); }
OUTPUT(pedido_backwards) { kboot_ask(in, ASK_BACKWARDS, out, size); }
OUTPUT(pedido_no_top) { kboot_ask(in, ASK_NO_TOP, out, size); }

static const Slip pedido_slips[] = {
    {pedido_low,
     {"Que setor o disco entendeu?", "Which sector did the disk understand?"},
     {"Só os 8 bits de baixo foram, então o setor 258 virou o 2. Mande também setor >> 8, setor >> 16 e os 4 de cima.",
      "Only the low 8 bits went, so sector 258 became 2. Send setor >> 8, setor >> 16 and the top 4 too."}},
    {pedido_no_mode,
     {"Como o disco sabe que isto é um número de setor?", "How does the disk know this is a sector number?"},
     {"Sem MODO_LBA, ele lê os mesmos bytes como cilindro, cabeça e setor, à moda antiga. Junte MODO_LBA à unidade.",
      "Without MODO_LBA, it reads the same bytes as cylinder, head and sector, the old way. Join MODO_LBA to unidade."}},
    {pedido_backwards,
     {"Qual byte vai em baixo?", "Which byte goes in baixo?"},
     {"Baixo e alto trocaram de lugar. Baixo é setor & 0xFF; alto é setor >> 16 & 0xFF.",
      "Baixo and alto traded places. Baixo is setor & 0xFF; alto is setor >> 16 & 0xFF."}},
    {pedido_no_top,
     {"Quantos bits tem o número do setor?", "How many bits does the sector number have?"},
     {"São 28, e três bytes levam 24. Os 4 que faltam, setor >> 24 & 0x0F, viajam na unidade.",
      "28, and three bytes carry 24. The 4 that are missing, setor >> 24 & 0x0F, travel in unidade."}},
};

static void pedido_explain(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, tell_english() ? "Sector %d is %07X in hexadecimal: 1 digit for unidade and 2 for each byte."
                                       : "O setor %d é %07X em hexadecimal: 1 algarismo para a unidade e 2 para cada byte.",
             (int)in->v[0], (unsigned)in->v[0]);
}

/* --- carrega ------------------------------------------------------------------ */

OUTPUT(carrega_nothing) { kboot_load(in, LOAD_NOTHING, out, size); }
OUTPUT(carrega_dirty) { kboot_load(in, LOAD_DIRTY, out, size); }
OUTPUT(carrega_all_file) { kboot_load(in, LOAD_ALL_FILE, out, size); }
OUTPUT(carrega_any) { kboot_load(in, LOAD_ANY, out, size); }
OUTPUT(carrega_start) { kboot_load(in, LOAD_START, out, size); }

static const Slip carrega_slips[] = {
    {carrega_nothing,
     {"Quem põe o programa na memória?", "Who puts the program in memory?"},
     {"Nada foi copiado. Percorra os segmentos e, em cada um de tipo CARREGAR, copie de arquivo + inicio para memoria + endereco.",
      "Nothing was copied. Go through the segments and, in each one of tipo CARREGAR, copy from arquivo + inicio to memoria + endereco."}},
    {carrega_dirty,
     {"Quanto vale uma global que ninguém iniciou?", "What is a global that no one initialized worth?"},
     {"C promete 0, e quem cumpre é você: o que passa de no_arquivo, até na_memoria, precisa virar zero. Ficou o que já estava lá.",
      "C promises 0, and you are the one who keeps the promise: what is past no_arquivo, up to na_memoria, must become zero. What was there stayed."}},
    {carrega_all_file,
     {"Quantos bytes do arquivo são deste segmento?", "How many bytes of the file belong to this segment?"},
     {"Só no_arquivo. Você copiou na_memoria, e os últimos já eram do segmento seguinte. Depois de no_arquivo, grave zeros.",
      "Only no_arquivo. You copied na_memoria, and the last ones already belonged to the next segment. After no_arquivo, write zeros."}},
    {carrega_any,
     {"Todo segmento vai para a memória?", "Does every segment go to memory?"},
     {"Não: alguns são só recados para outras ferramentas. Pule os que não têm tipo CARREGAR.",
      "No: some are only notes for other tools. Skip those whose tipo is not CARREGAR."}},
    {carrega_start,
     {"Onde este segmento começa no arquivo?", "Where does this segment start in the file?"},
     {"Você copiou do começo do arquivo, onde fica o cabeçalho. Comece em arquivo + inicio.",
      "You copied from the start of the file, where the header is. Start at arquivo + inicio."}},
};

static void carrega_explain(const MissionInput *in, char *out, size_t size)
{
    int load = 0, zeros = 0;
    for (int i = 0; i < (int)in->v[0]; i++) {
        const int32_t *s = &in->v[1 + i * SEGMENT_VALUES];
        load += s[0] == 1;
        zeros += s[0] == 1 ? (int)(s[4] - s[3]) : 0;
    }
    snprintf(out, size, tell_english() ? "%d segments, %d to load, and %d bytes that become zero."
                                       : "%d segmentos, %d para carregar, e %d bytes que viram zero.",
             (int)in->v[0], load, zeros);
}

const Teaching kboot_teachings[KBOOT_TEACHINGS] = {
    {"pedido",
     {"Até aqui o QEMU punha o kernel na memória por você. Num computador, ele está num disco, e o disco só entende bytes escritos em portas: quantos setores, qual o primeiro e a ordem de ler.",
      "So far QEMU put the kernel in memory for you. In a computer, it is on a disk, and the disk only understands bytes written to ports: how many sectors, which is the first, and the order to read."},
     {"28 bits partidos em 8, 8, 8 e 4, como entrada partiu um endereço em dois. São os aparelhos que escolhem o formato; o C só obedece.",
      "28 bits split in 8, 8, 8 and 4, as entrada split an address in two. It is the devices that choose the format; C only obeys."},
     {"No kernel, digite disco 0 e veja o setor de boot. Os dois últimos bytes, 55 AA, são o que faz a BIOS aceitá-lo.",
      "In the kernel, type disk 0 and see the boot sector. The last two bytes, 55 AA, are what makes the BIOS accept it."},
     SLIPS(pedido_slips), pedido_explain, true},
    {"carrega",
     {"Um executável não é uma fotografia da memória. É uma lista de pedaços, cada um com o seu lugar, e alguém precisa pô-los lá antes da primeira instrução. O sistema do seu computador faz isto a cada programa que abre.",
      "An executable is not a photograph of memory. It is a list of stretches, each with its place, and someone has to put them there before the first instruction. Your computer's system does this for every program it opens."},
     {"As globais que valem 0 não ocupam o arquivo: só o tamanho delas está lá, em na_memoria. Por isso há dois tamanhos, e os zeros são trabalho seu.",
      "Globals worth 0 take no room in the file: only their size is there, in na_memoria. That is why there are two sizes, and the zeros are your job."},
     {"Digite kernel e inicie o seu. Agora ninguém o ajuda: a BIOS lê um setor, e o resto é código seu. Carregado por: RatLoader.",
      "Type kernel and start yours. Now no one helps it: the BIOS reads one sector, and the rest is your code. Loaded by: RatLoader."},
     SLIPS(carrega_slips), carrega_explain, true},
};
