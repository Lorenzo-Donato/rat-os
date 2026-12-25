#ifndef RATOS_KERNEL_TEST_PARTS_H
#define RATOS_KERNEL_TEST_PARTS_H

/* A player's answers to the missions of act 11, in the order of
 * kernel/parts.h: the unit tests and kernel_export build a RatKernel
 * with them. */
#define CELL_ANSWER "#include \"video.h\"\nuint16_t celula(char c, int cor) { return cor << 8 | (unsigned char)c; }\n"
#define WRITE_ANSWER "#include \"video.h\"\nint escreve(uint16_t *tela, int pos, const char *s, int cor) {\n" \
    "    for (int i = 0; s[i] != 0 && pos < COLUNAS * LINHAS; i++) {\n" \
    "        if (s[i] == '\\n') { pos = (pos / COLUNAS + 1) * COLUNAS; }\n" \
    "        else { tela[pos++] = celula(s[i], cor); }\n    }\n    return pos;\n}\n"
#define NUMBER_ANSWER "#include \"video.h\"\nvoid numero(unsigned n, int base, char *out) {\n" \
    "    char t[32];\n    int k = 0;\n    do { t[k++] = \"0123456789ABCDEF\"[n % base]; n /= base; } while (n > 0);\n" \
    "    while (k > 0) { *out++ = t[--k]; }\n    *out = 0;\n}\n"
#define SCROLL_ANSWER "#include \"video.h\"\nvoid rola(uint16_t *tela, int cor) {\n" \
    "    int fim = COLUNAS * (LINHAS - 1);\n    for (int i = 0; i < fim; i++) { tela[i] = tela[i + COLUNAS]; }\n" \
    "    for (int x = 0; x < COLUNAS; x++) { tela[fim + x] = celula(' ', cor); }\n}\n"
#define PANIC_ANSWER "#include \"video.h\"\n" \
    "void panico(uint16_t *tela, const char *motivo, const char *arquivo, int linha) {\n" \
    "    char texto[33];\n    for (int i = 0; i < COLUNAS * LINHAS; i++) { tela[i] = celula(' ', PANICO); }\n" \
    "    int pos = escreve(tela, 0, motivo, PANICO);\n    pos = escreve(tela, pos, \"\\n\", PANICO);\n" \
    "    pos = escreve(tela, pos, arquivo, PANICO);\n    pos = escreve(tela, pos, \":\", PANICO);\n" \
    "    numero(linha, 10, texto);\n    escreve(tela, pos, texto, PANICO);\n}\n"
#define ENTRY_ANSWER "#include \"aparelhos.h\"\nvoid entrada(Entrada *e, uint32_t rotina) {\n" \
    "    e->baixo = rotina & 0xFFFF;\n    e->seletor = CODIGO;\n    e->tipo = INTERRUPCAO;\n    e->alto = rotina >> 16;\n}\n"
#define CLOCK_ANSWER "#include \"aparelhos.h\"\nvoid relogio(unsigned batidas, char *out) {\n" \
    "    unsigned s = batidas / BATIDAS;\n    unsigned partes[3] = {s / 3600 % 24, s / 60 % 60, s % 60};\n" \
    "    for (int i = 0; i < 3; i++) {\n        *out++ = '0' + partes[i] / 10;\n        *out++ = '0' + partes[i] % 10;\n" \
    "        *out++ = i < 2 ? ':' : 0;\n    }\n}\n"
#define KEY_ANSWER "#include \"aparelhos.h\"\nchar tecla(int codigo, bool *shift) {\n" \
    "    bool soltou = codigo & SOLTOU;\n    codigo &= ~SOLTOU;\n" \
    "    if (codigo == SHIFT_ESQUERDO || codigo == SHIFT_DIREITO) { *shift = !soltou; return 0; }\n" \
    "    if (soltou || codigo >= TECLAS) { return 0; }\n    char c = TECLADO[codigo];\n    if (c == SEM_LETRA) { return 0; }\n" \
    "    return *shift && c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;\n}\n"
