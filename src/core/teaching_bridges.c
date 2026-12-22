#include "core/teaching_parts.h"

#include <stdio.h>
#include <string.h>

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

/* --- 5. endereco -------------------------------------------------------------- */

OUTPUT(endereco_noop) { snprintf(out, size, "Valor: %d\n", (int)in->v[0]); }
OUTPUT(endereco_plus2) { snprintf(out, size, "Valor: %d\n", (int)in->v[0] + 2); }

static const Slip endereco_slips[] = {
    {endereco_noop,
     {"A variável copia mudou — mas quem mudou lá no endereço de p?",
      "The local copy changed — did anything change at address p?"},
     {"Mudar uma variável local não altera quem chamou. Escreva de volta na memória com *p = *p * 2;.",
      "Editing a local variable never updates the caller. Write back through *p = *p * 2;."}},
    {endereco_plus2,
     {"Dobrar é somar 2 ou multiplicar por 2?",
      "Is doubling adding 2 or multiplying by 2?"},
     {"A função somou 2 em vez de dobrar. Use *p = *p * 2; (ou *p += *p;).",
      "The function added 2 instead of doubling. Use *p = *p * 2; (or *p += *p;)."}},
};

static void endereco_explain(const MissionInput *in, char *out, size_t size)
{
    int x = (int)in->v[0];
    snprintf(out, size,
             tell_english() ? "p points to x=%d; *p = *p * 2 updates x in place to %d."
                            : "p aponta para x=%d; *p = *p * 2 atualiza x direto para %d.",
             x, x * 2);
}

/* --- 6. ponteiro_v ------------------------------------------------------------ */

OUTPUT(ponteiro_v_first) { snprintf(out, size, "Soma: %d\n", (int)in->v[1]); }

OUTPUT(ponteiro_v_short)
{
    int n = (int)in->v[0], s = 0;
    for (int i = 0; i < n - 1; i++) s += (int)in->v[1 + i];
    snprintf(out, size, "Soma: %d\n", s);
}

static const Slip ponteiro_v_slips[] = {
    {ponteiro_v_first,
     {"*inicio lê só a primeira casa. Como avançar até fim?",
      "*inicio reads only the first slot. How do you walk up to fim?"},
     {"Faça um laço enquanto inicio < fim somando *inicio e avançando com inicio++.",
      "Loop while inicio < fim, adding *inicio and stepping forward with inicio++."}},
    {ponteiro_v_short,
     {"Em [inicio, fim), o elemento logo antes de fim entra na soma?",
      "In [inicio, fim), does the element right before fim belong in the sum?"},
     {"O laço parou cedo demais: use while (inicio < fim) (não inicio + 1 < fim).",
      "The loop stopped one slot early: use while (inicio < fim)."}},
};

static void ponteiro_v_explain(const MissionInput *in, char *out, size_t size)
{
    int n = (int)in->v[0], s = 0;
    for (int i = 0; i < n; i++) s += (int)in->v[1 + i];
    snprintf(out, size,
             tell_english() ? "%d ints between inicio and fim sum to %d."
                            : "%d inteiros entre inicio e fim somam %d.",
             n, s);
}

/* --- 7. zerado ---------------------------------------------------------------- */

OUTPUT(zerado_all_zero)
{
    int k = (int)in->v[0];
    int32_t z[8] = {0};
    tell_spaced(z, k, out, size);
}

OUTPUT(zerado_miss_last)
{
    int k = (int)in->v[0], n = (int)in->v[1];
    int32_t cnt[8] = {0};
    for (int i = 0; i < n - 1; i++) {
        int s = (int)in->v[2 + i];
        if (s >= 0 && s < k) cnt[s]++;
    }
    tell_spaced(cnt, k, out, size);
}

