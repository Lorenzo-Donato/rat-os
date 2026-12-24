# RatOS

> *Todo byte tem uma história. Todo ponteiro leva a algum lugar.*

RatOS é um jogo educacional de programação em C ambientado dentro de um sistema operacional fictício, antigo e parcialmente corrompido, habitado por uma colônia de ratos digitais. Como operador da máquina, você escreve programas em um subconjunto de C17 para restaurar subsistemas e investigar falhas de memória.

**Onde o código roda?** A RatVM interpreta os programas da RatStudio e da Arena. No terminal do jogo, `gcc`, `cc` e `make` são atalhos de `build`. Eles não executam o GCC do computador nem geram um executável nativo. Por exemplo, C17 tem `long long`, mas a RatVM ainda não o aceita. Veja os [limites da RatVM e as diferenças para o GCC](docs/C17.md).

*Uma máquina obsoleta. Um sistema impossível. Uma colônia de ratos mantendo tudo vivo.*

![Boot do RatOS](docs/img/bios.jpg)
![Tela inicial](docs/img/title.jpg)
![R-07 ensinando na RatStudio](docs/img/tutorial.jpg)
![O relatório depois de uma solução correta](docs/img/explica.jpg)
![Terminal, memória do setor 7 e o corredor de dados](docs/img/desk.jpg)
![Uma batalha de colônias, com a linha que decidiu o passo do rato](docs/img/batalha.jpg)

## Estado atual: campanha dos Atos 1 a 9 e batalhas de colônias

A revisão para o beta está no [relatório de prontidão](BETA_READINESS.md). Veja também o [guia para iniciantes e a matriz da trilha](docs/TREINO.md).

### Começar a jogar

O boot termina na tela inicial: **Continuar**, **Novo jogo**, **Tutorial**, **Carregar jogo**, **Manual do Operador**, **Configurações** e **Sair**.

- **Saves:** seis espaços, cada um com nome, missões, fazenda e tempo de jogo. O jogo salva sozinho; código da missão, campanha, fazenda e projeto da Arena ficam juntos no save. O progresso de versões antigas vira um save na primeira vez que o jogo abre.
- **Tutorial:** um modo à parte, de uns cinco minutos, só com o essencial da RatStudio e da Arena. Cada passo espera você fazer de verdade, e R-07 reage ao erro que aconteceu. Nada do que se faz nele conta no jogo: nenhum save fica aberto. `Ctrl+H` esconde R-07; `Ctrl+Q` volta à tela inicial, e `ESC` pergunta antes. Dentro de um jogo, o comando `tutorial` salva e leva para lá.
- **Manual (F9):** abre por cima de qualquer tela, com busca: teclas, C em exemplos curtos, o que cada erro quer dizer e o que fazer quando travar. A visão **guiada**, que é a padrão, mostra os assuntos já apresentados em qualquer módulo e o da atividade atual; **Tab** abre a referência **completa**. Nada fica trancado: a busca da visão guiada avisa o que existe na completa, e na Arena o manual abre sempre completo.

### Por onde seguir: a rota

A linha do alto da mesa diz onde R-07 sugere continuar, e `rota` mostra a ordem inteira entre os módulos, com o motivo de cada etapa e o que já foi feito. Em resumo:

1. **Primeiros programas:** RatStudio (variáveis, laços, funções e vetores), alternada com os capítulos 1 a 4 da História e as funções básicas no treino da API.
2. **Memória:** ponteiros e `malloc` na RatStudio, cada um seguido dos capítulos do Rat Memories que o aprofundam.
3. **Estruturas de dados:** structs, filas e grafos na RatStudio, os capítulos 5 a 7 da História e os problemas fáceis do Catálogo.
4. **Padrões e colônias:** callbacks, padrões e ordenação, o fim da História, os problemas médios e o primeiro setor da conquista.
5. **O fundo da máquina:** alocadores, threads, RatKernel, os problemas difíceis e o resto da conquista.

É só uma sugestão. Qualquer etapa abre com Enter, em qualquer ordem, e a Arena não depende da rota. Quem diz à Academia que já programa bem recebe os fundamentos de C como opcionais. `dica` escreve a sugestão no terminal.

### RatStudio

