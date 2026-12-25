/* Act 11, on paging: the tables the processor reads at each address of the
 * RatKernel. Like the rest of the act, what passes here is compiled for
 * QEMU as it is (see src/kernel). */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/kernel_paging.h"

/* An address of the heap of the kernel, which does not fit in an int. */
#define HIGH(offset) (int32_t)(-0x40000000 + (offset))

/* --- mapeia ------------------------------------------------------------------- */

static const VmFile mapeia_files[] = {
    {"paginacao.h", "#pragma once\n"
                    "#include <stdbool.h>\n"
                    "#include <stdint.h>\n"
                    "enum { ITENS = 1024, PRESENTE = 1, ESCRITA = 2 };\n"
                    "uint32_t nova(void);\n"
                    "uint32_t *abre(uint32_t item);\n"
                    "bool mapeia(uint32_t *diretorio, uint32_t endereco,\n"
                    "            uint32_t fisico, int opcoes);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"paginacao.h\"\n"
                "uint32_t *memoria;\n"
                "int tabelas = 0;\n"
                "uint32_t *abre(uint32_t item) { return memoria + ((item >> 12) - 1) * ITENS; }\n"
                "uint32_t nova(void) { return tabelas == 2 ? 0 : (++tabelas + 1) * 0x1000; }\n"
                "int main(void) {\n"
                "    uint32_t enderecos[8];\n"
                "    int n = ler();\n"
                "    memoria = calloc(3 * ITENS, sizeof(uint32_t));\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        enderecos[i] = (uint32_t)ler();\n"
                "        uint32_t fisico = (uint32_t)ler();\n"
                "        int opcoes = ler();\n"
                "        printf(\"%d\", mapeia(memoria, enderecos[i], fisico, opcoes));\n"
                "    }\n"
                "    printf(\"\\nTabelas: %d\\n\", tabelas);\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        uint32_t d = enderecos[i] >> 22;\n"
                "        uint32_t t = enderecos[i] >> 12 & 1023;\n"
                "        uint32_t item = memoria[d];\n"
                "        if ((item & PRESENTE) != 0) { item = abre(item)[t]; }\n"
                "        printf(\"%u, %u: %X\\n\", d, t, item);\n"
                "    }\n"
                "    free(memoria);\n"
                "    return 0;\n"
                "}\n"},
};

static void mapeia_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {1, 0x1000, 0x1000, 2}},
        {7, {2, 0x1000, 0x1000, 2, 0x2000, 0x9000, 0}},
        {7, {2, 0xB8000, 0xB8000, 2, HIGH(0), 0x10D000, 2}},
        {4, {1, HIGH(0xFF000), 0x5000, 0}},
        {7, {2, 0x3000, 0x7000, 2, 0x3000, 0x8000, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    static const int32_t tops[3] = {0, HIGH(0), 0x400000};
    int n = case_pick(rng, 2, 7);
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, tops[case_pick(rng, 0, 2)] + case_pick(rng, 0, 1023) * 4096);
        case_add(in, case_pick(rng, 1, 4000) * 4096);
        case_add(in, case_pick(rng, 0, 1) * MAP_WRITE);
    }
}

static void mapeia_expect(const MissionInput *in, char *out, size_t size)
{
    kpaging_map(in, MAP_RIGHT, out, size);
}

/* --- traduz ------------------------------------------------------------------- */

