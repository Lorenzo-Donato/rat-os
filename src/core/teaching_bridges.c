#include <stdio.h>

#include "core/teaching_parts.h"

/* Teaching data (lessons, mistake slips, paper explanations, invariants and
 * alternative trade-offs) for the 9 intermediate bridge missions. */

/* --- 1. tipos ----------------------------------------------------------------- */

OUTPUT(tipos_int_div)
{
    int a = (int)in->v[0], b = (int)in->v[1], c = (int)in->v[2];
    snprintf(out, size, "Letra: %c\nInteiro: %d\nDecimal: %.1f\nBytes: 1 4 8\n",
             (char)c, a / b, (double)(a / b));
}

OUTPUT(tipos_wrong_bytes)
{
    int a = (int)in->v[0], b = (int)in->v[1], c = (int)in->v[2];
    snprintf(out, size, "Letra: %c\nInteiro: %d\nDecimal: %.1f\nBytes: 4 4 4\n",
             (char)c, a / b, (double)a / (double)b);
}

static const Slip tipos_slips[] = {
    {tipos_int_div,
     {"Em double dec = a / b;, a divisão acontece como int ou como double?",
      "In double dec = a / b;, does division happen as int or as double?"},
     {"Como a e b são int, a / b trunca o resto ANTES de virar double. Converta um lado: (double)a / b.",
      "Since both a and b are int, a / b drops the remainder BEFORE becoming double. Cast one side: (double)a / b."}},
    {tipos_wrong_bytes,
     {"char, int e double têm o mesmo tamanho na memória?",
      "Do char, int and double occupy the same bytes in memory?"},
     {"Use sizeof(char), sizeof(int) e sizeof(double): na RatVM eles medem 1, 4 e 8 bytes.",
      "Use sizeof(char), sizeof(int) and sizeof(double): in RatVM they measure 1, 4 and 8 bytes."}},
};

static void tipos_explain(const MissionInput *in, char *out, size_t size)
{
    int a = (int)in->v[0], b = (int)in->v[1], c = (int)in->v[2];
    snprintf(out, size,
             tell_english() ? "%d is '%c'; %d/%d = %d (int) vs %.1f (double); sizes 1, 4, 8."
                            : "%d vira '%c'; %d/%d = %d (int) vs %.1f (double); tamanhos 1, 4, 8.",
             c, (char)c, a, b, a / b, (double)a / (double)b);
}

/* --- 2. soma_v ---------------------------------------------------------------- */

OUTPUT(soma_v_starter)
{
    (void)in;
    snprintf(out, size, "Soma: 0\nAcima: 0\n");
}

OUTPUT(soma_v_ge)
{
    int n = (int)in->v[0], lim = (int)in->v[1 + n], s = 0, c = 0;
    for (int i = 0; i < n; i++) { s += (int)in->v[1 + i]; if (in->v[1 + i] >= lim) c++; }
    snprintf(out, size, "Soma: %d\nAcima: %d\n", s, c);
}

OUTPUT(soma_v_short)
{
    int n = (int)in->v[0], lim = (int)in->v[1 + n], s = 0, c = 0;
    for (int i = 0; i < n - 1; i++) { s += (int)in->v[1 + i]; if (in->v[1 + i] > lim) c++; }
    snprintf(out, size, "Soma: %d\nAcima: %d\n", s, c);
}

