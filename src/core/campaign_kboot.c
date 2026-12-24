/* Act 11, on the boot from the disk: asking the disk for sectors and putting
 * a program in memory, for the RatKernel. Like the rest of the act, what
 * passes here is compiled for QEMU as it is (see src/kernel). */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/kernel_boot.h"

/* --- pedido ------------------------------------------------------------------- */

static const VmFile pedido_files[] = {
    {"disco.h", "#pragma once\n"
                "#include <stdint.h>\n"
                "typedef struct {\n"
                "    uint8_t quantos;\n"
                "    uint8_t baixo;\n"
                "    uint8_t meio;\n"
                "    uint8_t alto;\n"
                "    uint8_t unidade;\n"
                "    uint8_t ordem;\n"
                "} Pedido;\n"
                "enum { MODO_LBA = 0xE0, LER = 0x20 };\n"
                "void pedido(Pedido *p, uint32_t setor, int quantos);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"disco.h\"\n"
                "int main(void) {\n"
                "    Pedido p = {0, 0, 0, 0, 0, 0};\n"
                "    uint32_t setor = (uint32_t)ler();\n"
                "    pedido(&p, setor, ler());\n"
                "    printf(\"%u setores\\n\", p.quantos);\n"
                "    printf(\"%02X %02X %02X\\n\", p.baixo, p.meio, p.alto);\n"
                "    printf(\"unidade %02X, ordem %02X\\n\", p.unidade, p.ordem);\n"
                "    return 0;\n"
                "}\n"},
};

static void pedido_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {0, 1}}, {2, {258, 1}}, {2, {0x123456, 8}}, {2, {0xABCDEF1, 128}}, {2, {7, 256}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 0xFFFFFFF));
        case_add(in, case_pick(rng, 1, 255));
    }
}

static void pedido_expect(const MissionInput *in, char *out, size_t size)
{
    kboot_ask(in, ASK_RIGHT, out, size);
}

/* --- carrega ------------------------------------------------------------------ */

static const VmFile carrega_files[] = {
    {"disco.h", "#pragma once\n"
                "#include <stdint.h>\n"
                "typedef struct {\n"
                "    uint32_t tipo;\n"
                "    uint32_t inicio;\n"
                "    uint32_t endereco;\n"
                "    uint32_t fisico;\n"
                "    uint32_t no_arquivo;\n"
                "    uint32_t na_memoria;\n"
                "    uint32_t opcoes;\n"
                "    uint32_t alinhamento;\n"
                "} Segmento;\n"
                "enum { CARREGAR = 1 };\n"
                "int carrega(const char *arquivo, const Segmento *segmentos,\n"
                "            int n, char *memoria);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"disco.h\"\n"
                "int main(void) {\n"
                "    char arquivo[64];\n"
                "    char memoria[40];\n"
                "    Segmento s[4];\n"
                "    int soma = 0;\n"
                "    int n = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        s[i].tipo = ler();\n"
                "        s[i].inicio = ler();\n"
                "        s[i].endereco = ler();\n"
                "        s[i].fisico = s[i].endereco;\n"
                "        s[i].no_arquivo = ler();\n"
                "        s[i].na_memoria = ler();\n"
                "        s[i].opcoes = 0;\n"
                "        s[i].alinhamento = 4;\n"
                "    }\n"
                "    for (int i = 0; i < 64; i++) { arquivo[i] = 'A' + i % 26; }\n"
                "    for (int i = 0; i < 40; i++) { memoria[i] = '.'; }\n"
                "    int prontos = carrega(arquivo, s, n, memoria);\n"
                "    for (int i = 0; i < 40; i++) {\n"
                "        soma += memoria[i];\n"
                "        putchar(memoria[i] == 0 ? '0' : memoria[i]);\n"
                "    }\n"
                "    printf(\"\\nSoma: %d\\nPedacos: %d\\n\", soma, prontos);\n"
                "    return 0;\n"
                "}\n"},
};

static void carrega_segment(MissionInput *in, int type, int from, int to, int in_file, int in_memory)
{
    case_add(in, type);
    case_add(in, from);
    case_add(in, to);
    case_add(in, in_file);
    case_add(in, in_memory);
}