#define PAGES_ANSWER "#include \"memoria.h\"\nint paginas(const Regiao *regioes, int n) {\n    int soma = 0;\n" \
    "    for (int i = 0; i < n; i++) {\n        uint32_t primeira = (regioes[i].inicio + PAGINA - 1) / PAGINA;\n" \
    "        uint32_t depois = (regioes[i].inicio + regioes[i].tamanho) / PAGINA;\n" \
    "        if (regioes[i].tipo == LIVRE && depois > primeira) { soma += depois - primeira; }\n    }\n    return soma;\n}\n"
#define FRAME_ANSWER "#include \"memoria.h\"\nint quadro(uint8_t *mapa, int total) {\n" \
    "    for (int i = 0; i < total; i++) {\n        if ((mapa[i / 8] >> i % 8 & 1) == 0) {\n" \
    "            mapa[i / 8] |= 1 << i % 8;\n            return i;\n        }\n    }\n    return -1;\n}\n"
#define KMALLOC_ANSWER "#include \"memoria.h\"\nvoid *kmalloc(Cabecalho *primeiro, char *fim, int bytes) {\n" \
    "    bytes = (bytes + 7) / 8 * 8;\n    Cabecalho *c = primeiro;\n    while ((char *)c < fim) {\n" \
    "        if (c->livre && c->tamanho >= bytes) {\n            int sobra = c->tamanho - bytes;\n            if (sobra >= 16) {\n" \
    "                Cabecalho *novo = (Cabecalho *)((char *)(c + 1) + bytes);\n" \
    "                novo->tamanho = sobra - 8;\n                novo->livre = 1;\n                c->tamanho = bytes;\n            }\n" \
    "            c->livre = 0;\n            return c + 1;\n        }\n" \
    "        c = (Cabecalho *)((char *)(c + 1) + c->tamanho);\n    }\n    return 0;\n}\n"
#define KFREE_ANSWER "#include \"memoria.h\"\nvoid kfree(Cabecalho *primeiro, char *fim, void *p) {\n" \
    "    if (p == 0) { return; }\n    ((Cabecalho *)p - 1)->livre = 1;\n    Cabecalho *c = primeiro;\n    while ((char *)c < fim) {\n" \
    "        Cabecalho *vizinho = (Cabecalho *)((char *)(c + 1) + c->tamanho);\n" \
    "        if (c->livre && (char *)vizinho < fim && vizinho->livre) {\n            c->tamanho += 8 + vizinho->tamanho;\n" \
    "        } else {\n            c = vizinho;\n        }\n    }\n}\n"
#define PREPARE_ANSWER "#include \"tarefas.h\"\nuint32_t *prepara(uint32_t *topo, uint32_t rotina) {\n" \
    "    *--topo = LIGADAS;\n    *--topo = CODIGO;\n    *--topo = rotina;\n" \
    "    for (int i = 0; i < GUARDADOS; i++) { *--topo = 0; }\n    return topo;\n}\n"
#define NEXT_ANSWER "#include \"tarefas.h\"\nint proxima(const Tarefa *tarefas, int n, int atual, unsigned agora) {\n" \
    "    for (int k = 1; k <= n; k++) {\n        int i = (atual + k) % n;\n" \
    "        bool acordou = tarefas[i].estado == DORMINDO && tarefas[i].acorda <= agora;\n" \
    "        if (tarefas[i].estado == PRONTA || acordou) { return i; }\n    }\n    return -1;\n}\n"
#define EDIT_ANSWER "#include \"comandos.h\"\nint edita(char *linha, int n, int max, char c) {\n" \
    "    if (c == APAGA) {\n        if (n > 0) { n--; }\n    } else if (n + 1 < max) {\n        linha[n++] = c;\n    }\n" \
    "    linha[n] = 0;\n    return n;\n}\n"
#define SPLIT_ANSWER "#include \"comandos.h\"\nint separa(char *linha, char **palavras, int max) {\n    int n = 0;\n" \
    "    while (n < max) {\n        while (*linha == ' ') { linha++; }\n        if (*linha == 0) { break; }\n" \
    "        palavras[n++] = linha;\n        while (*linha != 0 && *linha != ' ') { linha++; }\n" \
    "        if (*linha == ' ') { *linha++ = 0; }\n    }\n    return n;\n}\n"