static const Slip zerado_slips[] = {
    {zerado_all_zero,
     {"calloc zerou os contadores — mas algum setor foi somado?",
      "calloc zeroed the counters — was any sector incremented?"},
     {"Dentro do laço, após ler setor, incremente cont[setor]++ para registrar a leitura.",
      "Inside the loop, after reading sector, increment counts[sector]++ to tally it."}},
    {zerado_miss_last,
     {"Todas as n leituras foram contadas?",
      "Were all n readings tallied?"},
     {"A última leitura ficou fora do laço. Confira se a condição vai até i < n.",
      "The final reading was skipped. Check that the loop runs while i < n."}},
};

static void zerado_explain(const MissionInput *in, char *out, size_t size)
{
    int k = (int)in->v[0], n = (int)in->v[1];
    snprintf(out, size,
             tell_english() ? "%d sectors (0..%d), %d readings tallied in calloc heap block."
                            : "%d setores (0..%d), %d leituras contadas no bloco calloc.",
             k, k - 1, n);
}

/* --- 8. mapa_din -------------------------------------------------------------- */

OUTPUT(mapa_din_zero) { (void)in; snprintf(out, size, "Saidas: 0\n"); }

OUTPUT(mapa_din_walls)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    int sy = (int)in->v[2 + h * w], sx = (int)in->v[2 + h * w + 1];
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int walls = 0;
    for (int d = 0; d < 4; d++) {
        int ny = sy + dy[d], nx = sx + dx[d];
        if (ny >= 0 && ny < h && nx >= 0 && nx < w && in->v[2 + ny * w + nx] == 1) walls++;
    }
    snprintf(out, size, "Saidas: %d\n", walls);
}

static const Slip mapa_din_slips[] = {
    {mapa_din_zero,
     {"A grade está em g[y * w + x]. Você já testou os 4 vizinhos?",
      "The grid sits in g[y * w + x]. Did you check the 4 neighbors?"},
     {"Teste os 4 vizinhos com DX/DY: se ny/nx estão nos limites e g[ny * w + nx] == 0, some saidas++.",
      "Check all 4 neighbors with DX/DY: if in bounds and g[ny * w + nx] == 0, bump exits++."}},
    {mapa_din_walls,
     {"0 representa chão livre ou parede?",
      "Does 0 mean open floor or wall?"},
     {"Você contou paredes (1) em vez de saídas livres (0). Teste g[ny * w + nx] == 0.",
      "You counted walls (1) instead of open exits (0). Check g[ny * w + nx] == 0."}},
};

static void mapa_din_explain(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    int sy = (int)in->v[2 + h * w], sx = (int)in->v[2 + h * w + 1];
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int open = 0;
    for (int d = 0; d < 4; d++) {
        int ny = sy + dy[d], nx = sx + dx[d];
        if (ny >= 0 && ny < h && nx >= 0 && nx < w && in->v[2 + ny * w + nx] == 0) open++;
    }
    snprintf(out, size,
             tell_english() ? "Grid %dx%d at (%d,%d): %d in-bounds neighbor(s) equal 0."
                            : "Grade %dx%d em (%d,%d): %d vizinho(s) dentro da borda vale(m) 0.",
             h, w, sy, sx, open);
}

/* --- 9. labirinto ------------------------------------------------------------- */

OUTPUT(labirinto_unreach) { (void)in; snprintf(out, size, "Passos: -1\n"); }

OUTPUT(labirinto_manhattan)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    snprintf(out, size, "Passos: %d\n", (h - 1) + (w - 1));
}

