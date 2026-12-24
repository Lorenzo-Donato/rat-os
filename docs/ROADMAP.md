# RatOS: roadmap

A revisão para o beta valida as 144 etapas (incluindo as 9 pontes pedagógicas intermediárias), a Lousa Viva dos Ratinhos, a recuperação de projetos e o diagnóstico de turnos com [tarefas de playtest](TREINO.md). Consulte a [validação local](VALIDACAO.md) e o [balanço de partidas](VALIDACAO-ARENA.md). As fases futuras abaixo continuam fora deste ciclo.

Resumo que acompanha o código. A versão completa, com o diagrama, fica no projeto. O subconjunto de C da RatVM está em [C17.md](C17.md), e a validação automatizada, em [VALIDACAO.md](VALIDACAO.md).

## Visão

RatOS é um jogo educacional de programação, automação e ciência da computação, no universo de *The Rats in the (seg)Fault*. Ratos digitais sobrevivem dentro de uma máquina decadente. O jogador aprende C, escreve código na RatStudio, executa na RatVM e constrói farms que funcionam de verdade.

Ciclo do jogo: **Aprender → Praticar → Construir → Implantar → Manter → Otimizar.**

Objetivo final: levar o jogador do primeiro programa até um sistema operacional próprio, com kernel educacional que pode rodar numa toolchain real e no QEMU.

## Decisões de arquitetura

- **C17 + raylib 6.2**, CMake, grade de caracteres. A simulação fica separada da renderização.
- **RatVM**: interpretador próprio de um subconjunto crescente de C17, com memória visível, limites de recursos e diagnósticos no estilo gcc. Documenta o modelo de máquina (char 8 bits, int 32 bits, ponteiros 32 bits, little-endian).
- **Testes diferenciais**: as missões rodam na RatVM e no gcc com `-fsanitize=address,undefined`, e as saídas precisam bater.
- **Validação semântica**: aceita estratégias equivalentes, usa casos alternativos, testes procedurais e adversariais, invariantes estruturais e verificações de memória. Exige uma técnica específica só quando ela é objetivo pedagógico explícito.
- **RatBrain**: registra domínio conceitual, pré-requisitos e erros recorrentes, e adapta a revisão.
- **Farm Engine**: instalações persistentes e interdependentes, automatizadas por código. A qualidade do código afeta a produção.
- **Economia computacional**: bytes, memória, ciclos, energia e processos.
- **Acessibilidade**: PT-BR e EN, teclado ABNT2, navegação por teclado, efeitos CRT configuráveis.

## Fases

