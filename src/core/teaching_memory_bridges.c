/* Slips and texts of the stepping stones into pointers, the heap and grids. */
#include <stdio.h>

#include "core/teaching_parts.h"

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

const Teaching memory_bridge_teachings[MEMORY_BRIDGE_TEACHINGS] = {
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