static const VmFile traduz_files[] = {
    {"paginacao.h", "#pragma once\n"
                    "#include <stdbool.h>\n"
                    "#include <stdint.h>\n"
                    "enum { ITENS = 1024, PRESENTE = 1, ESCRITA = 2 };\n"
                    "#define SEM_PAGINA 0xFFFFFFFFu\n"
                    "uint32_t *abre(uint32_t item);\n"
                    "uint32_t traduz(uint32_t *diretorio, uint32_t endereco);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include <stdlib.h>\n"
                "#include \"paginacao.h\"\n"
                "uint32_t *memoria;\n"
                "int tabelas = 0;\n"
                "uint32_t *abre(uint32_t item) { return memoria + ((item >> 12) - 1) * ITENS; }\n"
                "uint32_t nova(void) { return tabelas == 2 ? 0 : (++tabelas + 1) * 0x1000; }\n"
                "int main(void) {\n"
                "    uint32_t endereco = (uint32_t)ler();\n"
                "    int n = ler();\n"
                "    memoria = calloc(3 * ITENS, sizeof(uint32_t));\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        uint32_t pagina = (uint32_t)ler();\n"
                "        uint32_t *item = &memoria[pagina >> 22];\n"
                "        if (*item == 0) { *item = nova() | ESCRITA | PRESENTE; }\n"
                "        abre(*item)[pagina >> 12 & 1023] = (uint32_t)ler();\n"
                "    }\n"
                "    uint32_t fisico = traduz(memoria, endereco);\n"
                "    if (fisico == SEM_PAGINA) { printf(\"Sem pagina\\n\"); }\n"
                "    else { printf(\"Fisico: %X (%u)\\n\", fisico, fisico); }\n"
                "    free(memoria);\n"
                "    return 0;\n"
                "}\n"},
};

static void traduz_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {4, {0x1234, 1, 0x1000, 0x9003}},
        {4, {HIGH(8), 1, HIGH(0), 0x10D003}},
        {4, {0x2000, 1, 0x1000, 0x1003}},            /* the table is there, the page is not */
        {4, {HIGH(0), 1, 0x1000, 0x1003}},           /* not even the table */
        {4, {0x1010, 1, 0x1000, 0x9002}},            /* an address, but not PRESENTE */
        {6, {HIGH(0x1FFF), 2, 0x1000, 0x1001, HIGH(0x1000), 0x7001}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 1, 6);
    int asked = case_pick(rng, 0, n - 1);
    int32_t pages[6] = {0};
    for (int k = 0; k < n; k++) {
        /* k + 1 in the low bits: no page twice */
        pages[k] = (case_pick(rng, 0, 1) == 0 ? 0 : HIGH(0)) + (case_pick(rng, 0, 100) * 8 + k + 1) * 4096;
    }
    case_add(in, pages[asked] + case_pick(rng, 0, 4095));
    case_add(in, n);
    for (int k = 0; k < n; k++) {
        case_add(in, pages[k]);
        case_add(in, case_pick(rng, 1, 4000) * 4096 + (case_pick(rng, 0, 4) > 0 ? MAP_PRESENT : 0) + case_pick(rng, 0, 1) * MAP_WRITE);
    }
}

static void traduz_expect(const MissionInput *in, char *out, size_t size)
{
    kpaging_walk(in, WALK_RIGHT, out, size);
}

/* --- falta -------------------------------------------------------------------- */

static const VmFile falta_files[] = {
    {"paginacao.h", "#pragma once\n"
                    "#include <stdbool.h>\n"
                    "#include <stdint.h>\n"
                    "enum { ITENS = 1024, PRESENTE = 1, ESCRITA = 2 };\n"
                    "#define HEAP_INICIO 0xC0000000u\n"
                    "#define HEAP_FIM 0xC0100000u\n"
                    "uint32_t nova(void);\n"
                    "bool mapeia(uint32_t *diretorio, uint32_t endereco,\n"
                    "            uint32_t fisico, int opcoes);\n"
                    "bool falta(uint32_t *diretorio, uint32_t endereco,\n"
                    "           int erro);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"paginacao.h\"\n"
                "int livres;\n"
                "int pedidos = 0;\n"
                "uint32_t nova(void) { pedidos++; return livres > 0 ? 0x5000 : 0; }\n"
                "bool mapeia(uint32_t *diretorio, uint32_t endereco, uint32_t fisico, int opcoes) {\n"
                "    printf(\"mapeia: pagina %u em %X, opcoes %d\\n\", endereco >> 12, fisico, opcoes);\n"
                "    return true;\n"
                "}\n"
                "int main(void) {\n"
                "    uint32_t diretorio[1] = {0};\n"
                "    uint32_t endereco = (uint32_t)ler();\n"
                "    int erro = ler();\n"
                "    livres = ler();\n"
                "    int resolveu = falta(diretorio, endereco, erro);\n"
                "    printf(\"Pedidos: %d\\nDevolveu: %d\\n\", pedidos, resolveu);\n"
                "    return 0;\n"
                "}\n"},
};

