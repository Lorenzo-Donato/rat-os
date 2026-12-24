/* Act 10: the first threads. The RatVM runs them in a fixed order and
 * refuses what would depend on luck; see vm/threads.h. */
#include <stdio.h>

#include "core/campaign_parts.h"

static void turno_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{1, {21}}, {1, {0}}, {1, {-4}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, -500, 500));
    }
}

static void turno_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "Dobro: %d\n", (int)in->v[0] * 2);
}

static void metades_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{5, {4, 1, 2, 3, 4}}, {4, {3, 5, 6, 7}}, {3, {2, 9, -1}}};
    if (!FIXED(cases, i, in)) {
        case_list(in, rng, i == 3 ? 20 : case_pick(rng, 2, 20), -50, 50);
    }
}

static void metades_expect(const MissionInput *in, char *out, size_t size)
{
    int sum = 0;
    for (int i = 1; i < in->count; i++) {
        sum += (int)in->v[i];
    }
    snprintf(out, size, "Soma: %d\n", sum);
}

static void cofre_make(int i, uint32_t *rng, MissionInput *in)
{
    static const Fixed cases[] = {{3, {2, 3, 10}}, {3, {1, 5, 7}}, {3, {4, 1, 1}}};
    if (!FIXED(cases, i, in)) {
        case_add(in, case_pick(rng, 1, 12));
        case_add(in, case_pick(rng, 1, 50));
        case_add(in, case_pick(rng, 1, 50));
    }
}

static void cofre_expect(const MissionInput *in, char *out, size_t size)
{
    snprintf(out, size, "Cofre: %d\n", (int)(in->v[0] * (in->v[1] + in->v[2])));
}