static void carrega_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {1, 1, 4, 0, 6, 6}}, {6, {1, 1, 4, 10, 3, 8}}, {6, {1, 1, 0, 5, 0, 4}}, {6, {1, 2, 4, 0, 6, 6}}, {1, {0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 2, 4);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        /* ten bytes of memory for each, so that the order does not matter */
        int in_memory = case_pick(rng, 1, 7);
        int type = case_pick(rng, 0, 3) == 0 ? case_pick(rng, 2, 4) : 1;
        carrega_segment(in, type, case_pick(rng, 0, 50), k * 10 + case_pick(rng, 0, 3), case_pick(rng, 0, in_memory), in_memory);
    }
}

static void carrega_expect(const MissionInput *in, char *out, size_t size)
{
    kboot_load(in, LOAD_RIGHT, out, size);
}

const Mission kboot_missions[KBOOT_MISSIONS] = {
    {
        .id = "pedido", .act = 11, .concept = CONCEPT_BITS,
        .title = {"Um pedido ao disco", "A request to the disk"},
        .brief = {"Peça 21. O disco ouve um byte por vez. Preencha *p: quantos; baixo, meio e alto, os três primeiros bytes de "
                  "setor, a começar pelo de baixo; unidade, MODO_LBA com os 4 bits que sobraram; e ordem, LER.",
                  "Part 21. The disk hears one byte at a time. Fill in *p: quantos; baixo, meio and alto, the first three bytes "
                  "of setor, starting at the lowest; unidade, MODO_LBA with the 4 bits left over; and ordem, LER."},
        .hint = {"Cada byte é setor >> 8 * k & 0xFF, com k de 0 a 2. Os 4 de cima são setor >> 24 & 0x0F, juntados a MODO_LBA "
                 "com |.",
                 "Each byte is setor >> 8 * k & 0xFF, with k from 0 to 2. The top 4 are setor >> 24 & 0x0F, joined to "
                 "MODO_LBA with |."},
        .starter = "#include \"disco.h\"\n"
                   "\n"
                   "void pedido(Pedido *p, uint32_t setor,\n"
                   "            int quantos) {\n"
                   "    p->quantos = quantos;\n"
                   "    p->baixo = setor & 0xFF;\n"
                   "    // E os outros 20 bits de setor?\n"
                   "    p->unidade = MODO_LBA;\n"
                   "    p->ordem = LER;\n"
                   "}\n",
        .starter_en = "#include \"disco.h\"\n"
                      "\n"
                      "void pedido(Pedido *p, uint32_t sector,\n"
                      "            int count) {\n"
                      "    p->quantos = count;\n"
                      "    p->baixo = sector & 0xFF;\n"
                      "    // What about the other 20 bits of sector?\n"
                      "    p->unidade = MODO_LBA;\n"
                      "    p->ordem = LER;\n"
                      "}\n",
        FILES(pedido_files),
        .make = pedido_make, .expect = pedido_expect, .need = NEED_FREESTANDING, .par = 60,
    },
    {
        .id = "carrega", .act = 11, .concept = CONCEPT_POINTERS,
        .title = {"Do arquivo à memória", "From file to memory"},
        .brief = {"Peça 22. Um programa ELF vem em segmentos. Para cada um de tipo CARREGAR, copie no_arquivo bytes de arquivo + "
                  "inicio para memoria + endereco e ponha zeros no resto, até na_memoria. Os outros tipos, pule. Devolva quantos "
                  "carregou.",
                  "Part 22. An ELF program comes in segments. For each one of tipo CARREGAR, copy no_arquivo bytes from arquivo + "
                  "inicio to memoria + endereco and put zeros in the rest, up to na_memoria. Skip the other types. Return how "
                  "many you loaded."},
        .hint = {"Um laço de k até na_memoria resolve os dois: se k < no_arquivo, o byte vem do arquivo; senão, é 0.",
                 "One loop of k up to na_memoria does both: if k < no_arquivo, the byte comes from the file; if not, it is 0."},
        .starter = "#include \"disco.h\"\n"
                   "\n"
                   "int carrega(const char *arquivo,\n"
                   "            const Segmento *segmentos, int n,\n"
                   "            char *memoria) {\n"
                   "    // Cada segmento diz de onde e para onde.\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include \"disco.h\"\n"
                      "\n"
                      "int carrega(const char *file,\n"
                      "            const Segmento *segments, int n,\n"
                      "            char *memory) {\n"
                      "    // Each segment says from where and to where.\n"
                      "    return 0;\n"
                      "}\n",
        FILES(carrega_files),
        .make = carrega_make, .expect = carrega_expect, .need = NEED_FREESTANDING, .par = 600,
    },
};