static const Slip soma_v_slips[] = {
    {soma_v_starter,
     {"Os valores estão em v[0..n-1]. Algum laço já somou e comparou?",
      "The values sit in v[0..n-1]. Did a loop sum and compare them yet?"},
     {"Depois de ler o limite, percorra i de 0 até n - 1 somando v[i] e contando se v[i] > limite.",
      "After reading the limit, loop i from 0 to n - 1 adding v[i] and counting when v[i] > limit."}},
    {soma_v_ge,
     {"Um valor IGUAL ao limite conta como 'acima'?",
      "Does a value EQUAL to the threshold count as 'above'?"},
     {"O teste usou >= em vez de >. Valores iguais ao limite não entram na contagem.",
      "The check used >= instead of >. Values equal to the threshold must not be counted."}},
    {soma_v_short,
     {"Qual é o último índice válido de um vetor com n elementos?",
      "What is the last valid index of an array with n elements?"},
     {"O laço parou em n - 1 antes do último elemento. Use i < n para visitar de 0 até n - 1.",
      "The loop stopped one slot short. Use i < n to visit every slot from 0 through n - 1."}},
};

static void soma_v_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0], lim = (int)in->v[1 + n], s = 0, c = 0;
    for (int i = 0; i < n; i++) { s += (int)in->v[1 + i]; if (in->v[1 + i] > lim) c++; }
    snprintf(out, size,
             tell_english() ? "%d items sum to %d; %d are strictly > %d."
                            : "%d itens somam %d; %d são maiores que %d.",
             n, s, c, lim);
}

/* --- 3. buscar ---------------------------------------------------------------- */

OUTPUT(buscar_starter) { (void)in; snprintf(out, size, "Indice: 0\nVezes: 0\n"); }

OUTPUT(buscar_last)
{
    int n = (int)in->v[0], alvo = (int)in->v[1 + n], idx = -1, c = 0;
    for (int i = 0; i < n; i++) {
        if (in->v[1 + i] == alvo) { idx = i; c++; }
    }
    snprintf(out, size, "Indice: %d\nVezes: %d\n", idx, c);
}

OUTPUT(buscar_zero_miss)
{
    int n = (int)in->v[0], alvo = (int)in->v[1 + n], idx = 0, c = 0;
    for (int i = 0; i < n; i++) {
        if (in->v[1 + i] == alvo) { if (c == 0) idx = i; c++; }
    }
    snprintf(out, size, "Indice: %d\nVezes: %d\n", idx, c);
}

static const Slip buscar_slips[] = {
    {buscar_starter,
     {"Você já comparou v[i] == alvo dentro de um laço?",
      "Did you compare v[i] == target inside a loop yet?"},
     {"Inicie indice = -1 e percorra v[0..n-1]: ao achar v[i] == alvo, conte e guarde o 1º índice.",
      "Initialize index = -1 and scan v[0..n-1]: on v[i] == target, count it and save the 1st index."}},
    {buscar_last,
     {"Quando o alvo aparece duas vezes, qual índice ficou guardado?",
      "When the target appears twice, which index stayed saved?"},
     {"indice = i rodou em toda ocorrência, guardando a ÚLTIMA. Só grave se indice == -1.",
      "index = i ran on every hit, keeping the LAST one. Only assign it while index == -1."}},
    {buscar_zero_miss,
     {"Se o alvo NÃO existe no vetor, 0 significa posição 0 ou ausente?",
      "If the target is NOT in the array, does 0 mean slot 0 or missing?"},
     {"Como 0 é um índice válido (v[0]), comece com indice = -1 para sinalizar ausência.",
      "Because 0 is a real index (v[0]), start with index = -1 to signal absence."}},
};

static void buscar_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0], alvo = (int)in->v[1 + n], idx = -1, c = 0;
    for (int i = 0; i < n; i++) {
        if (in->v[1 + i] == alvo) { if (idx < 0) idx = i; c++; }
    }
    snprintf(out, size,
             tell_english() ? "Target %d in %d items: first at index %d, total %d time(s)."
                            : "Alvo %d em %d itens: 1º no índice %d, total %d vez(es).",
             alvo, n, idx, c);
}

/* --- 4. grade ----------------------------------------------------------------- */

OUTPUT(grade_starter) { (void)in; snprintf(out, size, "Maior linha: 0\nBorda: 0\n"); }