#define RUN_ANSWER "#include \"comandos.h\"\nstatic bool iguais(const char *a, const char *b) {\n" \
    "    while (*a != 0 && *a == *b) { a++; b++; }\n    return *a == *b;\n}\n" \
    "bool executa(const Comando *tabela, int total, int n, char **palavras) {\n" \
    "    for (int i = 0; i < total; i++) {\n        if (iguais(tabela[i].nome, palavras[0])) {\n" \
    "            tabela[i].roda(n, palavras);\n            return true;\n        }\n    }\n    return false;\n}\n"
#define MAP_ANSWER "#include \"paginacao.h\"\nbool mapeia(uint32_t *diretorio, uint32_t endereco, uint32_t fisico, int opcoes) {\n" \
    "    uint32_t *item = &diretorio[endereco >> 22];\n    if ((*item & PRESENTE) == 0) {\n        uint32_t tabela = nova();\n" \
    "        if (tabela == 0) { return false; }\n        *item = tabela | ESCRITA | PRESENTE;\n    }\n" \
    "    abre(*item)[endereco >> 12 & 1023] = fisico | opcoes | PRESENTE;\n    return true;\n}\n"
#define TRANSLATE_ANSWER "#include \"paginacao.h\"\nuint32_t traduz(uint32_t *diretorio, uint32_t endereco) {\n" \
    "    uint32_t item = diretorio[endereco >> 22];\n    if ((item & PRESENTE) == 0) { return SEM_PAGINA; }\n" \
    "    item = abre(item)[endereco >> 12 & 1023];\n    if ((item & PRESENTE) == 0) { return SEM_PAGINA; }\n" \
    "    return (item & 0xFFFFF000) | (endereco & 0xFFF);\n}\n"
#define FAULT_ANSWER "#include \"paginacao.h\"\nbool falta(uint32_t *diretorio, uint32_t endereco, int erro) {\n" \
    "    if ((erro & PRESENTE) != 0 || endereco < HEAP_INICIO || endereco >= HEAP_FIM) { return false; }\n" \
    "    uint32_t pagina = nova();\n    return pagina != 0 && mapeia(diretorio, endereco, pagina, ESCRITA);\n}\n"
#define REQUEST_ANSWER "#include \"disco.h\"\nvoid pedido(Pedido *p, uint32_t setor, int quantos) {\n" \
    "    p->quantos = quantos;\n    p->baixo = setor & 0xFF;\n    p->meio = setor >> 8 & 0xFF;\n    p->alto = setor >> 16 & 0xFF;\n" \
    "    p->unidade = MODO_LBA | (setor >> 24 & 0x0F);\n    p->ordem = LER;\n}\n"
#define LOAD_ANSWER "#include \"disco.h\"\nint carrega(const char *arquivo, const Segmento *segmentos, int n, char *memoria) {\n" \
    "    int prontos = 0;\n    for (int i = 0; i < n; i++) {\n        const Segmento *s = &segmentos[i];\n" \
    "        if (s->tipo != CARREGAR) { continue; }\n        for (uint32_t k = 0; k < s->na_memoria; k++) {\n" \
    "            memoria[s->endereco + k] = k < s->no_arquivo ? arquivo[s->inicio + k] : 0;\n        }\n" \
    "        prontos++;\n    }\n    return prontos;\n}\n"
#define KERNEL_ANSWERS \
    {CELL_ANSWER, WRITE_ANSWER, NUMBER_ANSWER, SCROLL_ANSWER, PANIC_ANSWER, ENTRY_ANSWER, CLOCK_ANSWER, KEY_ANSWER, \
     PAGES_ANSWER, FRAME_ANSWER, KMALLOC_ANSWER, KFREE_ANSWER, PREPARE_ANSWER, NEXT_ANSWER, \
    EDIT_ANSWER, SPLIT_ANSWER, RUN_ANSWER, \
    MAP_ANSWER, TRANSLATE_ANSWER, FAULT_ANSWER, REQUEST_ANSWER, LOAD_ANSWER}

#endif