static const Slip labirinto_slips[] = {
    {labirinto_unreach,
     {"dist[0][0] começou em 0 e a fila BFS expandiu os vizinhos?",
      "Did dist[0][0] start at 0 and did the BFS queue expand neighbors?"},
     {"Coloque (0,0) na fila com dist[0][0]=0; enquanto ini < fim, retire (x,y) e expanda os 4 vizinhos livres.",
      "Enqueue (0,0) with dist[0][0]=0; while head < tail, pop (x,y) and enqueue open unvisited neighbors."}},
    {labirinto_manhattan,
     {"(h-1)+(w-1) funciona quando há paredes bloqueando o atalho?",
      "Does (h-1)+(w-1) work when walls block the direct path?"},
     {"Paredes obrigam desvios ou até bloqueiam o destino (-1). Use BFS com fila para achar a distância real.",
      "Walls force detours or block the goal (-1). Use queue-based BFS to find the real shortest distance."}},
};

static void labirinto_explain(const MissionInput *in, char *out, size_t size)
{
    int h = (int)in->v[0], w = (int)in->v[1];
    int dist[16];
    for (int i = 0; i < h * w; i++) dist[i] = -1;
    int qx[16], qy[16], ini = 0, fim = 0;
    qx[fim] = 0; qy[fim] = 0; fim++;
    dist[0] = 0;
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    while (ini < fim) {
        int x = qx[ini], y = qy[ini]; ini++;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx >= 0 && nx < w && ny >= 0 && ny < h &&
                in->v[2 + ny * w + nx] == 0 && dist[ny * w + nx] < 0) {
                dist[ny * w + nx] = dist[y * w + x] + 1;
                qx[fim] = nx; qy[fim] = ny; fim++;
            }
        }
    }
    int ans = dist[(h - 1) * w + (w - 1)];
    snprintf(out, size,
             tell_english() ? "%dx%d maze from (0,0) to (%d,%d): shortest BFS distance is %d."
                            : "Labirinto %dx%d de (0,0) a (%d,%d): menor distância BFS é %d.",
             h, w, h - 1, w - 1, ans);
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
    {
        .id = "endereco",
        .lesson = {"Em C, passar int x copia o número; passar &x entrega o ENDEREÇO na memória. "
                   "Dentro da função, *p alcança a caixa original de quem chamou!",
                   "In C, passing int x copies the number; passing &x hands over its memory ADDRESS. "
                   "Inside the function, *p reaches the caller's original box!"},
        .why = {"*p = *p * 2 lê o valor guardado no endereço p, multiplica por 2 e grava de volta "
                "no mesmo endereço — veja a seta na memória em F7!",
                "*p = *p * 2 reads the value at address p, multiplies by 2 and writes it straight "
                "back — watch the arrow in F7 Memory View!"},
        .other = {"Trade-off: devolver por return é ótimo para 1 resultado simples; ponteiros "
                  "brilham quando você quer alterar uma estrutura grande sem copiar ou devolver vários valores.",
                  "Trade-off: returning by value is clean for 1 output; pointers shine when mutating "
                  "large structs without copying or returning multiple values."},
        SLIPS(endereco_slips), .explain = endereco_explain,
    },
    {
        .id = "ponteiro_v",
        .lesson = {"Um vetor na memória é uma fila contínua de bytes. Quando você faz p++ num "
                   "int *p, C avança exatamente sizeof(int) = 4 bytes para o próximo elemento!",
                   "An array in memory is a contiguous row of bytes. When you do p++ on an "
                   "int *p, C steps forward by exactly sizeof(int) = 4 bytes to the next item!"},
        .why = {"O intervalo [inicio, fim) inclui inicio e para ao tocar fim: funciona até para "
                "fatias no meio de um vetor sem precisar passar o tamanho à parte.",
                "The half-open range [inicio, fim) includes inicio and stops upon hitting fim: it "
                "even slices sub-arrays cleanly without a separate length argument."},
        .other = {"Trade-off: ponteiros (p < fim; p++) ou índice (int n = fim - inicio; v[i]) "
                  "geram o mesmo percurso O(n) — escolha o estilo mais legível para o problema.",
                  "Trade-off: pointer stepping (p < fim; p++) or indexing (int n = fim - inicio; v[i]) "
                  "give identical O(n) traversal — pick whichever reads clearest."},
        SLIPS(ponteiro_v_slips), .explain = ponteiro_v_explain, .loop = true,
    },
    {
        .id = "zerado",
        .lesson = {"malloc entrega memória bruta sem limpar; calloc(k, sizeof(int)) aloca no heap "
                   "e já entrega TODAS as casas zeradas — perfeito para contadores e tabelas!",
                   "malloc hands over raw uninitialized bytes; calloc(k, sizeof(int)) allocates on "
                   "the heap with EVERY slot zeroed — ideal for counters and tables!"},
        .why = {"calloc evita ler lixo ao incrementar cont[setor]++, adapta o tamanho ao k lido em "
                "execução e free(cont) devolve o bloco no final com 0 bytes vazados.",
                "calloc prevents reading garbage on counts[sector]++, sizes dynamically to runtime k, "
                "and free(counts) returns the block cleanly with 0 leaked bytes."},
        .other = {"Trade-off: calloc zera tudo com segurança (custa O(k)); se você já vai sobrescrever "
                  "cada casa logo depois, malloc pula essa zeragem.",
                  "Trade-off: calloc safely zeroes memory (O(k) work); if you immediately overwrite "
                  "every slot anyway, malloc skips the zeroing pass."},
        SLIPS(zerado_slips), .explain = zerado_explain, .loop = true,
    },
    {
        .id = "mapa_din",
        .lesson = {"Grades de tamanho dinâmico no heap viram um bloco plano de h * w inteiros: "
                   "a casa (y, x) mora em g[y * w + x]. Sempre teste limites ANTES de acessar!",
                   "Dynamic grids on the heap live in one flat block of h * w ints: cell (y, x) "
                   "sits at g[y * w + x]. Always check bounds BEFORE indexing!"},
        .why = {"Usar DX/DY com checagem 0 <= ny < h e 0 <= nx < w visita os 4 vizinhos com um só "
                "laço limpo, exatamente como a BFS expande o mapa na Arena.",
                "Using DX/DY with 0 <= ny < h and 0 <= nx < w inspects all 4 neighbors in one "
                "clean loop — the exact building block of Arena BFS."},
        .other = {"Trade-off: grade linearizada (1 malloc) usa menos alocações e é mais rápida que "
                  "um vetor de ponteiros int **g (h+1 mallocs e h+1 frees).",
                  "Trade-off: a flattened grid (1 malloc) needs far fewer allocations and is faster "
                  "than a pointer-to-pointer int **g (h+1 mallocs and frees)."},
        SLIPS(mapa_din_slips), .explain = mapa_din_explain, .loop = true,
    },
    {
        .id = "labirinto",
        .lesson = {"BFS expande o labirinto em ondas por distância (0, 1, 2...) usando uma fila "
                   "FIFO (qx, qy) e dist[y][x] iniciada em -1. A 1ª visita garante o menor caminho!",
                   "BFS expands the maze in distance ripples (0, 1, 2...) using a FIFO queue "
                   "(qx, qy) and dist[y][x] starting at -1. First visit guarantees shortest path!"},
        .why = {"Marcar dist[ny][nx] = dist[y][x] + 1 NO MOMENTO em que entra na fila impede "
                "visitas duplicadas e garante que cada casa seja processada na ordem de distância.",
                "Setting dist[ny][nx] = dist[y][x] + 1 THE MOMENT a cell enters the queue prevents "
                "duplicates and processes every cell in strict distance order."},
        .other = {"Trade-off: BFS acha o caminho ótimo em O(h*w) passos; na Arena, bots rápidos "
                  "às vezes usam passo guloso barato e reservam BFS para quando há paredes.",
                  "Trade-off: BFS guarantees shortest paths in O(h*w) steps; in the Arena, fast bots "
                  "often use cheap greedy steps and save BFS for wall detours."},
        SLIPS(labirinto_slips), .explain = labirinto_explain, .loop = true,
    },
};