OUTPUT(grade_zero_max)
{
    int h = (int)in->v[0], w = (int)in->v[1], best = 0, border = 0;
    for (int y = 0; y < h; y++) {
        int r = 0;
        for (int x = 0; x < w; x++) {
            int val = (int)in->v[2 + y * w + x];
            r += val;
            if (y == 0 || y == h - 1 || x == 0 || x == w - 1) border += val;
        }
        if (r > best) best = r;
    }
    snprintf(out, size, "Maior linha: %d\nBorda: %d\n", best, border);
}

OUTPUT(grade_double_corners)
{
    int h = (int)in->v[0], w = (int)in->v[1], best = 0, border = 0;
    for (int y = 0; y < h; y++) {
        int r = 0;
        for (int x = 0; x < w; x++) {
            int val = (int)in->v[2 + y * w + x];
            r += val;
            if (y == 0 || y == h - 1) border += val;
            if (x == 0 || x == w - 1) border += val;
        }
        if (y == 0 || r > best) best = r;
    }
    snprintf(out, size, "Maior linha: %d\nBorda: %d\n", best, border);
}

static const Slip grade_slips[] = {
    {grade_starter,
     {"Os valores estão em m[y][x]. Falta somar cada linha e a borda.",
      "The grid is in m[y][x]. Now sum each row and the border cells."},
     {"Percorra y de 0..h-1 e x de 0..w-1: calcule a soma da linha e some à borda quando estiver na beirada.",
      "Loop y=0..h-1, x=0..w-1: compute row sum and add to border when on any edge."}},
    {grade_zero_max,
     {"E se todas as linhas da matriz tiverem soma negativa?",
      "What if every row in the matrix has a negative sum?"},
     {"Começar maior = 0 vence todas as linhas negativas. Inicie maior com a soma da linha 0 (y == 0).",
      "Starting best = 0 beats all negative rows. Initialize best from row 0 (when y == 0)."}},
    {grade_double_corners,
     {"O canto (0,0) está na linha 0 E na coluna 0. Quantas vezes entrou?",
      "Corner (0,0) is in row 0 AND col 0. How many times was it added?"},
     {"Dois ifs separados somam os 4 cantos duas vezes. Use um único if com || para cada casa.",
      "Two separate ifs add the 4 corners twice. Use one single if with || per cell."}},
};

static void grade_explain(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1], best = 0, border = 0;
    for (int y = 0; y < h; y++) {
        int r = 0;
        for (int x = 0; x < w; x++) {
            int val = (int)in->v[2 + y * w + x];
            r += val;
            if (y == 0 || y == h - 1 || x == 0 || x == w - 1) border += val;
        }
        if (y == 0 || r > best) best = r;
    }
    snprintf(out, size,
             tell_english() ? "%dx%d matrix: best row sum is %d, border sum is %d."
                            : "Matriz %dx%d: maior linha soma %d, borda soma %d.",
             h, w, best, border);
}

/* --- Bridge teachings table --------------------------------------------------- */