No editor da RatStudio e em F2 da Arena, clique para posicionar o cursor, arraste para selecionar, use dois cliques para marcar uma palavra e role com a roda do mouse. Na Arena, F3 → 1 → L abre os acessos recentes à memória. V alterna as visualizações de tropas. Consulte os [controles do RatMonitor](docs/ARENA.md#investigar-um-turno).

Na mesa, digite `estudio`. São 120 missões, de variáveis, `main` e `return 0`, tipos primitivos (`char`, `int`, `double`, `sizeof`), desenhos com laços (escada, pirâmide, losango), funções e variáveis `static` até vetores 1D, matrizes 2D, ponteiros, aritmética de ponteiros, `malloc`/`calloc`/`free`, grades dinâmicas achatadas (`y*w+x`), BFS na grade, estruturas de dados (pilha, fila, tabela de espalhamento, lista encadeada, árvore, heap e grafos), ordenação (bolha, seleção, inserção, shell, merge, quick, contagem, baldes), memoização, bitwise (máscaras, flags, campos e bitsets), ponteiros para função e callbacks (tabelas de despacho, máquinas de estados, eventos, polimorfismo), C avançado (macros, `enum`, `union`, `void *`, strict aliasing, vetor flexível, funções variádicas), Data-Oriented Design (AoS, SoA e trabalho em lotes) e uma introdução a threads (`<threads.h>`, `thrd_join` e mutex). A primeira missão usa uma entrada. Nas demais são 48, metade delas gerada a partir do próprio texto. Há múltiplas soluções válidas com trade-offs diferentes (clareza, passos da VM e memória). Algumas etapas exigem uma técnica específica, como imprimir uma variável ou alocar memória. Quando a saída difere, o jogo mostra a primeira entrada que falhou. O painel de custo informa o pico de bytes alocados quando há uso do heap. Espaços a mais e a quebra de linha final não contam, a não ser nas missões de desenho, em que os espaços fazem parte da resposta. Gastar menos passos rende mais na fazenda, mas nunca reprova. O que falta em cada fase está no [roadmap](docs/ROADMAP.md).

Cada missão conhece os enganos mais comuns (acumulador que começa na quantidade, `maior` que começa em 0, uma volta a menos, limite incluído sem querer...). O programa é comparado com cada um deles em todas as entradas, então o diagnóstico depende do que o código faz, não de como foi escrito; um erro desconhecido não recebe diagnóstico inventado. A ajuda cresce: a conta no papel, uma pergunta, o que está acontecendo e, por fim, uma dica com código. Depois de passar, um relatório mostra o invariante, os valores pelos quais a variável principal passou, o custo e outro caminho possível.

| Tecla na RatStudio | Ação |
| --- | --- |
| F5 | roda a missão |
| Ctrl+E | explica: a ideia antes de rodar, a conta da entrada que falhou, ou por que a solução funciona |
| F6 | a trilha e o RatBrain, que sugere o próximo passo |
| F7 | visão de memória: pilha, heap e para onde cada ponteiro aponta |
| F8 | próxima etapa da trilha (missão ou campo da Arena) |
| PgUp / PgDn | anda passo a passo na execução |
| Ctrl+R | volta ao código inicial (Ctrl+Z desfaz) |

### Teclas em qualquer teclado

Em muitos notebooks, F1 a F12 mudam brilho e volume. Por isso todo atalho tem um par: **Ctrl+1 a Ctrl+9 valem por F1 a F9**, **Ctrl+Enter** roda, **Alt+← e Alt+→** valem por PgUp e PgDn e **Alt+Enter** é tela cheia. Em Configurações, "Teclas mostradas" troca os textos do jogo de `F5` para `^5` (Ctrl+5).

### O editor (RatStudio e Arena)

| Tecla | Ação |
| --- | --- |
| Tab | aceita a sugestão, ou indenta; Shift+Tab desindenta |
| Ctrl+Espaço | abre as sugestões |
| Alt+↑ / Alt+↓ | move a linha ou a seleção |
| Ctrl+D | duplica a linha |
| Ctrl+Shift+K | apaga a linha |
| F10 ou Ctrl+0 | modo foco: o editor ocupa a tela inteira; ESC volta |
| Alt+Shift+F | arruma a indentação; comentários viram linhas `//` que cabem na tela |
| Ctrl+K | comenta ou descomenta |
| Shift+setas, Ctrl+A | seleciona |
| Ctrl+C / X / V | copia, recorta, cola |
| Ctrl+Z / Ctrl+Y | desfaz, refaz |
| Ctrl+← / Ctrl+→ | anda por palavras |

Parênteses, chaves e aspas fecham sozinhos, e um erro de compilação aparece marcado na linha logo depois que você para de digitar. Dentro dos parênteses de uma chamada, a linha de baixo mostra a assinatura da função e o que ela faz enquanto você escreve os argumentos. Na RatStudio, a função pedida na missão fica destacada em âmbar no código.

### Base


- C17 + [raylib](https://www.raylib.com/) 6.2, build com CMake. A raylib é baixada automaticamente.
- A mesa e o manual ajustam a grade de 100 × 30 até 144 × 48 ao redimensionar a janela. A RatStudio também aceita 80 colunas e mantém o painel de ajuda com 40. A abertura, os menus, o tutorial e todas as telas da Arena acompanham a janela, incluindo o RatMonitor. Cada célula usa a fonte bitmap Terminus (8 × 16 pixels, OFL 1.1).
- Paleta oficial em índices, com variante de alto contraste.
- Efeito CRT opcional como pós-processamento: persistência do fósforo, brilho, scanlines, curvatura, vinheta e um leve tremor. Tem três intensidades (suave, normal, forte). Desligado, a tela mostra exatamente a mesma informação.
- Sequência de boot animada (BIOS, teste de memória, dispositivos, setor 7 falhando, logo) e uma primeira "mesa": terminal, memória do setor 7 se desfazendo e R-07 andando pelo corredor.
- Sons sintetizados na hora (bipes, cliques de tecla, alarme), sem arquivos de áudio.
- Português e inglês desde o primeiro texto.

### A trilha

Missões da RatStudio e campos da Arena formam uma sequência só, de 144 etapas. Cada etapa apresenta uma ideia nova: aprende-se na oficina (com a Lousa Viva do R-07 em `Ctrl+E`) e usa-se logo depois comandando um rato. F8 segue para a próxima, e F6 (na RatStudio) ou C (na Arena) mostra a trilha inteira. Nada fica trancado.

Os parâmetros e os textos voltam em vários atos, cada vez um passo adiante: a cópia (3), o texto que acaba em `'\0'` (4), por valor e por endereço, `char *`, `int **` e `char **` (5), textos e vetores que crescem no heap (6), `argc` e `argv` (7). O campo Os bilhetes do guia usa um `char **` como roteiro de um rato.

Os atos 7, 8 e 9 preparam para as batalhas. No 7, cada estrutura aparece numa missão e várias voltam num mapa: a pilha lembra o caminho de volta, a fila acha o caminho mais curto, e uma função de avaliação escolhe qual peça no chão vale o desvio. No 8, quatro lições mostram um padrão de projeto cada uma (Command, State, Observer e Strategy), sempre a partir do problema que ele resolve. No 9, nove missões ensinam a ordenar e a não refazer contas, o que a oficina das batalhas recompensa. O 10 apresenta threads em três missões: esperar, dividir o trabalho e proteger uma variável com um mutex. O 11 sai do jogo: cada missão é uma peça do [RatKernel](docs/KERNEL.md), um kernel que roda no QEMU.

### RatKernel

Termine as duas primeiras missões do ato 11 e digite `kernel` na mesa. Cada missão seguinte acrescenta algo que se vê: números, rolagem, pânico, relógio, teclado, memória, tarefas, comandos, paginação, disco. O jogo monta uma pasta com um kernel de 32 bits que usa as suas funções e copia o comando que o compila e o inicia no QEMU. Esse passo é seu, no terminal do computador, com clang, lld e QEMU instalados. O que instalar em cada sistema e as próximas etapas estão em [docs/KERNEL.md](docs/KERNEL.md).

### Rats: Arena

A Arena é o treino: a sua colônia sozinha contra o mapa, uma ideia por campo. (A Batalha, mais abaixo, é o jogo inteiro, contra outra colônia.) Na mesa, digite `arena`. Três ratos, um setor com migalhas, paredes e insetos. Você não move os ratos: escreve o programa em C que cada um roda a cada turno. F1 operações, F2 Worktree (arquivos e editor), F3 diagnóstico, F4 documentação. Detalhes, limites e próximos passos em [docs/ARENA.md](docs/ARENA.md).

O roadmap completo está em [docs/ROADMAP.md](docs/ROADMAP.md). O subconjunto de C que a RatVM aceita está em [docs/C17.md](docs/C17.md), e o que é validado automaticamente, em [docs/VALIDACAO.md](docs/VALIDACAO.md).

- **Ensaio (E):** dirija o rato com as setas; cada tecla mostra a chamada em C que faria o mesmo. Não conta como vitória.
- **Um turno de cada vez (F7):** compila se o texto mudou e anda um turno, sem sair do editor. O mapa fica ao lado do código.
- **Sozinha (M até "autônomo", ou Ctrl+P em qualquer tela):** os turnos seguem sem mais nenhuma tecla. O painel Controle diz se a partida está `PAUSADO`, `PASSO A PASSO` ou `AUTÔNOMO`; Espaço ou Ctrl+P pausa (o atalho fica à vista no canto de baixo das quatro telas), e `+` e `-` no F1 mudam o ritmo sem mudar o resultado.
- **Legenda (L em F1):** o que é cada símbolo e cada cor, ao lado do mapa.
- **Cores iguais no mapa e no código:** `move` claro, `gather` e `drop` âmbar, `attack` vermelho. As linhas que rodaram ganham uma barra, e a que agiu, uma seta.
- **Erros enquanto você escreve:** um instante depois de parar de digitar, a linha com erro é marcada.
- `Tab` escolhe o rato acompanhado no mapa, no código e no diagnóstico.

Nas missões da Arena, **D** em F1 alterna entre o objetivo, a dica e as funções da API usadas no exercício (nas dificuldades avançada e purista, sem a dica da missão). **Shift+R** repete com o código atual. **R** restaura o projeto inicial e guarda o anterior no histórico. No terminal, use `log` e `restore N` com o número mostrado. Em F4, digite uma função ou assunto para consultar a API. Veja o [guia de treino](docs/TREINO.md).

### Vistas de memória no RatMonitor

Abra **F3 → 1** e pressione **V** para alternar entre detalhes, vetor local, pilha e fila. Use ← e → para mudar de página, ↑ e ↓ para escolher o rato e 1 para voltar aos detalhes. A consulta mantém os dados intactos.

- **Vetor** exibe cada posição de `recall`, inclusive os zeros.
- **Pilha** segue a convenção da trilha. `shared(0)` guarda o tamanho e os dados começam na posição 1. O topo aparece primeiro.
- **Fila** interpreta `shared(0)` como início e `shared(1)` como fim exclusivo. Os dois índices contam a partir da posição 2. Com início 2 e fim 4, por exemplo, entram as posições 4 e 5 do mural.

Essas duas leituras do mural são opcionais. O monitor só verifica os limites dos índices. Cabe ao programa adotar a convenção indicada.

### Batalhas de colônias

Na mesa, digite `batalha` (ou tecle B na Arena). Duas colônias, o mesmo mapa espelhado, os mesmos recursos, e cada uma com o seu programa em C: ela constrói, recruta, pesquisa, colhe e luta pelo que o código decide.

**A run** é a partida principal, e nela se programa do começo ao fim. São cinco rodadas, e a colônia começa sabendo só andar, colher e erguer fazendas. A cada rodada o jogo para:

1. **Uma carta.** De três módulos sorteados (torres, oficina, feitiços, túneis, atlas...) você fica com um. Ele libera palavras novas da linguagem, e não faz nada até você escrever o código que as usa.
2. **Uma tarefa.** Uma regra nova aparece no mapa, em palavras: apertar só as marcas ímpares, em certa ordem, em certos turnos, todas juntas, desviar de uma chuva de telhas, ou usar na hora certa o módulo que você pegou. Passar a regra para C é com você. Resolver dá um selo (10 pontos) e bytes, e quem resolve primeiro ganha mais.
3. **Um ensaio (E).** Até 30 turnos numa cópia, que depois volta. Quantos por rodada, a dificuldade decide.

A rival tem as mesmas palavras, a mesma tarefa, e também escreve a cada rodada; a carta que ela pega aparece para você. Quem sai no meio continua de onde parou. **A conquista** é feita de runs: oito setores em fila, e a colônia leva adiante o que pesquisou.

**O modo livre** é a batalha com todas as palavras desde o começo, para testar um programa que joga sozinho. A liga e o código de outras pessoas ficam nele, e também a **bancada** (C): dois programas seus em até 64 mapas iguais, para saber se a mudança melhorou o código ou se foi sorte do mapa. Na run, a mesma tecla repete a última run terminada em outros mapas, com o código que você escreveu em cada rodada.

**A partida autônoma** é para escrever uma vez e assistir: no primeiro turno o programa é lacrado, e reage sozinho ao que o jogo avisa (`on_rat_lost`, `on_work_lost`, `on_nest_hit`, `on_hungry`, `on_enemy_spell`, `on_item_found`, `on_round_started`...). A tela acompanha o que acontece, e no fim F3 mostra os avisos que nenhuma função ouviu.

- **Peças no chão:** nos cantos do mapa, com quem morre e a cada rodada. São oito peças, de mochila a caderno. A oficina comum fabrica cinco; ventoinha, cantil e caderno não saem dela: aparecem como achado no mapa ou queda de quem morre em qualquer partida gerada, e o caderno também sai de uma receita híbrida com o núcleo de um corruptor onde as regras de campo valem. Cada rato veste uma e pega sozinho a de nota maior; a nota é a sua função `on_item(item, grade)`. Há névoa também para elas, e nem todo desvio paga.
- **Quatro materiais:** bytes, madeira, pedra e sucata, cada um de um lugar, e toda ação custa alguma coisa: material, fôlego, tempo ou passos.
- **Seis jeitos de vencer** no modo livre incluem força, monumento, conhecimento, economia, território e valor no limite. Na run, força ou valor, com os selos. Cinco vocações, oito classes e quatorze obras dão caminhos diferentes a cada um.
- **Oficina:** peças que os ratos vestem. Se o seu `on_craft` ordenar as partes, a peça sai melhor, e a ordenação certa depende de como elas chegam.
- **Rodadas:** de tempos em tempos o mapa muda para os dois lados (desabamento, seca, apagão, frio...). O jogo para, o editor marca em vermelho o que deixou de servir, e F6 leva à linha. O plano da rodada anterior raramente é o melhor da próxima.
- **Feitiços:** ratos parados em certo desenho deixam a colônia lançar um efeito, com um preço e um lado ruim que a rival pode aproveitar.
- **Pensar pouco compensa:** quanto menos passos por rato, mais carga para feitiços. Estruturas de dados não são cobradas: são um jeito de continuar jogando quando a rodada tira alguma coisa, e o painel sugere uma ideia para cada evento.
- **Dificuldade:** iniciante, intermediário, avançado e purista, ao criar o jogo ou em Configurações. Muda o quanto a rival erra e o quanto R-07 ajuda na RatStudio.
- Mapas de 12, 32 ou 64 células, gerados por seed; dez rivais, o seu próprio campeão ou o código de outra pessoa.
- **Pensar pouco compensa em dobro:** quem gasta menos passos age primeiro, e quem exagera esquenta e perde um turno. **Ofícios:** cada classe de rato faz algo que só ela faz.
- **Replay (H):** volta a qualquer turno com o código que rodou ali, mostra onde a partida virou e por quê, e R retoma a rodada com o código de agora. **Versões (V):** o código de hoje contra os de antes.
- **Aliado:** dois programas na mesma colônia. Na run, o aliado é do jogo: cuida da economia e dos módulos, e a tarefa continua sendo sua. **Liga (L):** o seu programa contra todos.
- `Z` muda o zoom, `F10` abre o mapa inteiro, `V` troca a visão.
- Ferramentas: testes em `tests/` (Ctrl+R), paradas em linhas (Ctrl+B), RatMonitor (F3: tropas, inventário, economia, tático, custo por função, eventos, ações perdidas com motivo e linha, ranking dos ratos), e na mesa `commit`, `log`, `diff`, `restore`, `test`, `export`, `import` e `desafiar`.

## Ecossistema no modo livre

O F3 mostra os componentes e o progresso de vitória no inventário e as espécies e colmeias visíveis no painel tático. As colmeias podem desenvolver dois dos cinco ramos genéticos. Em batalhas livres, cada rival aprende com o histórico do save. A Bancada conserva aberturas fixas para comparação. No F4, procure por `genes_at`, `opening`, `on_species`, `components`, `hybrid` e `recycle`. O exemplo [Sábia](tools/players/sabia.c) coordena fabricação e pesquisa. A [referência das regras e da API](docs/FRONTIER.md) inclui os custos e um roteiro de experimentação.

Para medir o mesmo confronto em duas versões, compile o alvo `balance`, consulte [o protocolo de simulação](docs/FRONTIER.md#campeonatos) e use `python3 tools/compare.py antes.csv depois.csv`. Custo sem coleta nem produção aparece como `N/A`. Consulte os [resultados e as limitações da validação](docs/VALIDACAO-ARENA.md).

## Rat Memories

Um módulo à parte, só de gerenciamento de memória em C: 111 exercícios em 16 capítulos, dos bytes e ponteiros a `malloc`, `free`, arenas, pools, buddy, as ideias do jemalloc e um alocador próprio, em cinco modalidades (aprender, prever, consertar, construir e otimizar), com inspetor de heap, depurador, um sandbox que compara seis alocadores e um laboratório que mede o jemalloc real no seu computador. Digite `memorias` no terminal; não é preciso avançar na campanha. Veja [docs/MEMORIAS.md](docs/MEMORIAS.md).

## Academia R-07, Modo História, Catálogo e RAT-FM

- **Academia R-07 (`guias` / tecla `G`):** check-in de familiaridade (terminal, editor de texto e programação), recomendação contextual (`dica`) e 10 módulos interativos com **Lousa Viva dos Ratinhos** (diagramas animados passo a passo de tipos primitivos, vetores 1D, matrizes 2D, ponteiros, pilha/heap, `malloc`/`calloc`/`free`, BFS, transparência **RatVM vs GCC/Clang** e trade-offs de engenharia), **Sandbox prático do editor** e guia completo de **RatVision, Pilha e Memória (`F7`, `F3`, `V`, `H`)** com tours ao vivo.
- **Modo História (`historia`):** *Crônicas do Setor 7* — campanha narrativa linear de 10 capítulos em 3 Atos com cutscenes, personagens (R-07, Keith, Corvo e Oráculo) e progressão dos primeiros comandos até Busca em Largura (BFS) completa e batalha de colônias. Os capítulos 6 a 9 ensinam ponteiros, structs, funções como valores e bits, e revelam esses assuntos no manual.
- **Treino da API (`treino-api`):** 111 exercícios curtos que cobrem todas as funções que os ratos podem chamar e todos os eventos `on_` que o jogo chama. Você escreve o programa, o F5 confere em 10 situações e o mapa mostra onde deu errado. Veja [como praticar](docs/TREINO.md#treino-da-api).
- **Catálogo Competitivo (`catalogo`):** 50 problemas clássicos de algoritmos (20 Fáceis, 20 Médios e 10 Difíceis, com tags e par de passos) e 10 conquistas puras, sem travar a trilha principal. Os enunciados são do RatOS; [de onde vem cada ideia](docs/CATALOGO.md).
- **Painéis redimensionáveis e saída segura:** toda tela com mais de um painel tem divisores arrastáveis, inspirados no Hyprland: um vizinho cresce, o outro encolhe e o resto fica no lugar. Os cantos movem os dois eixos, o botão direito arrasta de qualquer ponto do painel e dois cliques no divisor voltam ao tamanho original (`src/term/split.h`); confirmação ao pressionar `ESC` para evitar saídas acidentais.
- **Rádio procedural RAT-FM (`radio`, `Alt+N`, `Alt+P`, `Alt+M`):** síntese estéreo 44,1 kHz em callback dedicado de áudio com 10 faixas originais de Atmospheric/Liquid DnB e Jungle (146 a 176 BPM), quatro modos de escuta e exportação reproduzível em `scripts/export_ost.sh`. Veja a [arquitetura de áudio](docs/AUDIO-PIPELINE.md) e o [manifesto de proveniência](docs/AUDIO-PROVENANCE.md).

## Para jogadores: baixar e jogar

Baixe o arquivo do seu sistema na página de [Releases](../../releases). Não é preciso instalar CMake, Git, compilador, Visual Studio ou raylib: o jogo já traz tudo. O código C que você escreve na RatStudio e na Arena roda na **RatVM**, a máquina virtual embutida; ele nunca chega a um compilador do seu computador, não acessa seus arquivos nem a rede, e tem limite de passos.

| Arquivo | Para quê |
| --- | --- |
| `RatOS-X.Y.Z-windows-x64-setup.exe` | Windows 64 bits: instalador (por usuário, sem pedir administrador), com atalhos no Menu Iniciar e, se quiser, na Área de Trabalho |
| `RatOS-X.Y.Z-windows-x64-portable.zip` | Windows 64 bits: descompacte e rode `ratos.exe` |
| `RatOS-X.Y.Z-linux-x86_64.AppImage` | Linux 64 bits: `chmod +x` e execute |
| `RatOS-X.Y.Z-linux-x64-portable.tar.gz` | Linux 64 bits: descompacte e rode `./ratos` (`./install-desktop.sh` põe no menu) |
| `SHA256SUMS.txt` | somas de verificação |

Confira o download: `sha256sum -c SHA256SUMS.txt --ignore-missing` (Linux) ou `Get-FileHash arquivo -Algorithm SHA256` (Windows) e compare com o arquivo.

**Onde ficam seus saves, configurações e projetos**

| Sistema | Pasta |
| --- | --- |
| Windows | `%APPDATA%\RatOS` |
| Linux | `$XDG_CONFIG_HOME/ratos` (normalmente `~/.config/ratos`) |

Atualizar, reinstalar ou desinstalar **não apaga** essa pasta; para começar do zero, apague-a você mesmo. Para guardar tudo ao lado do jogo (pendrive), crie um arquivo vazio `portable.txt` junto do executável: o jogo passa a usar a pasta `data` ali. `--data PASTA` escolhe outra pasta numa execução.

Requisitos: Windows 10 ou mais novo (validado no runner `windows-latest`) ou Linux x86-64 com glibc 2.35+ (Ubuntu 22.04 ou mais novo), sessão gráfica (X11 ou Wayland com XWayland) e OpenGL 3.3. O instalador e o `.exe` não são assinados digitalmente, então o SmartScreen do Windows pode avisar na primeira execução.

`ratvm arquivo.c` (junto do jogo) roda um arquivo C na mesma VM, sem abrir a janela. O `memlab`, também junto do jogo, serve ao laboratório nativo do Rat Memories: só roda cargas próprias, nunca o seu código.

## Para desenvolvedores: compilar e rodar

Requisitos: CMake 3.20+, um compilador C17 (GCC, Clang ou MSVC), git e acesso à rede na primeira configuração (o CMake baixa a raylib 6.2; use `-DRATOS_USE_SYSTEM_RAYLIB=ON` para uma instalada).

**Linux** (Debian/Ubuntu):

```sh
sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build
cmake --build build -j
./build/ratos
```

**Windows** (Visual Studio 2022 com "Desenvolvimento para desktop com C++"):

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\ratos.exe
```

Testes unitários (não abrem janela): `ctest --test-dir build` (no Windows, acrescente `-C Release`).

Sem a raylib, sem rede e sem os pacotes de X11, dá para compilar e testar o núcleo, a RatVM (`ratvm`) e as ferramentas de balanceamento. Ficam de fora o executável `ratos` e o jemalloc do laboratório nativo:

```sh
cmake -S . -B build-headless -DRATOS_BUILD_GAME=OFF
cmake --build build-headless -j
ctest --test-dir build-headless
```

### Empacotar e distribuir

O `scripts/build-local.sh` (Linux) e o `scripts/build-local.ps1` (Windows) compilam, testam, empacotam, rodam o smoke test e gravam tudo em `dist/out`, com `SHA256SUMS.txt`. Precisam de Python 3; o instalador exige o [Inno Setup 6](https://jrsoftware.org/isdl.php) (sem ele o script avisa e segue) e o AppImage exige `curl` (ou `APPIMAGETOOL=`).

```sh
scripts/build-local.sh [--skip-tests] [--no-appimage]
powershell -File scripts\build-local.ps1 [-SkipTests] [-NoInstaller]
```

| Peça | Onde |
| --- | --- |
| versão (única fonte) | `project(RatOS VERSION x.y.z)` no `CMakeLists.txt`; vai para o jogo (`ratos --version`), o `.exe` (metadados) e o nome dos arquivos |
| layout portátil, `.zip`, `.tar.gz`, checksums | `scripts/package.py` |
| instalador | `packaging/windows/ratos.iss` (+ `ratos.rc.in`: ícone e versão do `.exe`) |
| AppImage, `.desktop`, menu | `packaging/linux/` |
| ícones | `tools/make_icons.py` gera `assets/icons/*` e `src/app/icon_data.h` (as saídas são versionadas) |
| smoke test dos pacotes | `scripts/smoke_test.py`, programas em `tests/smoke/` |
| `cmake --install build --prefix DIR` | instala `ratos`, `ratvm`, `memlab`, documentação e licenças |

GitHub Actions: o `ci.yml` roda o pacote completo (`package.yml`) a cada push e PR: build, `ctest`, roteiros de jogo sob xvfb, empacotamento, AppImage, instalador, e o smoke test de cada artefato, que compila e roda código de jogador (programa correto, laço infinito barrado pelo limite de passos, erro de sintaxe diagnosticado, `system()` recusada) a partir de outro diretório. No Windows o instalador é instalado, testado e desinstalado, conferindo que `%APPDATA%\RatOS` sobrevive. A janela do jogo só é testada de forma obrigatória no Linux (xvfb); os runners do Windows não têm GPU, então esse passo é "melhor esforço".

**Publicar uma versão:** aumente a versão no `CMakeLists.txt`, faça commit e `git tag vX.Y.Z && git push origin vX.Y.Z`. O `release.yml` recusa a tag se ela não bater com o `CMakeLists.txt`, gera os quatro arquivos e o `SHA256SUMS.txt` e os publica no GitHub Releases com notas automáticas.

## Controles

| Tecla | Ação |
| --- | --- |
| F1 | alterna português e inglês |
| F2 | liga ou desliga o efeito CRT (a intensidade fica em Configurações) |
| F3 | movimento reduzido (sem piscar, tremer ou cintilar) |
| F4 | alto contraste |
| Ctrl+F1..F4 | o mesmo, em qualquer tela (na Arena, F1..F4 trocam o espaço de trabalho) |
| F11 | tela cheia |
| F9 | Manual do Operador |
| ESC | volta uma tela; na mesa, vai para a tela inicial (o jogo só fecha em "Sair") |

No terminal: `ajuda`, `explain share()` (o cartão de uma função da API), `limpar`, `idioma`, `crt`, `boot`, `sobre`, `estudio`, `arena`, `manual`, `tutorial`, `menu`, `sair` (ou os equivalentes em inglês), e, sobre o projeto da Arena em `~/arena`: `ls`, `cd`, `pwd`, `tree`, `cat`, `mkdir`, `touch`, `rm [-r]`, `mv`, `edit`, `build`, `batalha`, `test`, `commit`, `log`, `diff`, `restore`, `export`, `import`, `desafiar`. ↑ e ↓ recuperam comandos, e Tab completa comandos e caminhos. Para consultar as últimas 512 linhas de saída, use PgUp/PgDn, Alt+←/→ ou a roda do mouse. Ctrl+End volta ao fim sem alterar o comando. F9 abre o manual. Busque “reparar uma torre” para experimentar a API em batalha.

## Opções de linha de comando

`--grid 80x30` fixa a grade compacta na RatStudio. Use `--grid 144x48` para testar a grade ampla. Roteiros e capturas com número fixo de quadros mantêm 100 × 30 por padrão.

`--version`, `--lang en`, `--no-crt`, `--crt 1|2|3`, `--crt-always` (não suaviza ao ler código), `--reduce-motion`, `--high-contrast`, `--no-audio`, `--no-save`, `--scene boot|title|desk|studio|arena|memories`, `--data PASTA` (preferências e saves em outra pasta).
Para testes automáticos e capturas: `--frames N --screenshot arquivo.png` roda N quadros com relógio fixo de 60 fps e salva o último; `--boot-time S` começa o boot em S segundos; `--field ID` abre a Arena num campo (`passo`, `curva`, ..., `migalhas`); `--workspace ops|code|diag|docs` e `--turns N` abrem a Arena num espaço de trabalho depois de N turnos; `--mission ID`, `--view mission|memory|campaign` e `--step N` abrem a RatStudio numa missão, numa visão e num passo da execução; `--dump-grid arquivo.txt` grava a tela como texto, sem mostrar a janela; `--title new|load|options` e `--tutorial N` abrem nessas telas.

`--script arquivo.txt` joga sozinho: aperta teclas de verdade (`key Ctrl+S`, `type texto`, `wait quadros`) e confere a tela (`expect texto`, `absent texto`, `until texto`). `slow N` digita em ritmo de gente. Com `--record ARQUIVO`, o jogo grava cada quadro (RGBA cru, 60 por segundo) e o som em `ARQUIVO.wav`; com um FIFO no lugar do arquivo, o ffmpeg faz o vídeo na hora. Os roteiros em `tests/play` vão do boot ao tutorial, aos saves, à Arena e à run, e `tests/play.sh build/ratos` roda todos.

## Organização

```text
src/
├── main.c              pipeline: cena → grade → textura → CRT → janela
├── app/                configurações, argumentos, teclas e roteiros de teste
├── core/i18n.*         todas as strings, PT e EN lado a lado
├── core/saves.*        os seis saves e a adoção do progresso antigo
├── core/tutorial.*     os passos do tutorial, como dados
├── core/handbook.*     as páginas do manual e a busca
├── core/buffer*.c      texto do editor: seleção, desfazer, operações de linha
├── core/complete.*     sugestões do editor
├── core/worktree.*     arquivos de projeto virtuais, caminhos seguros, salvamento atômico
├── core/campaign*.c    as missões: textos, entradas e respostas de referência
├── core/trail.*        a ordem das etapas: missões e campos da Arena
├── core/progress.*     o progresso do jogador, o mesmo para as duas telas
├── core/mission.*      confere o código do jogador e monta o contraexemplo
├── core/teaching*.*    o que R-07 ensina: a ideia, os enganos comuns, a conta no papel e o porquê
├── core/diff.*         compara saídas e diz o que difere
├── core/brain.*        RatBrain: domínio, erros recorrentes e sugestões
├── core/battles.*, conquest.*, league.*  o que está montado para a próxima batalha, a conquista e a liga
├── core/bench.*, matches.*  a bancada (duas versões em muitos mapas) e as últimas partidas
├── core/run_script.*   uma run terminada, guardada para ser repetida em outros mapas
├── core/history.*      versões de um projeto
├── core/difficulty.*   o que cada dificuldade muda
├── core/route.*        a ordem sugerida entre os módulos
├── core/farm.*         a fazenda: uma parcela por missão
├── memories/           Rat Memories: exercícios, avaliador, progresso, o sandbox de alocação e quem chama o memlab
├── memlab/             o laboratório nativo: um programa à parte, que mede alocadores reais
├── kernel/             a pasta do RatKernel: as peças do jogador, as que vêm prontas e a montagem
├── shell/              comandos de arquivos da mesa
├── vm/                 RatVM: subconjunto de C, vários arquivos, API do hospedeiro, mensagens PT e EN
├── arena/              Rats: Arena: regras determinísticas, API das tropas, setores
├── term/               grade de caracteres, UTF-8, paleta, fonte e renderizador
├── fx/                 efeito CRT (shaders) e sons sintetizados
└── scenes/             boot, tela inicial, mesa, RatStudio, Arena, Rat Memories; editor, manual e tutorial compartilhados
kernel/                 o RatKernel: boot, tela, serial e os scripts que o compilam
tests/                  testes unitários sem janela; tests/play, roteiros com teclas reais
third_party/jemalloc/   como o jemalloc do laboratório nativo é compilado
tools/runs.c            mede as runs: quem escreve uma vez contra quem escreve a cada rodada
tools/balance.c         mede as batalhas do modo livre; tools/players, os programas que jogam
tools/ratvm.c           RatVM na linha de comando (testes diferenciais)
tools/psf2c.py          converte fontes de console PSF em C
assets/fonts/OFL.txt    licença da fonte Terminus
```

Regra de arquitetura: a grade guarda só informação (glifo, cor da paleta, atributos). Efeitos visuais nunca mudam o conteúdo da grade.

## Licenças de terceiros

- [raylib](https://github.com/raysan5/raylib): zlib/libpng.
- Fonte Terminus, de Dimitar Toshkov Zhekov: SIL Open Font License 1.1 ([assets/fonts/OFL.txt](assets/fonts/OFL.txt)).

Os pacotes levam esses avisos em `licenses/`. O repositório ainda não tem um arquivo de licença próprio para o código do RatOS; o empacotamento inclui `LICENSE` ou `LICENSE.txt` assim que ele existir.