| Fase | Entrega | Pronto quando |
| --- | --- | --- |
| F0 Fundação (concluída, PR 1) | grade, fonte, paleta, CRT opcional, boot, CI | compila em Linux e Windows; CRT liga e desliga |
| **F1 Fatia vertical** | configurações salvas, RatStudio mínima (editor, arquivos, compilar, executar), RatVM v0, uma missão do Ato 1 com farm persistente | o jogador escreve, roda, vê a memória e implanta uma farm que sobrevive a reinício |
| F2 RatVM e validação | validação semântica, diagnósticos no estilo gcc, testes diferenciais na CI | a missão aceita duas soluções diferentes e recusa uma errada com contraexemplo |
| F3 Primeira campanha (Atos 1–3) | fundamentos, automação, funções e modularização; RatBrain | alguém sem experiência termina o Ato 3 num playtest |
| F4 Memória (Atos 4–6) | arrays, ponteiros, heap; Memory & Algorithm Vision | cada erro de memória aparece como evento visual e explicado |
| F5 Estruturas e algoritmos (Atos 7–8) | listas, pilhas, filas, heaps, árvores, hash, grafos; busca, ordenação, recursão, complexidade | a RatVM desenha qualquer estrutura que o jogador montar |
| F6 Sistemas (Ato 11 em diante, [em andamento](#f6-ratkernel-checklist)) | arquitetura, administração, bootloader, kernel, QEMU | o jogador inicializa um kernel educacional no QEMU |
| F7 Sandbox e 1.0 | criação livre de farms, bibliotecas e serviços; acessibilidade completa; revisão PT/EN | versão 1.0 publicada |

## Elenco

O universo é o mesmo de *The Rats in the (seg)Fault*. R-07 e Keith podem aparecer. Os personagens anteriores (Bolt, Kira, Echo, Dra. Mira, Dr. Voss) podem ser reaproveitados ou adaptados para a realidade de dentro do computador.

## F1: checklist

- [x] Configurações salvas em arquivo (idioma, CRT, contraste, movimento, som)
- [x] Buffer do editor: UTF-8, quebra de linha com indentação, desfazer
- [x] RatVM v0: int, variáveis e escopo, if/else, while, for, return, printf com %d e %%, && || com curto-circuito, diagnósticos no formato gcc
- [x] RatStudio mínima: editor com rolagem e cursor, Ctrl+S, Ctrl+Z, F5 roda a missão
- [x] Missão 1 "Acordar o terminal": confere a saída, exige que o printf mostre uma variável (olhando o programa compilado, não o texto)
- [x] Fazenda: rodadas válidas geram unidades, código mais eficiente gera mais, salvo entre sessões
- [x] Visualizar a memória da execução (variáveis vivas, passo a passo com PgUp/PgDn) na RatStudio.
- [x] Implantar a farm como automação que roda sozinha depois de validada: produz no ritmo do melhor programa, mesmo com o jogo fechado, com teto de uma semana fora
- [ ] Playtest com alguém de fora

## F2: checklist

- [x] Avisos no estilo gcc: variável declarada e nunca lida; variável lida antes de receber valor
- [x] Mostrar os avisos no painel da RatStudio
- [x] Missão aceita duas soluções diferentes e recusa uma errada com contraexemplo: 48 entradas por missão: as primeiras escritas à mão, até 24 sorteadas com semente fixa e outras 24 com semente tirada do texto do jogador; um teste cobre isso em cada missão a partir da segunda (a primeira não tem entradas)
- [x] Regra anti-abuso da fazenda: cada missão recompensa 3 rodadas por dia; a automação rende a soma do melhor nível de cada uma
- [x] Testes diferenciais no ctest (Linux): `tests/c/*.c` na RatVM e no gcc com `-fsanitize=address,undefined`

## F3: checklist

- [x] Atos 1 a 3, com 9 missões: variáveis, condições, repetição, funções, módulos com cabeçalho e recursão
- [x] Textos das missões em PT e EN
- [x] RatBrain: domínio por conceito, erro mais comum, pergunta depois de 2 falhas seguidas, dica depois de 3 e revisão de um conceito anterior depois de 4. Sugere, nunca tranca
- [x] Pilha de chamadas na visão de memória (F7)
- [ ] Playtest: alguém sem experiência termina o Ato 3
- [x] Mensagens de erro da RatVM em inglês; um teste lê o código-fonte e recusa mensagem sem tradução

## F4: checklist

- [x] RatVM v2: vetores, `int *` e `int **`, aritmética de ponteiros, `malloc`, `calloc`, `free`, `sizeof`
- [x] Erros de memória detectados e explicados: NULL, fora do limite, variável de função que terminou, uso depois do `free`, `free` repetido ou inválido, leitura sem escrita, endereço sem dono e vazamento
- [x] Visão de memória (F7): endereços, alvo de cada ponteiro, blocos do heap, o que mudou no passo e barras para vetores
- [x] Atos 4 a 6, com 6 missões: vetores, ponteiros e heap
- [x] Marcar leituras sem valor com [?] e mostrar índice e intervalo para acessos fora do vetor com endereço conhecido
- [x] Estender a localização de erros a todos os campos de estruturas e matrizes
- [x] Booleanos com _Bool e stdbool.h, macros com até seis parâmetros e comparação com programas C17 gerados
- [x] RatVM v3: `char`, strings, structs, `enum`, `typedef`, `switch`, variáveis globais, vetores de mais de uma dimensão, operadores de bits e `#define` sem parâmetros
- [x] Missões que ensinam strings e structs: `apelido`, `recado`, `cracha`, `ficha` e `turma`

## F6, RatKernel: checklist

O jogador leva o próprio C até um kernel que inicia no QEMU. O desenho, a fronteira com a RatVM e o que cada etapa ensina estão em [KERNEL.md](KERNEL.md).

- [x] Etapa 1, tela: ato 11 com `celula`, `escreve` e `numero`; o comando `kernel` monta a pasta; o kernel inicia no QEMU com o código do jogador, e a CI confere o que ele deixou na tela
- [x] Etapa 2, rolagem e pânico: missões `rola` e `panico`; a tela rola quando enche, e `PANIC(motivo)` para o kernel e mostra arquivo e linha; a CI confere as duas telas no QEMU
- [x] Etapa 3, interrupções: missões `entrada`, `relogio` e `tecla`; o kernel monta a tabela, conta as batidas, mostra o que se digita e transforma um erro do processador em pânico; a CI digita no QEMU e confere a tela
- [x] Etapa 4, memória: missões `paginas`, `quadro`, `kmalloc` e `kfree`; o kernel lê o mapa do Multiboot, separa páginas e guarda num heap as linhas digitadas, com os cabeçalhos e as regras do capítulo 16 do Rat Memories
- [x] Etapa 5, tarefas: missões `prepara` e `proxima`; o relógio troca de tarefa 100 vezes por segundo, e três ratos correm no canto da tela, cada um com a sua pilha
- [x] Etapa 6, shell: missões `edita`, `separa` e `executa`; o kernel conversa por comandos (`ajuda`, `eco`, `notas`), e o jogador acrescenta os dele em `commands.c`
- [x] A pasta acompanha o jogo: o comando `kernel` atualiza os arquivos que o jogador não mudou e deixa os outros como estão
- [x] Paginação: missões `mapeia`, `traduz` e `falta`; o endereço 0 deixa de existir, o código vira só de leitura, e o heap tem 1 MiB de endereços que ganham memória quando alguém os toca
- [x] Etapa 7, bootloader: missões `pedido` e `carrega`; a pasta ganha uma imagem de disco com setor de boot e carregador próprios, e o kernel liga sem a ajuda do QEMU
- [ ] Decidir se o jogo pode chamar o compilador e o QEMU sozinho. Hoje ele só monta a pasta, porque o código do jogador nunca vai a um compilador por conta do jogo
- [x] Uma peça de cada vez: o kernel liga com `celula` e `escreve`, e cada missão seguinte muda algo que se vê; a CI inicia no QEMU o kernel com cada número de peças
- [ ] Playtest: alguém que terminou o ato 10 inicia o próprio kernel sem ajuda

## Primeira experiência: checklist

- [x] Tela inicial: continuar, novo jogo, carregar, manual, configurações e sair
- [x] Seis saves separados, com adoção do progresso de versões sem saves
- [x] Tutorial de 13 passos com R-07, num modo à parte: o essencial da RatStudio e da Arena, sem tocar em nenhum save
- [x] Manual do Operador (F9) com busca; um teste compila os exemplos de C das páginas
- [x] Editor: sugestões, seleção, área de transferência, mover e duplicar linhas, comentar, erro marcado enquanto se digita
- [x] Nada some na borda do editor: linha comprida continua embaixo, e o modo foco (F10 ou Ctrl+0) usa a tela inteira
- [x] Códigos iniciais com linhas curtas e comentários `//` em linha própria (um teste confere); o save só recebe a versão nova se o código não foi mexido
- [x] Todas as teclas F com alternativa em Ctrl, para notebooks
- [x] Roteiros que jogam com teclas reais na CI (Linux)
- [ ] Playtest do tutorial com alguém que nunca programou
- [x] Mouse nos editores com conversão da curvatura do CRT, clique, arraste, seleção de palavra e roda

## Trilha pedagógica e batalha interativa: checklist

- [x] Uma trilha de 144 etapas que alterna missões e campos da Arena, com pontes intermediárias suaves para tipos, vetores, matrizes 2D, ponteiros, heap dinâmico e BFS na grade
- [x] 7 campos curtos antes do setor 7, cada um com a solução ensinada verificada por teste
- [x] Ensaio com as setas, que escreve a chamada em C de cada tecla
- [x] Turno animado na ordem das regras: mordidas, passos, carga
- [x] Linhas executadas e linha da ação acesas no editor e na lente de código
- [x] Erro de compilação marcado enquanto se escreve
- [ ] Playtest da trilha com alguém que nunca programou

## P0, estabilidade e experiência fundamental: checklist

Implementado e coberto por testes automáticos:

- [x] Shell: caminhos a partir de `~`, histórico, Tab, sugestão para comando errado, `edit`
- [x] Saves: cada arquivo é gravado inteiro, selado com hash e com cópia `.bak`; apagar um save não deixa restos
- [x] Arena: um turno nunca roda uma versão antiga do projeto; o que não pôde ser salvo é avisado
- [x] RatVM: `break`, `continue`, `do/while`, `?:` e `puts`, conferidos contra o gcc
- [x] Validação pelo comportamento: técnica só é exigida quando é o objetivo, e é procurada no programa compilado
- [x] Retorno com linha que difere, espaços visíveis, contraexemplo e tipo do erro; certo separado de eficiente
- [x] RatBrain: repetir o mesmo programa não conta como domínio, nem como falha; ajuda em degraus
- [x] Contraste mínimo de 4,5:1 em toda cor de texto (7:1 no alto contraste)
- [x] Voltas de cada laço e variáveis no momento da ação
- [x] Passo a passo dentro do turno de um rato (F3, PgUp e PgDn): a linha e as variáveis de cada passo, até 150 por turno
- [x] RatVM: atribuição, `++` e `--` usados como valor, e lista com vírgula no `for`
- [x] Dicas pelo engano cometido em cada missão, em degraus: conta no papel, pergunta, explicação, código
- [x] Relatório depois da vitória: invariante, história da variável, custo e outro caminho
- [x] Acumuladores e invariantes ensinados nas missões e no manual

Implementado, mas só conferido à mão ou em captura de tela:

- [x] Três intensidades do efeito CRT e tamanho da letra e da janela

Parcial ou adiado:

- [x] Layout maior que 100×30: todas as telas ajustam a grade à janela, até 144×48, incluindo o RatMonitor, a preparação da partida, a bancada e as cartas da run

## P1, batalhas de colônias: checklist

- [x] Mapas 12, 32 e 64, gerados por seed e espelhados; câmera, zoom, minimapa, inspeção e visões
- [x] Instalações com custo, nível e manutenção; oito classes; recrutamento, pesquisa e produção por código
- [x] Falhas de programa como mecânica do mapa, opcional, fora do tutorial e da RatStudio
- [x] Dez rivais em C, com as mesmas regras, limites e névoa; uma erra de propósito
- [x] Relatório comparado, replay turno a turno e paradas configuráveis
- [x] Equilíbrio entre os cantos medido com o mesmo programa dos dois lados
- [ ] Playtest de uma batalha completa

## Rodadas e dificuldade: checklist

Implementado e coberto por testes automáticos:

- [x] Eventos que mudam o mapa dos dois lados, em três ritmos, sem fechar caminhos
- [x] Estalagem, tubulação e `dig`
- [x] Cinco feitiços por formação, com preço, efeito ruim e resposta da rival
- [x] Pensar pouco rende carga, e cada rodada sugere uma ideia de estrutura ou padrão (os contratos, que cobravam estruturas como uma prova, saíram)
- [x] Batalhas correm sozinhas e param na virada da rodada ou num erro
- [x] Ato 7: 25 missões sobre textos, listas de textos (`char **`), `argc`/`argv`, registros, uniões, strict aliasing, vetores flexíveis, estados em 2 bits, bitset, DFS, componentes, ordem topológica, BFS na grade (`labirinto`), Dijkstra, A*, árvore geradora, pilha, fila, tabela de espalhamento, lista, árvore e heap, e quatro lições na Arena que usam as ideias num mapa
- [x] Rivais antecipam entregas com pouco fôlego. O campeonato separa esperas de recusas e permite ensaios por duração.
- [x] Ato 8 com seis campos de padrões (Command, State, Observer, Strategy, tabela de estados e um papel por rato) e cinco oficinas de defesa, armadilhas, fôlego, logística e eventos de rodada
- [x] Valor da colônia: bytes parados valem metade, e o programa de exemplo deixou de vencer sozinho
- [x] Gravação de partidas em vídeo (`--record`), com som
- [x] Editor que mostra o que a rodada derrubou ou favoreceu; F6 leva à linha
- [x] Quatro dificuldades, na Arena e na RatStudio, guardadas no save
- [x] Manual: rodadas, feitiços, ideias por rodada, estruturas de dados e cinco padrões GoF; os exemplos compilam nos testes

Falta:

- [ ] Playtest do ritmo das rodadas e dos preços
- [x] Ordenação e memoização nas missões (Ato 9)
- [x] Grafos nas missões: `rede`, `ilhas` (componentes), `boot` (ordem topológica), `pesos`, `estrela` e `cabos` (árvore geradora mínima)
- [ ] Textos das lições e missões novas lidos por quem está aprendendo

## Ofícios, replay e versões: checklist

- [x] CRT mais suave enquanto há código na tela (opção em Configurações)
- [x] Ataques, tiros, obras, mortes e coleta animados em ASCII
- [x] Passos da RatVM como recurso: ordem de ação, calor e economia
- [x] Um ofício exclusivo por classe, e operários que aprendem outro
- [x] Batalhas contra versões anteriores do próprio código
- [x] Replay com curva, momentos, motivo, código da época e retomada da rodada
- [x] Rivais mais humanas: demoram a notar a rodada, e setores que cedem
- [x] Medição de equilíbrio repetível (`tools/balance.c`)
- [ ] Playtest

## Materiais e caminhos de vitória: checklist

- [x] Madeira, pedra e sucata, cada uma obtida de um jeito; obras com preço misto e desmonte
- [x] Fôlego: toda ação custa; estalagem, cozinha e clínica com funções diferentes
- [x] Atirador e pedreiro
- [x] Oficina com cinco peças, e `on_craft`: ordenar as partes melhora a peça
- [x] Arquivo: memória pedida e devolvida pelo programa, que dura entre turnos
- [x] Cinco vocações e seis jeitos de vencer
- [x] Rivais que colhem materiais, fabricam peças e erguem monumento pelas mesmas regras
- [x] Ato 9 da RatStudio: bolha, seleção, inserção, shell, merge, quick, contagem, baldes e memoização
- [x] O jogo explica as funções `on_` e a diferença entre Arena e Batalha; ajuda por palavra no editor
- [ ] Rivais que buscam cada vitória de propósito (o Oráculo já venceu pelo saber pontualmente, e a Muralha e a Engenheira buscam monumento em certas condições; falta um plano declarado por vitória)
- [x] Missões próprias para seleção (`selecao`) e baldes (`baldes`)
- [ ] Playtest: os preços saíram de simulação

## A run, programar durante a partida: checklist

- [x] Cinco rodadas, com parada obrigatória em cada virada
- [x] Dez módulos que liberam palavras da linguagem; três cartas por rodada
- [x] Seis tipos de tarefa, com a regra sorteada e contada só ao jogador
- [x] A rival escolhe cartas e escreve código pelas mesmas regras
- [x] Ensaio numa cópia da partida
- [x] Conquista feita de runs; a batalha antiga como modo livre
- [x] Run interrompida volta do ponto em que parou, com o replay
- [x] Medido: do intermediário para cima, escrever uma vez só perde quase sempre
- [x] Ações perdidas (F3, A): cada turno perdido com motivo, rato, turno e linha do código
- [x] Comentários dos arquivos da run em inglês
- [x] Mais tipos de tarefa (Dupla e Vigília), e uma que usa o módulo escolhido (Prova do módulo)
- [x] Aliado numa run (só as colônias do jogo; o programa de outra pessoa, não)
- [ ] Playtest: ninguém de fora jogou uma run ainda

## Enxergar antes de complicar: checklist

A ordem é esta de propósito: quanto mais imprevisível o mundo, melhores precisam ser as ferramentas para entendê-lo. Cada bloco é um PR.

- [x] Ações perdidas: motivo, rato, turno, função e linha; a pergunta de cada motivo; salto para a linha e para o replay; perdas por versão do código
- [x] RatMonitor: abas Tropas, Inventário, Economia, Tático, Profiler, Eventos, Perdas e Analytics, só com dados da simulação e só o que a colônia enxerga
- [x] Modo autônomo de ponta a ponta (escrever uma vez e assistir), com cinco eventos novos na API e a conta dos que ninguém ouviu; comentários da run em inglês; aliado na run
- [x] Evento de item encontrado (`on_item_found`)
- [x] Evento de descoberta de armadilha (`on_trap_found`)
- [x] Bancada: duas versões nas mesmas seeds, de 8 a 64 mapas, com a conta de quanto a sorte explicaria; histórico das últimas 40 partidas
- [x] Prêmios contra transporte, medido em `build/runs` (8 runs por rival, nível intermediário): para quem resolve as tarefas, transporte, obras e prêmios dão perto de um terço cada, em 12, 32 e 64. Nada foi mudado
- [x] Bancada para runs inteiras: o save guarda as duas últimas runs terminadas, com o código de cada rodada, e C no modo run as repete em outros mapas com as mesmas tarefas e cartas
- [x] Equipamento e espólio: peças no chão, queda de quem morre, três que a oficina comum não fabrica, nota escrita pelo jogador (`on_item`), troca entre ratos, lição de função de avaliação
- [x] Oficina com desarme, mochila e armadilha própria
- [x] Exercícios sobre os eventos que mudam o mapa: um para cada evento no treino da API (`drill_events.c`, `drill_rounds.c`)
- [ ] Decidir com gente jogando: o que se veste e o que há no ninho não conta no valor final da colônia

## P2, linguagem e ferramentas: checklist

- [x] RatVM v3 (ver F4), conferida contra o gcc e com programas estragados de propósito
- [x] Versões do projeto, importação e exportação, executor de `tests/`
- [x] Breakpoints (param no fim do turno) e custo por função
- [x] unsigned int de 32 bits, literais U, octal, deslocamentos compostos e formato %u
- [x] `union` com membros sobrepostos, `_Alignof` e `_Static_assert` com diagnóstico na compilação
- [x] Macros com parâmetros de aridade fixa, inclusive chamadas aninhadas
- [x] Reais finitos, callbacks locais e como parâmetros, argumentos e retornos de registro por valor, e `goto`

## Rat Memories: checklist

O módulo de gerenciamento de memória, à parte da campanha. O plano inteiro está em [MEMORIAS.md](MEMORIAS.md).

- [x] `realloc` na RatVM, com bytes e blocos vivos a cada passo
- [x] Capítulos 04 a 09 e 11: `malloc`, `calloc`, `realloc`, `free`, erros de memória e Arena Allocator
- [x] Memory Sandbox: seis alocadores, em modelos simplificados
- [x] Capítulos 01 a 03 e 10: bytes, pilha, ponteiros e alinhamento
- [x] Capítulos 12 e 13: pool, slab, pilha, lista livre e buddy
- [x] Capítulos 14 a 16: as ideias de jemalloc, mimalloc e TLSF, medições e um alocador próprio
- [x] Laboratório de execução nativa controlada, com o jemalloc real

## Manual progressivo: checklist

O conhecimento é descoberto aos poucos, mas nunca proibido. Os módulos só avisam qual atividade abriram (`knowledge_present`). O que foi praticado sai do progresso que cada um já guarda, então um save antigo chega com os assuntos certos. A tabela de assuntos e atividades está em `src/core/topics.c`.

- [x] Visão guiada e referência completa, alternadas com Tab
- [x] Assuntos revelados por qualquer módulo: RatStudio, Arena, Modo História, Catálogo e Rat Memories
- [x] Modo História ensina ponteiros (cap. 6), structs (cap. 7), funções como valores (cap. 8) e bits (cap. 9)
- [x] Estados: não apresentado, descoberto, praticado e consolidado (três atividades sem muitas falhas, ou todas, quando há menos)
- [x] Capítulos do Rat Memories como páginas do manual
- [x] Arena e treino da API sempre com o manual completo
- [ ] Estação de revisão: sugerir o que rever a partir dos erros recentes

## Rota sugerida entre os módulos: checklist

A trilha ordena missões e campos; a rota (`src/core/route.c`) diz quando sair dela e para onde. Ela não grava nada: lê o progresso que cada módulo já guarda. `tests/test_route.c` falha se uma missão, capítulo, exercício ou problema ficar fora da rota, ou se um módulo usar um assunto do manual antes de a RatStudio o ensinar.

- [x] Sugestão na mesa, no comando `dica` e na Academia (S)
- [x] A ordem inteira, com o motivo de cada etapa, no comando `rota` e na Academia (R)
- [x] Aviso ao concluir uma etapa
- [x] Fundamentos de C opcionais para quem já programa bem
- [ ] Ajustar a ordem com o que os playtests mostrarem

## P3, persistência e competição: checklist

- [x] Conquista: oito setores, com a colônia levando pesquisas e bytes
- [x] Código contra código: outro save, arquivo recebido e o próprio campeão
- [x] Dois programas na mesma colônia
- [x] Liga contra todos os adversários no mesmo mapa
- [x] Replay salvo em arquivo: Ctrl+J exporta a partida terminada e Ctrl+I a abre
- [ ] Batalhas rendendo bônus na fazenda
- [ ] Partida com duas pessoas ao mesmo tempo
- [ ] Integração com *The Rats in the (seg)Fault*

## Trilha paralela: Rats: Arena e Rat Worktree

Detalhes em [ARENA.md](ARENA.md).

- [x] RatVM v1: funções, protótipos, recursão, vários arquivos, `#include "x.h"`, erros de ligação, API do hospedeiro
- [x] Worktree: arquivos virtuais, caminhos seguros, limites, salvamento atômico com `.bak`
- [x] Simulação determinística 12×12: movimento, coleta, entrega, mordidas, névoa, conflitos com prioridade giratória
- [x] API das tropas, memória entre turnos, eventos (`on_*`), orçamento de passos por rato
- [x] Espaços F1 Operações, F2 Worktree, F3 RatMonitor, F4 Documentação; modos manual, semiautomático e autônomo
- [x] Shell da mesa sobre o projeto (`ls`, `cd`, `tree`, `cat`, `mkdir`, `touch`, `rm`, `mv`, `build`)
- [x] Setor 7 com progressão verificada por teste (exemplo 0, TODO 12/15, desvio vence)
- [x] Replay navegável (H) e comparação com a partida anterior
- [x] Passo a passo por rato (o `trace` da RatVM no F3)
- [x] Classes de tropas, mapas gerados, adversários com estratégia
- [x] Snapshots, importação e exportação da Worktree; executor de `tests/`
- [x] Código contra código e mapas procedurais
- [ ] Survival, Resource Wars, Optimization Trials
- [ ] Núcleo compartilhado com *The Rats in the (seg)Fault* (ver viabilidade em ARENA.md)

## Notas da fatia vertical

- O acervo e os códigos iniciais das missões ainda estão só em português; a interface e os textos das missões têm PT e EN.