const Teaching bridge_teachings[BRIDGE_TEACHINGS] = {
    {
        .id = "tipos",
        .lesson = {"Em C, cada tipo define quantos bytes a caixa ocupa e como contas funcionam. "
                   "Dividir dois int descarta o resto; (double)a / b preserva decimais. "
                   "Abra F7 para ver cada caixa!",
                   "In C, every type sets box width and math rules. Dividing two ints drops "
                   "the remainder; (double)a / b keeps decimals. Open F7 to inspect each box!"},
        .why = {"Converter antes de dividir promove a operação para ponto flutuante (8 bytes), "
                "enquanto char guarda o código ASCII em 1 byte e sizeof mede o tamanho real.",
                "Casting before dividing promotes math to 8-byte floating point, while char "
                "holds an ASCII code in 1 byte and sizeof reports exact width."},
        .other = {"Trade-off: int é exato e leve (4B) para contagens; double (8B) guarda frações "
                  "mas sofre arredondamento binário. Nota: na RatVM int tem 4B fixos (em C real varia por CPU).",
                  "Trade-off: int is exact and light (4B) for counts; double (8B) keeps fractions "
                  "with binary rounding. Note: RatVM fixes int at 4B (native C varies by CPU)."},
        SLIPS(tipos_slips), .explain = tipos_explain,
    },
    {
        .id = "soma_v",
        .lesson = {"Por que guardar em vetor? Porque o limite só chega DEPOIS dos n números! "
                   "Um vetor int v[20] guarda cada valor numa casa numerada de 0 até n - 1.",
                   "Why store in an array? Because the threshold arrives AFTER all n numbers! "
                   "int v[20] keeps each value in a numbered slot from 0 to n - 1."},
        .why = {"Os dois laços separam leitura e análise: o vetor preserva todos os dados na memória "
                "para você reler quantas vezes precisar depois que o limite chega.",
                "Two loops separate input from analysis: the array keeps every value in memory "
                "so you can re-scan them once the threshold arrives."},
        .other = {"Trade-off: se só precisasse da soma, 1 variável bastava (O(1) RAM). Como o limite "
                  "vem no fim, o vetor troca O(n) de memória pela liberdade de revisar os dados.",
                  "Trade-off: if you only needed the sum, 1 variable suffices (O(1) RAM). Because "
                  "limit arrives last, an array trades O(n) memory for revisiting data."},
        SLIPS(soma_v_slips), .explain = soma_v_explain, .loop = true,
    },
    {
        .id = "buscar",
        .lesson = {"Busca linear percorre v[0..n-1] comparando cada casa com o alvo. "
                   "Como 0 é a primeira posição válida, usamos -1 como sentinela de 'não achei'.",
                   "Linear search scans v[0..n-1] comparing each slot to target. Because 0 is "
                   "the first valid slot, we use -1 as the 'not found' sentinel."},
        .why = {"Guardar indice só enquanto indice == -1 preserva a primeira ocorrência, enquanto "
                "o contador segue até o fim para contar todas as repetições numa só passada.",
                "Updating index only while index == -1 captures the first hit, while the counter "
                "finishes the scan to tally every match in one single pass."},
        .other = {"Trade-off: busca linear é O(n) e funciona em qualquer vetor. Se o vetor estiver "
                  "ordenado, busca binária (no Catálogo!) cai para O(log n).",
                  "Trade-off: linear search is O(n) and works on any array. When data is sorted, "
                  "binary search (in the Catalog!) drops to O(log n)."},
        SLIPS(buscar_slips), .explain = buscar_explain, .loop = true,
    },
    {
        .id = "grade",
        .lesson = {"Uma matriz int m[4][4] é uma tabela com linhas y (0..h-1) e colunas x (0..w-1). "
                   "Dois laços aninhados visitam cada casa (y, x) — igual ao mapa da Arena!",
                   "A matrix int m[4][4] is a table with rows y (0..h-1) and cols x (0..w-1). "
                   "Nested loops visit every cell (y, x) — just like the Arena map!"},
        .why = {"Inicializar maior na linha y == 0 funciona até com valores negativos, e testar "
                "y==0 || y==h-1 || x==0 || x==w-1 num único if evita somar os cantos duas vezes.",
                "Seeding best on row y == 0 handles all-negative rows, and checking the 4 edges "
                "in one || condition prevents double-counting corners."},
        .other = {"Trade-off: m[y][x] é legível para tamanhos fixos; já um vetor 1D m[y * w + x] "
                  "permite grades dinâmicas no heap de qualquer proporção (próximo Ato!).",
                  "Trade-off: m[y][x] reads cleanly for fixed bounds; a flat 1D array m[y * w + x] "
                  "unlocks dynamic heap grids of any aspect ratio (next Act!)."},
        SLIPS(grade_slips), .explain = grade_explain, .loop = true,
    },
};
