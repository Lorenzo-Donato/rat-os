/* Act 11, on tasks: the stack of a new task and the scheduler of the
 * RatKernel. Like the rest of the act, what passes here is compiled for
 * QEMU as it is (see src/kernel). */
#include <stdio.h>

#include "core/campaign_parts.h"
#include "core/kernel_tasks.h"

/* --- prepara ------------------------------------------------------------------ */

static const VmFile prepara_files[] = {
    {"tarefas.h", "#pragma once\n"
                  "#include <stdbool.h>\n"
                  "#include <stdint.h>\n"
                  "enum { CODIGO = 0x08, LIGADAS = 0x202, GUARDADOS = 10 };\n"
                  "uint32_t *prepara(uint32_t *topo, uint32_t rotina);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"tarefas.h\"\n"
                "int main(void) {\n"
                "    uint32_t pilha[20];\n"
                "    int n = ler();\n"
                "    uint32_t *topo = pilha + n;\n"
                "    for (int i = 0; i < n; i++) { pilha[i] = 7; }\n"
                "    uint32_t *p = prepara(topo, (uint32_t)ler());\n"
                "    if (p == 0) { printf(\"Devolveu: NULL\\n\"); }\n"
                "    else { printf(\"Devolveu: topo - %d\\n\", (int)(topo - p)); }\n"
                "    for (int i = n - 1; i >= 0; i--) { printf(\"%X%c\", pilha[i], i > 0 ? ' ' : '\\n'); }\n"
                "    return 0;\n"
                "}\n"},
};

static void prepara_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{2, {14, 0x100040}}, {2, {13, 0x101230}}, {2, {20, 0x10FFF0}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, STACK_FRAME, 20));
        case_add(in, case_pick(rng, 0x100000, 0x1FFFFF));
    }
}

static void prepara_expect(const MissionInput *in, char *out, size_t size)
{
    task_stack(in, STACK_RIGHT, out, size);
}

/* --- proxima ------------------------------------------------------------------ */

static const VmFile proxima_files[] = {
    {"tarefas.h", "#pragma once\n"
                  "#include <stdbool.h>\n"
                  "#include <stdint.h>\n"
                  "enum { PRONTA, DORMINDO, TERMINADA };\n"
                  "typedef struct {\n"
                  "    int estado;\n"
                  "    unsigned acorda;\n"
                  "} Tarefa;\n"
                  "int proxima(const Tarefa *tarefas, int n, int atual,\n"
                  "            unsigned agora);\n"},
    {"banco.c", "#include <stdio.h>\n"
                "#include \"tarefas.h\"\n"
                "int main(void) {\n"
                "    Tarefa t[8];\n"
                "    int n = ler();\n"
                "    int atual = ler();\n"
                "    unsigned agora = ler();\n"
                "    for (int i = 0; i < n; i++) {\n"
                "        int x = ler();\n"
                "        t[i].estado = x == 0 ? PRONTA : x > 0 ? DORMINDO : TERMINADA;\n"
                "        t[i].acorda = x > 0 ? x : 0;\n"
                "    }\n"
                "    printf(\"%d\\n\", proxima(t, n, atual, agora));\n"
                "    return 0;\n"
                "}\n"},
};

static void proxima_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {
        {6, {3, 0, 50, 0, 90, 0}}, {6, {3, 1, 50, 0, 0, 0}}, {7, {4, 2, 50, 0, 0, 0, -1}}, {6, {3, 0, 50, 0, 50, 0}},
        {5, {2, 0, 50, 0, 80}},    {6, {3, 1, 50, -1, 70, 51}}, {4, {1, 0, 5, 0}},
    };
    if (FIXED(cases, i, in)) {
        return;
    }
    int n = case_pick(rng, 1, 8);
    int now = case_pick(rng, 20, 80);
    case_add(in, n);
    case_add(in, case_pick(rng, 0, n - 1));
    case_add(in, now);
    for (int k = 0; k < n; k++) {
        int kind = case_pick(rng, 0, 3);
        case_add(in, kind == 0 ? 0 : kind == 1 ? -1 : case_pick(rng, now - 15, now + 15));
    }
}