static void falta_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {3, {HIGH(8), 2, 1}},      {3, {HIGH(0xFFFFF), 0, 1}}, {3, {0, 0, 1}},       {3, {HIGH(0x100000), 2, 1}},
        {3, {HIGH(0x2000), 3, 1}}, {3, {HIGH(0x5123), 2, 0}},  {3, {HIGH(-1), 0, 1}}, {3, {HIGH(0), 0, 1}},
    };
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 0, 3) == 0 ? case_pick(rng, 0, 0x7FFFFFF) : HIGH(case_pick(rng, 0, 0x120000)));
        case_add(in, case_pick(rng, 0, 3));
        case_add(in, case_pick(rng, 0, 4) > 0);
    }
}

static void falta_expect(const MissionInput *in, char *out, size_t size)
{
    kpaging_fault(in, FAULT_RIGHT, out, size);
}

const Mission kpaging_missions[KPAGING_MISSIONS] = {
    {
        .id = "mapeia", .act = 11, .concept = CONCEPT_BITS,
        .title = {"Um endereço de mentira", "A made-up address"},
        .brief = {"Peça 18. Faça endereco levar a fisico. Os 10 bits de cima escolhem o item do diretório; os 10 seguintes, o da "
                  "tabela. Se o item do diretório não está PRESENTE, peça uma tabela a nova() e o ligue, com ESCRITA e PRESENTE. "
                  "abre(item) dá a tabela. Grave nela fisico | opcoes | PRESENTE. Sem tabela, devolva false.",
                  "Part 18. Make endereco lead to fisico. The top 10 bits choose the item of the directory; the next 10, the "
                  "one of the table. If the directory item is not PRESENTE, ask nova() for a table and connect it, with "
                  "ESCRITA and PRESENTE. abre(item) gives the table. Write fisico | opcoes | PRESENTE there. With no table, "
                  "return false."},
        .hint = {"Os índices são endereco >> 22 e endereco >> 12 & 1023. nova() devolve 0 quando acabou a memória. Só a tabela "
                 "que falta é pedida: duas páginas vizinhas usam a mesma.",
                 "The indexes are endereco >> 22 and endereco >> 12 & 1023. nova() returns 0 when memory ran out. Only a "
                 "missing table is asked for: two pages side by side use the same one."},
        .starter = "#include \"paginacao.h\"\n"
                   "\n"
                   "bool mapeia(uint32_t *diretorio, uint32_t endereco,\n"
                   "            uint32_t fisico, int opcoes) {\n"
                   "    uint32_t *item = &diretorio[endereco >> 22];\n"
                   "    if ((*item & PRESENTE) == 0) {\n"
                   "        // Falta a tabela. Quem dá uma?\n"
                   "        return false;\n"
                   "    }\n"
                   "    uint32_t *tabela = abre(*item);\n"
                   "    tabela[endereco >> 12 & 1023]\n"
                   "        = fisico | opcoes | PRESENTE;\n"
                   "    return true;\n"
                   "}\n",
        .starter_en = "#include \"paginacao.h\"\n"
                      "\n"
                      "bool mapeia(uint32_t *directory, uint32_t address,\n"
                      "            uint32_t physical, int options) {\n"
                      "    uint32_t *item = &directory[address >> 22];\n"
                      "    if ((*item & PRESENTE) == 0) {\n"
                      "        // The table is missing. Who gives one?\n"
                      "        return false;\n"
                      "    }\n"
                      "    uint32_t *table = abre(*item);\n"
                      "    table[address >> 12 & 1023]\n"
                      "        = physical | options | PRESENTE;\n"
                      "    return true;\n"
                      "}\n",
        FILES(mapeia_files),
        .make = mapeia_make, .expect = mapeia_expect, .need = NEED_FREESTANDING, .par = 300,
    },
    {
        .id = "traduz", .act = 11, .concept = CONCEPT_POINTERS,
        .title = {"O caminho do processador", "The processor's way"},
        .brief = {"Peça 19. Refaça o que o processador faz a cada acesso: siga o diretório e a tabela, e junte o endereço da página "
                  "aos 12 bits de baixo de endereco. Os 12 bits de baixo do item são opções, não endereço. Se um dos dois itens "
                  "não está PRESENTE, devolva SEM_PAGINA.",
                  "Part 19. Redo what the processor does at each access: follow the directory and the table, and join the "
                  "address of the page to the low 12 bits of endereco. The low 12 bits of the item are options, not address. "
                  "If one of the two items is not PRESENTE, return SEM_PAGINA."},
        .hint = {"Confira o item do diretório antes de abre(item). Da tabela, fique com item & 0xFFFFF000 e some endereco & "
                 "0xFFF.",
                 "Check the directory item before abre(item). From the table, keep item & 0xFFFFF000 and add endereco & 0xFFF."},
        .starter = "#include \"paginacao.h\"\n"
                   "\n"
                   "uint32_t traduz(uint32_t *diretorio,\n"
                   "                uint32_t endereco) {\n"
                   "    // Sem paginação, os dois são iguais.\n"
                   "    return endereco;\n"
                   "}\n",
        .starter_en = "#include \"paginacao.h\"\n"
                      "\n"
                      "uint32_t traduz(uint32_t *directory,\n"
                      "                uint32_t address) {\n"
                      "    // With no paging, both are the same.\n"
                      "    return address;\n"
                      "}\n",
        FILES(traduz_files),
        .make = traduz_make, .expect = traduz_expect, .need = NEED_FREESTANDING, .par = 200,
    },
    {
        .id = "falta", .act = 11, .concept = CONCEPT_HEAP,
        .title = {"Falta uma página", "A page is missing"},
        .brief = {"Peça 20. O processador tocou em endereco e não conseguiu. Se é do heap, de HEAP_INICIO até antes de HEAP_FIM, e a "
                  "página não existia, peça uma a nova(), mapeie com ESCRITA e devolva true: ele tenta de novo. Senão, devolva "
                  "false. Com PRESENTE aceso em erro, a página existe e era proibida.",
                  "Part 20. The processor touched endereco and could not. If it is in the heap, from HEAP_INICIO to before "
                  "HEAP_FIM, and the page did not exist, ask nova() for one, map it with ESCRITA and return true: it tries "
                  "again. Otherwise, return false. With PRESENTE lit in erro, the page exists and was forbidden."},
        .hint = {"Recuse primeiro: fora do heap, ou erro & PRESENTE. Só então chame nova(), que pode devolver 0. No fim, devolva "
                 "o que mapeia devolver.",
                 "Refuse first: outside the heap, or erro & PRESENTE. Only then call nova(), which may return 0. At the end, "
                 "return what mapeia returns."},
        .starter = "#include \"paginacao.h\"\n"
                   "\n"
                   "bool falta(uint32_t *diretorio, uint32_t endereco,\n"
                   "           int erro) {\n"
                   "    // Quando dá para resolver?\n"
                   "    return false;\n"
                   "}\n",
        .starter_en = "#include \"paginacao.h\"\n"
                      "\n"
                      "bool falta(uint32_t *directory, uint32_t address,\n"
                      "           int error) {\n"
                      "    // When can it be solved?\n"
                      "    return false;\n"
                      "}\n",
        FILES(falta_files),
        .make = falta_make, .expect = falta_expect, .need = NEED_FREESTANDING, .par = 60,
    },
};
