/* Solutions of the missions of act 11, the player's part of the RatKernel. */
#include "kernel_parts.h"
#include "trials.h"

const Trial kernel_trials[KERNEL_TRIALS] = {
    {"celula",
     {CELL_ANSWER, "#include \"video.h\"\nuint16_t celula(char c, int cor) { return (uint16_t)(cor * 256 + (c & 0xFF)); }\n"},
     "#include \"video.h\"\nuint16_t celula(char c, int cor) { return cor << 8 | c; }\n",
     "celula(130, 10)"},
    {"escreve",
     {WRITE_ANSWER,
      "#include \"video.h\"\nint escreve(uint16_t *tela, int pos, const char *s, int cor) {\n"
      "    int x = pos % COLUNAS, y = pos / COLUNAS;\n    while (*s && y < LINHAS) {\n"
      "        if (*s != '\\n') { tela[y * COLUNAS + x] = celula(*s, cor); x++; }\n"
      "        if (*s == '\\n' || x == COLUNAS) { x = 0; y++; }\n        s++;\n    }\n    return y * COLUNAS + x;\n}\n"},
     "#include \"video.h\"\nint escreve(uint16_t *tela, int pos, const char *s, int cor) {\n"
     "    for (; *s && pos < COLUNAS * LINHAS; s++) { if (*s == '\\n') pos += COLUNAS; else tela[pos++] = celula(*s, cor); }\n    return pos;\n}\n",
     "2, 10, 3, 82, 10, 55"},
    {"numero",
     {NUMBER_ANSWER,
      "#include \"video.h\"\nvoid numero(unsigned n, int base, char *out) {\n    int k = 1;\n"
      "    for (unsigned m = n; m >= base; m /= base) { k++; }\n    out[k] = 0;\n"
      "    while (k > 0) { int d = n % base; out[--k] = d < 10 ? '0' + d : 'A' + d - 10; n /= base; }\n}\n"},
     "#include \"video.h\"\nvoid numero(unsigned n, int base, char *out) {\n    char t[32];\n    int k = 0;\n"
     "    while (n > 0) { t[k++] = \"0123456789ABCDEF\"[n % base]; n /= base; }\n    while (k > 0) { *out++ = t[--k]; }\n    *out = 0;\n}\n",
     "numero(0, 10)"},
    {"rola",
     {SCROLL_ANSWER,
      "#include \"video.h\"\nvoid rola(uint16_t *tela, int cor) {\n    for (int y = 0; y < LINHAS; y++) {\n"
      "        for (int x = 0; x < COLUNAS; x++) {\n"
      "            tela[y * COLUNAS + x] = y + 1 < LINHAS ? tela[(y + 1) * COLUNAS + x] : celula(' ', cor);\n        }\n    }\n}\n"},
     "#include \"video.h\"\nvoid rola(uint16_t *tela, int cor) {\n    int fim = COLUNAS * (LINHAS - 1);\n"
     "    for (int i = fim - 1; i >= 0; i--) { tela[i] = tela[i + COLUNAS]; }\n"
     "    for (int x = 0; x < COLUNAS; x++) { tela[fim + x] = celula(' ', cor); }\n}\n",
     "15, 0"},
    {"panico",
     {PANIC_ANSWER,
      "#include \"video.h\"\nvoid panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha) {\n"
      "    char texto[33];\n    for (uint16_t *p = tela; p < tela + COLUNAS * LINHAS; p++) { *p = celula(' ', PANICO); }\n"
      "    numero(linha, 10, texto);\n    escreve(tela, 0, motivo, PANICO);\n    int pos = escreve(tela, COLUNAS, arquivo, PANICO);\n"
      "    escreve(tela, escreve(tela, pos, \":\", PANICO), texto, PANICO);\n}\n"},
     "#include \"video.h\"\nvoid panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha) {\n"
     "    char texto[33];\n    int pos = escreve(tela, 0, motivo, PANICO);\n    pos = escreve(tela, pos, \"\\n\", PANICO);\n"
     "    pos = escreve(tela, pos, arquivo, PANICO);\n    pos = escreve(tela, pos, \":\", PANICO);\n"
     "    numero(linha, 10, texto);\n    escreve(tela, pos, texto, PANICO);\n}\n",
     "42, 2, 5, 68, 73, 83, 67, 79"},
    {"entrada",
     {ENTRY_ANSWER,
      "#include \"aparelhos.h\"\nvoid entrada(Entrada *e, uint32_t rotina) {\n"
      "    Entrada nova = {(uint16_t)rotina, CODIGO, INTERRUPCAO, (uint16_t)(rotina / 65536)};\n    *e = nova;\n}\n"},
     "#include \"aparelhos.h\"\nvoid entrada(Entrada *e, uint32_t rotina) {\n"
     "    e->baixo = rotina;\n    e->seletor = CODIGO;\n    e->tipo = INTERRUPCAO;\n    e->alto = rotina;\n}\n",
     "1048640"},
    {"relogio",
     {CLOCK_ANSWER,
      "#include \"aparelhos.h\"\nvoid relogio(unsigned batidas, char *out) {\n    unsigned n = batidas / BATIDAS % 86400;\n"
      "    out[8] = 0;\n    for (int i = 6; i >= 0; i -= 3) {\n        unsigned p = i > 0 ? n % 60 : n;\n"
      "        out[i] = '0' + p / 10;\n        out[i + 1] = '0' + p % 10;\n        if (i > 0) { out[i - 1] = ':'; }\n        n /= 60;\n    }\n}\n"},
     "#include \"aparelhos.h\"\nvoid relogio(unsigned batidas, char *out) {\n"
     "    unsigned s = batidas / BATIDAS;\n    unsigned partes[3] = {s / 3600, s / 60 % 60, s % 60};\n"
     "    for (int i = 0; i < 3; i++) {\n        *out++ = '0' + partes[i] / 10;\n        *out++ = '0' + partes[i] % 10;\n"
     "        *out++ = i < 2 ? ':' : 0;\n    }\n}\n",
     "relogio(9000000)"},
    {"tecla",
     {KEY_ANSWER,
      "#include \"aparelhos.h\"\nchar tecla(int codigo, bool *shift) {\n    static const char letras[] = TECLADO;\n"
      "    switch (codigo) {\n    case SHIFT_ESQUERDO: case SHIFT_DIREITO: *shift = true; return 0;\n"
      "    case SHIFT_ESQUERDO | SOLTOU: case SHIFT_DIREITO | SOLTOU: *shift = false; return 0;\n    }\n"
      "    if (codigo >= TECLAS) { return 0; }\n    char c = letras[codigo];\n"
      "    if (*shift && c >= 'a' && c <= 'z') { c -= 32; }\n    return c == SEM_LETRA ? 0 : c;\n}\n"},
     "#include \"aparelhos.h\"\nchar tecla(int codigo, bool *shift) {\n    if (codigo & SOLTOU) { return 0; }\n"
     "    if (codigo == SHIFT_ESQUERDO || codigo == SHIFT_DIREITO) { *shift = true; return 0; }\n"
     "    if (codigo >= TECLAS) { return 0; }\n    char c = TECLADO[codigo];\n    if (c == SEM_LETRA) { return 0; }\n"
     "    return *shift && c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;\n}\n",
     "7, 42, 19, 147, 170, 30, 158, 20"},
    {"paginas",
     {PAGES_ANSWER,
      "#include \"memoria.h\"\nint paginas(const Regiao *regioes, int n) {\n    int soma = 0;\n"
      "    for (const Regiao *r = regioes; r < regioes + n; r++) {\n        int fim = (r->inicio + r->tamanho) & ~(PAGINA - 1);\n"
      "        int p = (r->inicio + PAGINA - 1) & ~(PAGINA - 1);\n"
      "        if (r->tipo == LIVRE && fim > p) { soma += (fim - p) / PAGINA; }\n    }\n    return soma;\n}\n"},
     "#include \"memoria.h\"\nint paginas(const Regiao *r, int n) {\n    int soma = 0;\n    for (int i = 0; i < n; i++) {\n"
     "        int a = (r[i].inicio + PAGINA - 1) / PAGINA, b = (r[i].inicio + r[i].tamanho) / PAGINA;\n"
     "        if (r[i].tipo == LIVRE) { soma += b - a; }\n    }\n    return soma;\n}\n",
     "1, 5000, 100, 1"},
    {"quadro",
     {FRAME_ANSWER,
      "#include \"memoria.h\"\nint quadro(uint8_t *mapa, int total) {\n    for (int b = 0; b * 8 < total; b++) {\n"
      "        if (mapa[b] == 0xFF) { continue; }\n        int i = 0;\n        while (mapa[b] & 1 << i) { i++; }\n"
      "        if (b * 8 + i >= total) { return -1; }\n        mapa[b] |= 1 << i;\n        return b * 8 + i;\n    }\n    return -1;\n}\n"},
     "#include \"memoria.h\"\nint quadro(uint8_t *mapa, int total) {\n    for (int i = 0; i < 48; i++) {\n"
     "        if (!(mapa[i / 8] & 1 << i % 8)) { mapa[i / 8] |= 1 << i % 8; return i; }\n    }\n    return -1;\n}\n",
     "4, 4, 0, 1, 2, 3"},
    {"kmalloc",
     {KMALLOC_ANSWER,
      "#include \"memoria.h\"\nstatic Cabecalho *depois(Cabecalho *c, int bytes) { return (Cabecalho *)((char *)c + 8 + bytes); }\n"
      "void *kmalloc(Cabecalho *primeiro, char *fim, int bytes) {\n    int n = bytes % 8 ? bytes + 8 - bytes % 8 : bytes;\n"
      "    for (Cabecalho *c = primeiro; (char *)c < fim; c = depois(c, c->tamanho)) {\n"
      "        if (!c->livre || c->tamanho < n) { continue; }\n        if (c->tamanho >= n + 16) {\n"
      "            Cabecalho *resto = depois(c, n);\n            resto->tamanho = c->tamanho - n - 8;\n            resto->livre = 1;\n            c->tamanho = n;\n        }\n"
      "        c->livre = 0;\n        return (char *)c + 8;\n    }\n    return 0;\n}\n"},
     "#include \"memoria.h\"\nvoid *kmalloc(Cabecalho *primeiro, char *fim, int bytes) {\n"
     "    for (Cabecalho *c = primeiro; (char *)c < fim; c = (Cabecalho *)((char *)(c + 1) + c->tamanho)) {\n"
     "        if (c->livre && c->tamanho >= bytes) { c->livre = 0; return c + 1; }\n    }\n    return 0;\n}\n",
     "2, 16, 24"},
    {"kfree",
     {KFREE_ANSWER,
      "#include \"memoria.h\"\nstatic Cabecalho *depois(Cabecalho *c) { return (Cabecalho *)((char *)c + 8 + c->tamanho); }\n"
      "void kfree(Cabecalho *primeiro, char *fim, void *p) {\n    if (!p) { return; }\n    Cabecalho *este = (Cabecalho *)((char *)p - 8);\n"
      "    este->livre = 1;\n    Cabecalho *antes = primeiro;\n    while (antes < este && depois(antes) != este) { antes = depois(antes); }\n"
      "    if ((char *)depois(este) < fim && depois(este)->livre) { este->tamanho += 8 + depois(este)->tamanho; }\n"
      "    if (antes < este && antes->livre) { antes->tamanho += 8 + este->tamanho; }\n}\n"},
     "#include \"memoria.h\"\nvoid kfree(Cabecalho *primeiro, char *fim, void *p) {\n    if (!p) { return; }\n"
     "    Cabecalho *c = (Cabecalho *)p - 1;\n    c->livre = 1;\n    Cabecalho *v = (Cabecalho *)((char *)p + c->tamanho);\n"
     "    if ((char *)v < fim && v->livre) { c->tamanho += 8 + v->tamanho; }\n}\n",
     "3, 2, 16, 8, 24, 1, 2"},
    {"prepara",
     {PREPARE_ANSWER,
      "#include \"tarefas.h\"\nuint32_t *prepara(uint32_t *topo, uint32_t rotina) {\n    uint32_t *p = topo - GUARDADOS - 3;\n"
      "    for (int i = 0; i < GUARDADOS; i++) { p[i] = 0; }\n    p[GUARDADOS] = rotina;\n    p[GUARDADOS + 1] = CODIGO;\n"
      "    p[GUARDADOS + 2] = LIGADAS;\n    return p;\n}\n"},
     "#include \"tarefas.h\"\nuint32_t *prepara(uint32_t *topo, uint32_t rotina) {\n    uint32_t *p = topo;\n"
     "    *--p = LIGADAS;\n    *--p = CODIGO;\n    *--p = rotina;\n    for (int i = 0; i < GUARDADOS; i++) { *--p = 0; }\n    return topo;\n}\n",
     "14, 1048640"},
    {"proxima",
     {NEXT_ANSWER,
      "#include \"tarefas.h\"\nstatic bool serve(const Tarefa *t, unsigned agora) {\n"
      "    return t->estado == PRONTA || (t->estado == DORMINDO && t->acorda <= agora);\n}\n"
      "int proxima(const Tarefa *tarefas, int n, int atual, unsigned agora) {\n    int i = atual;\n"
      "    do {\n        i = i + 1 < n ? i + 1 : 0;\n        if (serve(&tarefas[i], agora)) { return i; }\n    } while (i != atual);\n    return -1;\n}\n"},
     "#include \"tarefas.h\"\nint proxima(const Tarefa *t, int n, int atual, unsigned agora) {\n"
     "    for (int i = 0; i < n; i++) { if (t[i].estado == PRONTA || (t[i].estado == DORMINDO && t[i].acorda <= agora)) { return i; } }\n"
     "    return -1;\n}\n",
     "3, 0, 50, 0, 90, 0"},
    {"edita",
     {EDIT_ANSWER,
      "#include \"comandos.h\"\nint edita(char *linha, int n, int max, char c) {\n    char *fim = linha + n;\n"
      "    if (c != APAGA && n < max - 1) { *fim++ = c; }\n    else if (c == APAGA && fim > linha) { fim--; }\n"
      "    *fim = 0;\n    return (int)(fim - linha);\n}\n"},
     "#include \"comandos.h\"\nint edita(char *linha, int n, int max, char c) {\n    if (c == APAGA) { return n > 0 ? n - 1 : 0; }\n"
     "    if (n + 1 < max) { linha[n++] = c; linha[n] = 0; }\n    return n;\n}\n",
     "8, 3, 111, 105, 8"},
    {"separa",
     {SPLIT_ANSWER,
      "#include \"comandos.h\"\nint separa(char *linha, char **palavras, int max) {\n    int n = 0;\n    char antes = ' ';\n"
      "    for (int i = 0; linha[i] != 0; i++) {\n        char c = linha[i];\n"
      "        if (c == ' ') { linha[i] = 0; }\n        else if (antes == ' ') {\n            if (n == max) { return n; }\n"
      "            palavras[n++] = &linha[i];\n        }\n        antes = c;\n    }\n    return n;\n}\n"},
     "#include \"comandos.h\"\nint separa(char *linha, char **palavras, int max) {\n    int n = 0;\n    char antes = ' ';\n"
     "    for (int i = 0; linha[i] != 0; i++) {\n        if (linha[i] != ' ' && antes == ' ' && n < max) { palavras[n++] = &linha[i]; }\n"
     "        antes = linha[i];\n    }\n    return n;\n}\n",
     "8, 6, 101, 99, 111, 32, 111, 105"},
    {"executa",
     {RUN_ANSWER,
      "#include \"comandos.h\"\nbool executa(const Comando *tabela, int total, int n, char **palavras) {\n"
      "    for (const Comando *c = tabela; c < tabela + total; c++) {\n        int i = 0;\n"
      "        while (c->nome[i] == palavras[0][i]) {\n            if (c->nome[i] == 0) { c->roda(n, palavras); return true; }\n"
      "            i++;\n        }\n    }\n    return false;\n}\n"},
     "#include \"comandos.h\"\nbool executa(const Comando *tabela, int total, int n, char **palavras) {\n"
     "    for (int i = 0; i < total; i++) {\n        int k = 0;\n"
     "        while (palavras[0][k] != 0 && palavras[0][k] == tabela[i].nome[k]) { k++; }\n"
     "        if (palavras[0][k] == 0) { tabela[i].roda(n, palavras); return true; }\n    }\n    return false;\n}\n",
     "4, 1, 2"},
    {"mapeia",
     {MAP_ANSWER,
      "#include \"paginacao.h\"\nstatic bool liga(uint32_t *item) {\n    if (*item & PRESENTE) { return true; }\n"
      "    *item = nova();\n    if (*item) { *item += PRESENTE + ESCRITA; }\n    return *item != 0;\n}\n"
      "bool mapeia(uint32_t *diretorio, uint32_t endereco, uint32_t fisico, int opcoes) {\n"
      "    uint32_t pagina = endereco / 4096;\n    if (!liga(diretorio + pagina / ITENS)) { return false; }\n"
      "    abre(diretorio[pagina / ITENS])[pagina % ITENS] = fisico + opcoes + PRESENTE;\n    return true;\n}\n"},
     "#include \"paginacao.h\"\nbool mapeia(uint32_t *diretorio, uint32_t endereco, uint32_t fisico, int opcoes) {\n"
     "    uint32_t *item = &diretorio[endereco >> 22];\n    if ((*item & PRESENTE) == 0) {\n        uint32_t t = nova();\n"
     "        if (t == 0) { return false; }\n        *item = t | ESCRITA | PRESENTE;\n    }\n"
     "    abre(*item)[endereco >> 12 & 1023] = fisico | opcoes;\n    return true;\n}\n",
     "1, 4096, 4096, 2"},
    {"traduz",
     {TRANSLATE_ANSWER,
      "#include \"paginacao.h\"\nuint32_t traduz(uint32_t *diretorio, uint32_t endereco) {\n    uint32_t pagina = endereco / 4096;\n"
      "    uint32_t item = diretorio[pagina / ITENS];\n    if (item & PRESENTE) { item = abre(item)[pagina % ITENS]; }\n"
      "    return item & PRESENTE ? item / 4096 * 4096 + endereco % 4096 : SEM_PAGINA;\n}\n"},
     "#include \"paginacao.h\"\nuint32_t traduz(uint32_t *diretorio, uint32_t endereco) {\n"
     "    uint32_t item = diretorio[endereco >> 22];\n    if ((item & PRESENTE) == 0) { return SEM_PAGINA; }\n"
     "    item = abre(item)[endereco >> 12 & 1023];\n    if ((item & PRESENTE) == 0) { return SEM_PAGINA; }\n"
     "    return item & 0xFFFFF000;\n}\n",
     "4660, 1, 4096, 36867"},
    {"falta",
     {FAULT_ANSWER,
      "#include \"paginacao.h\"\nbool falta(uint32_t *diretorio, uint32_t endereco, int erro) {\n"
      "    if (erro & PRESENTE) { return false; }\n    if (endereco - HEAP_INICIO >= HEAP_FIM - HEAP_INICIO) { return false; }\n"
      "    uint32_t pagina = nova();\n    if (pagina == 0) { return false; }\n"
      "    return mapeia(diretorio, endereco & 0xFFFFF000, pagina, ESCRITA);\n}\n"},
     "#include \"paginacao.h\"\nbool falta(uint32_t *diretorio, uint32_t endereco, int erro) {\n"
     "    if ((erro & PRESENTE) != 0) { return false; }\n    uint32_t pagina = nova();\n"
     "    return pagina != 0 && mapeia(diretorio, endereco, pagina, ESCRITA);\n}\n",
     "0, 0, 1"},
    {"pedido",
     {REQUEST_ANSWER,
      "#include \"disco.h\"\nvoid pedido(Pedido *p, uint32_t setor, int quantos) {\n    p->baixo = setor % 256;\n    setor /= 256;\n"
      "    p->meio = setor % 256;\n    setor /= 256;\n    p->alto = setor % 256;\n    p->unidade = MODO_LBA + setor / 256;\n"
      "    p->quantos = quantos;\n    p->ordem = LER;\n}\n"},
     "#include \"disco.h\"\nvoid pedido(Pedido *p, uint32_t setor, int quantos) {\n    p->quantos = quantos;\n"
     "    p->baixo = setor;\n    p->meio = setor >> 8;\n    p->alto = setor >> 16;\n    p->unidade = setor >> 24;\n    p->ordem = LER;\n}\n",
     "0, 1"},
    {"carrega",
     {LOAD_ANSWER,
      "#include \"disco.h\"\nstatic void copia(char *para, const char *de, uint32_t n) { while (n-- > 0) { *para++ = *de++; } }\n"
      "static void zera(char *para, uint32_t n) { while (n-- > 0) { *para++ = 0; } }\n"
      "int carrega(const char *arquivo, const Segmento *s, int n, char *memoria) {\n    int prontos = 0;\n"
      "    for (; n > 0; n--, s++) {\n        if (s->tipo == CARREGAR) {\n"
      "            copia(memoria + s->endereco, arquivo + s->inicio, s->no_arquivo);\n"
      "            zera(memoria + s->endereco + s->no_arquivo, s->na_memoria - s->no_arquivo);\n            prontos++;\n        }\n    }\n"
      "    return prontos;\n}\n"},
     "#include \"disco.h\"\nint carrega(const char *arquivo, const Segmento *s, int n, char *memoria) {\n    int prontos = 0;\n"
     "    for (int i = 0; i < n; i++) {\n        if (s[i].tipo != CARREGAR) { continue; }\n"
     "        for (uint32_t k = 0; k < s[i].no_arquivo; k++) { memoria[s[i].endereco + k] = arquivo[s[i].inicio + k]; }\n"
     "        prontos++;\n    }\n    return prontos;\n}\n",
     "1, 1, 4, 10, 3, 8"},
};