const Mission thread_missions[THREAD_MISSIONS] = {
    {
        .id = "turno", .act = 10, .concept = CONCEPT_THREADS,
        .title = {"Um ajudante no turno", "A helper on the shift"},
        .brief = {"A main lê x e dá o trabalho a uma thread: dobra roda ao lado dela e dobra o número. Mostre \"Dobro: 42\" "
                  "com o resultado da thread. Para isso, a main precisa esperar que ela acabe.",
                  "main reads x and gives the work to a thread: dobra runs beside it and doubles the number. Print \"Dobro: 42\" "
                  "with the thread's result. For that, main must wait for it to end."},
        .hint = {"thrd_join(t, NULL); espera a thread t acabar. O printf vem depois dele.",
                 "thrd_join(t, NULL); waits for thread t to end. The printf comes after it."},
        .starter = "#include <stdio.h>\n"
                   "#include <threads.h>\n"
                   "\n"
                   "int dobra(void *arg) {\n"
                   "    int *p = arg;\n"
                   "    *p = *p * 2;\n"
                   "    return 0;\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    int x = ler();\n"
                   "    thrd_t t;\n"
                   "\n"
                   "    thrd_create(&t, dobra, &x);\n"
                   "    // Aqui a thread já terminou?\n"
                   "    printf(\"Dobro: %d\\n\", x);\n"
                   "    thrd_join(t, NULL);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "#include <threads.h>\n"
                      "\n"
                      "int dobra(void *arg) {\n"
                      "    int *p = arg;\n"
                      "    *p = *p * 2;\n"
                      "    return 0;\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    int x = ler();\n"
                      "    thrd_t t;\n"
                      "\n"
                      "    thrd_create(&t, dobra, &x);\n"
                      "    // Has the thread ended by now?\n"
                      "    printf(\"Dobro: %d\\n\", x);\n"
                      "    thrd_join(t, NULL);\n"
                      "    return 0;\n"
                      "}\n",
        .make = turno_make, .expect = turno_expect, .need = NEED_THREAD, .par = 16,
    },
    {
        .id = "metades", .act = 10, .concept = CONCEPT_THREADS,
        .title = {"Metade para cada um", "Half for each one"},
        .brief = {"Leia n (de 2 a 20) e n valores. Uma thread soma a primeira metade, outra soma o resto, e a main junta as duas: "
                  "\"Soma: 10\". Cada thread tem a sua Parte, então nenhuma mexe no que é da outra.",
                  "Read n (2 to 20) and n values. One thread adds the first half, another adds the rest, and main joins the two: "
                  "\"Soma: 10\". Each thread has its own Part, so neither touches what is the other's."},
        .hint = {"Faça Parte b = {v, n / 2, n, 0}; crie a segunda thread com &b, espere as duas e mostre a.soma + b.soma.",
                 "Make Part b = {v, n / 2, n, 0}; create the second thread with &b, wait for both and print a.sum + b.sum."},
        .starter = "#include <stdio.h>\n"
                   "#include <threads.h>\n"
                   "\n"
                   "typedef struct {\n"
                   "    int *v;\n"
                   "    int ini;\n"
                   "    int fim;\n"
                   "    int soma;\n"
                   "} Parte;\n"
                   "\n"
                   "int soma_parte(void *arg) {\n"
                   "    Parte *p = arg;\n"
                   "    for (int i = p->ini; i < p->fim; i++) {\n"
                   "        p->soma += p->v[i];\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    int v[20];\n"
                   "    int n = ler();\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "        v[i] = ler();\n"
                   "    }\n"
                   "\n"
                   "    Parte a = {v, 0, n / 2, 0};\n"
                   "    thrd_t ta;\n"
                   "    thrd_create(&ta, soma_parte, &a);\n"
                   "    // Falta quem some de n / 2 até n.\n"
                   "    thrd_join(ta, NULL);\n"
                   "\n"
                   "    printf(\"Soma: %d\\n\", a.soma);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "#include <threads.h>\n"
                      "\n"
                      "typedef struct {\n"
                      "    int *v;\n"
                      "    int from;\n"
                      "    int to;\n"
                      "    int sum;\n"
                      "} Part;\n"
                      "\n"
                      "int add_part(void *arg) {\n"
                      "    Part *p = arg;\n"
                      "    for (int i = p->from; i < p->to; i++) {\n"
                      "        p->sum += p->v[i];\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    int v[20];\n"
                      "    int n = ler();\n"
                      "    for (int i = 0; i < n; i++) {\n"
                      "        v[i] = ler();\n"
                      "    }\n"
                      "\n"
                      "    Part a = {v, 0, n / 2, 0};\n"
                      "    thrd_t ta;\n"
                      "    thrd_create(&ta, add_part, &a);\n"
                      "    // Somebody must add from n / 2 to n.\n"
                      "    thrd_join(ta, NULL);\n"
                      "\n"
                      "    printf(\"Soma: %d\\n\", a.sum);\n"
                      "    return 0;\n"
                      "}\n",
        .make = metades_make, .expect = metades_expect, .need = NEED_THREADS, .par = 120,
    },
    {
        .id = "cofre", .act = 10, .concept = CONCEPT_THREADS,
        .title = {"Dois ratos, um cofre", "Two rats, one safe"},
        .brief = {"Leia vezes, a e b. Uma thread guarda a queijos no cofre, vezes vezes; a outra guarda b, também vezes vezes. "
                  "Mostre \"Cofre: 26\". As duas somam na mesma variável: tranque com o mutex porta.",
                  "Read times, a and b. One thread puts a cheeses in the safe, that many times; the other puts b, as many times. "
                  "Print \"Cofre: 26\". Both add to the same variable: lock it with the mutex door."},
        .hint = {"mtx_lock(&porta); cofre += *valor; mtx_unlock(&porta); Só uma thread de cada vez passa entre os dois.",
                 "mtx_lock(&door); safe += *amount; mtx_unlock(&door); Only one thread at a time gets between the two."},
        .starter = "#include <stdio.h>\n"
                   "#include <threads.h>\n"
                   "\n"
                   "int vezes;\n"
                   "int cofre;\n"
                   "mtx_t porta;\n"
                   "\n"
                   "int guarda(void *arg) {\n"
                   "    int *valor = arg;\n"
                   "    for (int i = 0; i < vezes; i++) {\n"
                   "        // Ler, somar e gravar: três passos.\n"
                   "        cofre += *valor;\n"
                   "    }\n"
                   "    return 0;\n"
                   "}\n"
                   "\n"
                   "int main(void) {\n"
                   "    vezes = ler();\n"
                   "    int a = ler();\n"
                   "    int b = ler();\n"
                   "    thrd_t ta;\n"
                   "    thrd_t tb;\n"
                   "\n"
                   "    mtx_init(&porta, mtx_plain);\n"
                   "    thrd_create(&ta, guarda, &a);\n"
                   "    thrd_create(&tb, guarda, &b);\n"
                   "    thrd_join(ta, NULL);\n"
                   "    thrd_join(tb, NULL);\n"
                   "    mtx_destroy(&porta);\n"
                   "\n"
                   "    printf(\"Cofre: %d\\n\", cofre);\n"
                   "    return 0;\n"
                   "}\n",
        .starter_en = "#include <stdio.h>\n"
                      "#include <threads.h>\n"
                      "\n"
                      "int times;\n"
                      "int safe;\n"
                      "mtx_t door;\n"
                      "\n"
                      "int put_away(void *arg) {\n"
                      "    int *amount = arg;\n"
                      "    for (int i = 0; i < times; i++) {\n"
                      "        // Read, add and write: three steps.\n"
                      "        safe += *amount;\n"
                      "    }\n"
                      "    return 0;\n"
                      "}\n"
                      "\n"
                      "int main(void) {\n"
                      "    times = ler();\n"
                      "    int a = ler();\n"
                      "    int b = ler();\n"
                      "    thrd_t ta;\n"
                      "    thrd_t tb;\n"
                      "\n"
                      "    mtx_init(&door, mtx_plain);\n"
                      "    thrd_create(&ta, put_away, &a);\n"
                      "    thrd_create(&tb, put_away, &b);\n"
                      "    thrd_join(ta, NULL);\n"
                      "    thrd_join(tb, NULL);\n"
                      "    mtx_destroy(&door);\n"
                      "\n"
                      "    printf(\"Cofre: %d\\n\", safe);\n"
                      "    return 0;\n"
                      "}\n",
        .make = cofre_make, .expect = cofre_expect, .need = NEED_THREADS, .par = 145,
    },
};