static void proxima_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "%d\n", task_next(in, NEXT_RIGHT));
}

const Mission ktask_missions[KTASK_MISSIONS] = {
    {
        .id = "prepara", .act = 11, .concept = CONCEPT_POINTERS,
        .title = {"A pilha de uma tarefa", "The stack of a task"},
        .brief = {"Peça 13. Uma tarefa nova finge ter sido interrompida. A partir de topo, e para baixo, empilhe LIGADAS, "
                  "CODIGO, rotina e GUARDADOS zeros. Devolva o endereço do último número gravado. topo[-1] é o primeiro "
                  "lugar.",
                  "Part 13. A new task pretends to have been interrupted. From topo down, push LIGADAS, CODIGO, rotina and "
                  "GUARDADOS zeros. Return the address of the last number written. topo[-1] is the first place."},
        .hint = {"Empilhar é descer e gravar: *--topo = LIGADAS; e assim por diante. Um laço faz os zeros, e no fim topo já é "
                 "o que se devolve.",
                 "To push is to go down and write: *--topo = LIGADAS; and so on. A loop does the zeros, and at the end topo is "
                 "already what to return."},
        .starter = "#include \"tarefas.h\"\n"
                   "\n"
                   "uint32_t *prepara(uint32_t *topo, uint32_t rotina) {\n"
                   "    *--topo = LIGADAS;\n"
                   "    *--topo = CODIGO;\n"
                   "    *--topo = rotina;\n"
                   "    // E os GUARDADOS?\n"
                   "    return topo;\n"
                   "}\n",
        .starter_en = "#include \"tarefas.h\"\n"
                      "\n"
                      "uint32_t *prepara(uint32_t *top, uint32_t routine) {\n"
                      "    *--top = LIGADAS;\n"
                      "    *--top = CODIGO;\n"
                      "    *--top = routine;\n"
                      "    // What about the GUARDADOS?\n"
                      "    return top;\n"
                      "}\n",
        FILES(prepara_files),
        .make = prepara_make, .expect = prepara_expect, .need = NEED_FREESTANDING, .par = 160,
    },
    {
        .id = "proxima", .act = 11, .concept = CONCEPT_THREADS,
        .title = {"De quem é a vez", "Whose turn is it"},
        .brief = {"Peça 14. A cada batida, o kernel escolhe quem roda. Procure depois de atual, dando a volta, e atual por "
                  "último. Serve quem está PRONTA, ou DORMINDO com acorda <= agora. Devolva o número, ou -1 se ninguém serve.",
                  "Part 14. At each tick, the kernel picks who runs. Look after atual, going around, and at atual last. One "
                  "that is PRONTA will do, or DORMINDO with acorda <= agora. Return its number, or -1 if none will do."},
        .hint = {"for (int k = 1; k <= n; k++) com i = (atual + k) % n passa por todas, e atual fica por último.",
                 "for (int k = 1; k <= n; k++) with i = (atual + k) % n goes through them all, with atual last."},
        .starter = "#include \"tarefas.h\"\n"
                   "\n"
                   "int proxima(const Tarefa *tarefas, int n, int atual,\n"
                   "            unsigned agora) {\n"
                   "    // E se ela dorme, ou já terminou?\n"
                   "    return (atual + 1) % n;\n"
                   "}\n",
        .starter_en = "#include \"tarefas.h\"\n"
                      "\n"
                      "int proxima(const Tarefa *tasks, int n, int current,\n"
                      "            unsigned now) {\n"
                      "    // What if it sleeps, or has ended?\n"
                      "    return (current + 1) % n;\n"
                      "}\n",
        FILES(proxima_files),
        .make = proxima_make, .expect = proxima_expect, .need = NEED_FREESTANDING, .par = 100,
    },
};
