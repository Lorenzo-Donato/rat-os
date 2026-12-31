# Arquitetura

O RatOS é um programa em C17 com três partes que se conhecem pouco: um **núcleo sem janela**, com as regras, a RatVM e o conteúdo; uma **camada de apresentação**, com raylib, telas e som; e **programas à parte**, para o que não deve rodar dentro do jogo. Este documento mostra como elas se ligam. O motivo de cada escolha está nos [ADRs](adr/README.md).

- [Visão geral](#visão-geral)
- [Módulos e dependências](#módulos-e-dependências)
- [Um quadro na tela](#um-quadro-na-tela)
- [Do código do jogador ao resultado](#do-código-do-jogador-ao-resultado)
- [Um turno da Arena](#um-turno-da-arena)
- [Progresso e sugestões](#progresso-e-sugestões)
- [Gravação dos saves](#gravação-dos-saves)
- [O RatKernel](#o-ratkernel)
- [Integração contínua e publicação](#integração-contínua-e-publicação)
- [Onde fica cada coisa](#onde-fica-cada-coisa)

## Visão geral

```mermaid
flowchart LR
    jogador([Jogador])
    subgraph pc[Computador do jogador]
        subgraph ratos[ratos, o jogo]
            telas[Telas, CRT e som]
            nucleo[Núcleo: regras e conteúdo]
            ratvm[RatVM]
            telas --> nucleo --> ratvm
        end
        saves[(Pasta de saves)]
        memlab[memlab: alocadores reais]
        pasta[(Pasta ratkernel-N)]
        qemu[clang, lld e QEMU]
    end
    jogador -->|teclas, mouse e código C| telas
    nucleo <--> saves
    nucleo -->|inicia e lê a saída| memlab
    nucleo -->|escreve os fontes| pasta
    jogador -->|compila e inicia| qemu
    pasta --> qemu
```

O código que o jogador escreve só é executado pela RatVM. O `memlab` mede cargas próprias, e quem compila o kernel é o jogador, fora do jogo.

## Módulos e dependências

As setas são os `#include` entre as pastas de `src/`. Elas descem: só `app` e `scenes` ainda se conhecem dos dois lados, uma dívida registrada no [ADR 0015](adr/0015-dependencias-entre-modulos.md). Para o desenho caber, ele omite as setas para `core`, que todos usam, e as de `scenes`, que conhece todos os módulos abaixo dela.

```mermaid
flowchart TD
    main[main.c]
    subgraph janela[Com janela e raylib: executável ratos]
        scenes[scenes: telas]
        app[app: janela, teclas, roteiros]
        fx[fx: CRT e som]
        render[term/render]
    end
    subgraph semjanela[Sem janela: biblioteca ratos_core]
        shell[shell: arquivos da mesa]
        kernel[kernel: monta a pasta]
        guide[guide: manual, trilha e rota]
        battle[battle: em torno das batalhas]
        progress[progress: o que o jogador já fez]
        story[story: Modo História]
        memories[memories: Rat Memories]
        arena[arena: simulação e API]
        core[core: base, saves, missões e Catálogo]
        term[term: grade, fonte, paleta]
        vm[vm: RatVM]
    end
    main --> scenes & app & guide
    scenes --> shell & guide & kernel
    scenes <-.-> app
    app --> fx & render
    app -->|só save_files.h| progress
    render --> term
    shell --> battle
    guide --> battle
    battle --> progress
    progress --> story & memories
    story --> arena
    arena & memories & kernel & fx --> core
    core --> term & vm
    vm -->|só i18n.h| core
```

| Regra | Como se garante hoje |
| --- | --- |
| A raylib só aparece em `main.c`, `app/`, `fx/`, `scenes/` e `term/render.*` | `ratos_core` compila sem ela, e a CI faz isso sem rede; teste `architecture` |
| O núcleo não inclui `app/`, `fx/` nem `scenes/` | teste `architecture` |
| `core/` não conhece `arena/`, `memories/` nem os módulos acima deles | teste `architecture` |
| `vm/` só conhece `core/i18n.h` | teste `architecture` |
| `memlab/` só conhece `memories/native_names.h` | é um executável separado, sem ligação com `ratos_core`; teste `architecture` |
| Uma função nova tem no máximo 15 caminhos | teste `architecture` ([ADR 0016](adr/0016-limite-de-complexidade.md)) |

## Um quadro na tela

Uma tela não desenha pixels: ela escreve células em uma grade. O CRT vem depois e só enfeita.

```mermaid
flowchart LR
    entrada[Teclas, mouse ou roteiro] --> update[update da tela atual]
    update --> draw[draw da tela atual]
    draw --> grade[Grid: glifo, cor e atributos]
    grade --> textura[TermRenderer: textura nítida]
    textura --> crt{CRT ligado?}
    crt -->|sim| efeito[persistência, brilho, scanlines, curvatura]
    crt -->|não| saida[Janela]
    efeito --> saida
    grade -.->|expect e --dump-grid| testes[Testes]
```

Cada tela é uma linha na tabela `scenes[]` de `main.c`, com as funções `enter`, `update`, `draw` e `leave`. Como a grade guarda toda a informação, os roteiros de teste leem a grade, e não a imagem. Veja o [ADR 0002](adr/0002-grade-de-caracteres.md).

## Do código do jogador ao resultado

```mermaid
sequenceDiagram
    actor J as Jogador
    participant E as RatStudio
    participant M as mission
    participant V as RatVM
    J->>E: escreve e aperta F5
    E->>M: código da missão
    M->>V: vm_compile
    alt não compila
        V-->>M: arquivo, linha e mensagem
    else compila
        loop para cada entrada
            M->>V: roda main com um limite de passos
            V-->>M: saída, passos, memória ou erro
            M->>M: compara com a referência
        end
        M->>M: confere a técnica no programa compilado
    end
    M-->>E: aprovado, ou a primeira entrada que falhou
    E-->>J: diagnóstico, custo e passo a passo da memória
```

A Arena usa a mesma máquina de outro jeito: compila o projeto inteiro uma vez e chama uma função por rato a cada turno. Veja o [ADR 0003](adr/0003-ratvm.md) e o [ADR 0005](adr/0005-avaliacao-pelo-comportamento.md).

## Um turno da Arena

O programa só decide. Quem muda o mundo é `arena_resolve_turn`, que recebe as intenções de todos e não sabe de onde vieram.

```mermaid
sequenceDiagram
    participant S as Tela da Arena
    participant M as match
    participant B as bot
    participant V as RatVM
    participant A as arena
    S->>M: match_play_turn
    loop para cada lado
        M->>B: bot_plan
        loop para cada rato
            B->>V: eventos do turno anterior e on_turn_started
            V-->>B: chamadas da API, como move e gather
        end
        B-->>M: uma intenção por rato
    end
    M->>M: guarda as decisões do turno
    M->>A: arena_resolve_turn
    A->>A: recusas, mordidas, movimentos, coleta e entregas
    A-->>M: novo estado e eventos
    M-->>S: motivos de parada
```

As decisões guardadas bastam para refazer a partida: dela saem o replay, a run interrompida e a exportação. Veja o [ADR 0006](adr/0006-simulacao-por-intencoes.md) e o [ADR 0007](adr/0007-partidas-como-decisoes.md).

## Progresso e sugestões

```mermaid
flowchart LR
    subgraph modulos[Cada módulo grava o próprio progresso]
        studio[RatStudio e campos: campanha.dat]
        historia[História: historia.dat]
        catalogo[Catálogo: catalogo.dat]
        mem[Rat Memories: memorias.dat]
        api[Treino da API: treino-api.dat]
    end
    modulos --> activity[activity: tentou, fez, fez bem]
    modulos --> route[route: próximo passo sugerido]
    activity --> knowledge[knowledge: o que já foi apresentado]
    topics[topics: assunto e atividades] --> knowledge
    knowledge --> manual[Manual guiado]
    route --> mesa[Mesa, dica e rota]
```

`route` não grava nada, e `knowledge` só grava que um assunto foi apresentado (`manual.dat`). O resto é lido do progresso que já existe, então um save antigo funciona sem migração. Nenhum dos dois tranca conteúdo. Veja o [ADR 0009](adr/0009-nada-trancado.md).

## Gravação dos saves

```mermaid
flowchart TD
    novo[Texto novo, com a linha de verificação] --> tmp[Grava em .tmp e sincroniza]
    tmp --> bak[O arquivo atual vira .bak]
    bak --> troca[.tmp recebe o nome final]
    abrir[Abrir] --> a{Principal íntegro?}
    a -->|sim| usa[Usa]
    a -->|não| b{.bak íntegro?}
    b -->|sim| avisa[Usa a cópia e avisa]
    b -->|não| c{.tmp íntegro?}
    c -->|sim| avisa
    c -->|não| inicio[Recomeça esse arquivo]
```

Cada save é uma pasta, `saves/1` a `saves/6`, com um arquivo por assunto. Um arquivo de uma versão mais nova do jogo nunca é sobrescrito. Veja o [ADR 0008](adr/0008-saves-em-texto.md).

## O RatKernel

```mermaid
flowchart LR
    missoes[Missões do ato 11] -->|julgadas| ratvm[RatVM]
    ratvm -->|peças aceitas| build[src/kernel: monta a pasta]
    prontos[kernel/: boot, console, interrupções, memória, tarefas e disco] -->|embutidos por embed.cmake| build
    build --> pasta[(ratkernel-N)]
    pasta -->|build.sh ou build.ps1, pelo jogador| elf[Kernel de 32 bits e imagem de disco]
    elf --> qemu[QEMU]
```

Uma peça que ainda não existe é coberta por uma função `weak` de `kernel/spare.c`, então o kernel liga com qualquer número de peças a partir das duas primeiras. O desenho completo está em [RatKernel](KERNEL.md), e a decisão, no [ADR 0012](adr/0012-ratkernel-fora-do-jogo.md).

## Integração contínua e publicação

```mermaid
flowchart LR
    pr[Push na main ou PR] --> ci[ci.yml]
    ci --> linux[Linux: testes, roteiros, queda do processo, QEMU]
    ci --> kernel[Windows: RatKernel no QEMU]
    ci --> windows[Windows: testes e roteiros]
    ci --> mac[macOS: RatKernel no QEMU]
    ci --> headless[Sem janela e sem rede]
    ci --> outras[Saves em ARM de 32 bits e s390x]
    ci --> san[ASan e UBSan]
    ci --> pacote[package.yml: pacotes, instalador e smoke test]
    tag[Tag vX.Y.Z ou vX.Y.Z-beta.N] --> release[release.yml: confere a versão]
    release --> pacote2[package.yml] --> gh[GitHub Releases]
```

## Onde fica cada coisa

```text
src/
├── main.c              o laço: entrada, tela, grade, textura, CRT e janela
├── app/                janela, argumentos, configurações, teclas e roteiros de teste
├── scenes/             uma tela por arquivo ou pasta; editor, manual e tutorial são compartilhados
├── fx/                 efeito CRT (shaders), sons e a saída da rádio
├── term/               grade, UTF-8, paleta, fonte, divisores de painel e renderizador
├── vm/                 RatVM: léxico, análise, execução, memória, API do hospedeiro e mensagens
├── arena/              simulação, API dos ratos, campos, batalhas, runs, rivais e replay
├── memories/           Rat Memories: exercícios, avaliador, sandbox e o cliente do memlab
├── story/              Modo História: capítulos, falas e o código da equipe
├── progress/           domínio por conceito, progresso, projeto da Arena e a lista de arquivos de um save
├── battle/             em torno das batalhas: conquista, liga, bancada, partidas, roteiro da run e dificuldade
├── guide/              manual, Academia, trilha, rota, dicas, porquês, tarefas e diagnósticos do R-07
├── kernel/             monta a pasta do RatKernel
├── shell/              comandos de arquivos da mesa
├── memlab/             programa à parte, que mede alocadores reais
└── core/
    ├── i18n, strings/              os textos da interface, PT e EN lado a lado
    ├── files, saves, prefs         gravação segura, os seis saves e as preferências
    ├── process                     inicia e lê outro programa do jogo
    ├── buffer*, complete, highlight  o texto do editor
    ├── worktree, history           arquivos virtuais e suas versões
    ├── campaign*, mission, diff    as missões e como são conferidas
    ├── cases                       as entradas de teste que missões, Catálogo e Rat Memories sorteiam
    ├── teaching*, diagram*         o que R-07 ensina, os enganos comuns e a Lousa Viva
    ├── catalog*, farm, tutorial    Catálogo, a fazenda e o tutorial
    └── radio*                      a síntese da RAT-FM
kernel/                 os fontes do RatKernel, que o jogo leva embutidos
cmake/                  embed.cmake, que embute arquivos no executável
tests/                  testes unitários; tests/play, roteiros com teclas reais
tools/, scripts/        medições, conferências e empacotamento
packaging/              instalador do Windows, app do macOS, AppImage e avisos de terceiros
third_party/jemalloc/   como o jemalloc do laboratório nativo é compilado
```
