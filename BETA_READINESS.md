# RatOS · Prontidão para o beta fechado

Rodada de estabilização de 23/12/2026, sobre a `main` em `9575834`, no ramo `claude/project-thread-70mrbh` ([PR 100](https://github.com/Lorenzo-Donato/rat-os/pull/100)). O binário informa `0.1.0`. Essa rodada não trouxe modo, campanha, mecânica ou regra nova, e o formato dos saves é o mesmo.

Depois dela, no mesmo dia, entraram por pedido do autor os painéis que se puxam (PR 102), a reta final da Arena 12 × 12 (PR 103), a correção do modo autônomo (PR 104), o Rat Memories (PRs 105 e 107) e o treino da API (PR 106). **A versão do beta 1 é a `main` em `e153c5f`, com tudo isso.** A versão atual é o [beta 3](#versão-atual-beta-3). O que foi conferido nela está em [Versão do beta](#versão-do-beta). O resto da rodada mediu versões anteriores.

**[PARCIAL] Pronto para um beta fechado pequeno, com ressalvas.** Compilação, pacotes, recuperação de saves e uma sessão longa em um só processo passaram nas máquinas de teste, e o jogo também passou em um PC comum com Windows 11. A sessão longa passou no Linux e no Windows. Faltam a escuta da RAT-FM por uma pessoa e os playtests. Nada neste relatório vem de jogadores.

O relatório separa três coisas: o que **foi executado nesta rodada**, os **resultados históricos** de rodadas anteriores e o que **depende de pessoas ou de outra máquina**.

## Defeitos provados e corrigidos nesta rodada

Cada um foi reproduzido na `main` antes da correção.

| Defeito | Correção | Teste que o cobre |
| --- | --- | --- |
| O Catálogo recusava respostas certas em Soma de Dois quando havia mais de um par válido. | Qualquer par `i < j` que some o alvo é aceito. O enunciado passou de “o primeiro par” para “um par”, em português e inglês. | `tests/test_catalog.c` |
| Em Número Único, alguns casos sorteados repetiam um valor mais de duas vezes, contra o que o enunciado promete, e derrubavam soluções certas. | Cada valor repetido aparece exatamente duas vezes. | `tests/test_catalog.c` |
| `historia.dat` e `catalogo.dat` de uma versão mais nova do jogo podiam ser sobrescritos por esta. | O arquivo é preservado, como já acontecia com os outros saves. | `test_new_modes_persistence` em `tests/test_modes.c` |
| Configurações e perfil da Academia só iam para o disco ao fechar o jogo. Uma queda perdia os dois. | São gravados cerca de meio segundo depois da mudança. | `tests/crash_recovery.py` |
| O “Por onde começar” da Academia sumia para o perfil iniciante, por falta de espaço na tela. | O destino aparece sempre. A explicação completa só aparece quando cabe. | `tests/play/36-academia.txt` |
| Ao vencer o campo Fôlego, o jogo lia fora da tabela de textos para montar a mensagem de vitória. | O objetivo que faltava entrou na tabela. | `tests/test_trail.c`, e os roteiros com sanitizadores na CI |
| `cmake --install` copiava cabeçalhos e a biblioteca do raylib para o sistema. | Instala só o jogo, o `ratvm`, os documentos e as licenças (22 arquivos). | repetição manual, abaixo |
| O teste da janela no Windows falhava sempre na CI, e a falha ficava escondida por ser um passo opcional. | A CI usa OpenGL por software no Windows e o passo é obrigatório. | `ci.yml` e `package.yml` |

## Versão do beta

`main` em `e153c5f`, com os PRs 100 a 107.

| O que | Resultado | Onde |
| --- | --- | --- |
| CTest | 5/5, com 80.865 verificações e 0 falhas | local |
| ASan + UBSan na suíte unitária | 80.865 verificações, 0 achados | local |
| Roteiros com janela | 46 roteiros, 53 execuções, 0 falhas | local |
| Os mesmos roteiros com ASan, UBSan e detecção de vazamento | 53/53, 0 achados | local |
| Resoluções | 9/9 | local |
| Processo encerrado à força | 22/22: dez situações, agora com Rat Memories e treino da API, e doze momentos sorteados | local |
| Pacote portátil do Linux | montado, aberto e jogado | local |
| Integração contínua da `main` | verde, com pacotes do Linux e do Windows e o instalador | CI |
| PC com Windows 11: pacote portátil | somas conferidas, aberto e jogado, e 53/53 roteiros | PC |
| PC com Windows 11: instalador | instalou, abriu, jogou e saiu sem deixar arquivo, atalho ou registro | PC |
| PC com Windows 11: um só processo por 10 minutos, com CRT e RAT-FM no volume zero | 151 voltas, saída 0 e save reaberto | PC |

SHA-256 dos pacotes ([execução 51417510712](https://github.com/Lorenzo-Donato/rat-os/actions/runs/51417510712)):

| Arquivo | SHA-256 |
| --- | --- |
| `linux-x64-portable.tar.gz` | `3cc149435564ba0f6db714c172370703ae977018f95a8e86425f0b8e6b55a96c` |
| `linux-x86_64.AppImage` | `32c892eeb65bd4b90d8729f01e4f944a5c9da257a221d7572abc71b27e18e454` |
| `windows-x64-portable.zip` | `ddca990c18efeaaf718902ea5e42f57c0bf6409aaf802adfbed2e8cc1a8b6f33` |
| `windows-x64-setup.exe` | `ac2ff733eba421ecae20ad2f8cfbc77ada7b1269b471d8ff43f00255c4e47b70` |
**Sessões de duas horas com a versão do beta**, cada uma em um só processo, com CRT e RAT-FM ativos no volume zero no Windows e em uma saída nula no Linux:

| Medida, depois de 10 minutos | PC com Windows 11 | Linux sem placa de vídeo |
| --- | --- | --- |
| Duração e voltas | 7.396 s, 137 voltas | 7.722 s, 64 voltas |
| Fim | saída 0 e save reaberto | saída 0 e save reaberto |
| Memória | privada entre 144 e 198 MB, +1,3 MB por hora | RSS entre 182 e 211 MB, +0,1 MB por hora |
| Threads | 8 aos 10 minutos e 8 no fim | 11 constantes |
| Identificadores ou descritores | 415 aos 10 minutos, 433 perto de 1 hora e 433 no fim | 19 constantes |
| Quadros | média de 16,7 ms, pico de 226 ms | média de 37,1 ms, pico de 112 ms |

No PC, nenhuma suspensão foi registrada durante a sessão. A causa da subida de 415 para 433 identificadores não foi investigada. O número ficou estável na segunda hora.

## Versão atual: beta 3

`v0.1.0-beta.3`, de 25/12/2026, no commit `5929ee0`, com os PRs até o 137. É a que os jogadores baixam. As seções seguintes medem versões anteriores.

| O que | Resultado | Onde |
| --- | --- | --- |
| CTest e sanitizadores | sem falhas | CI |
| Roteiros com janela | 72/72 no Windows. Na primeira execução, o `57-kernel` parou porque o caminho comprido da pasta temporária quebrou em duas linhas; com outra pasta, todos passaram | PC e CI |
| Processo encerrado à força | 22/22 | local |
| Saves do beta 2 | abertos na versão nova, no Linux e no Windows | local e PC |
| Instalador por cima do beta 2, em modo silencioso | atualizou, abriu, jogou e saiu sem deixar arquivo | PC |
| Um só processo por 2.089 s no Linux, com CRT e RAT-FM no volume zero | 16 voltas, saída 0, save reaberto, RSS entre 194 e 213 MB, 11 threads e 19 descritores constantes | local |
| Arquivos publicados | somas conferidas; zip do Windows e `.tar.gz` do Linux abertos e jogados | PC e local |

O GitHub monta os pacotes de novo a partir da tag. Os testes de instalador e de roteiros no PC usaram os da CI do mesmo commit. As sessões de duas horas não foram repetidas nesta versão.

## Quadros lentos no Windows

Medido em 24/12/2026 no PC com Windows 11, com CRT e RAT-FM no volume zero, em sessões de cerca de 7 minutos e 7 voltas. O `--soak` passou a listar os oito quadros mais lentos e o que cada um fazia.

| Medida | Antes (`378d5c1`) | Depois (`832126f`), duas sessões |
| --- | --- | --- |
| Saves gravados por volta | 58,9 | 36,7 e 36,7 |
| Tempo total gravando | 5,1 s | 1,9 e 2,1 s |
| Pior quadro depois do primeiro | 97 ms | 78 e 50 ms |
| Média por quadro | 16,7 ms | 16,7 e 16,7 ms |

- **Causa:** o jogo espera o disco a cada save, e trocar de tela ou começar uma batalha grava até cinco arquivos no mesmo quadro. Desde o PR 137, um save que não mudou não é gravado de novo.
- **Continua:** o primeiro quadro leva cerca de 100 ms, e a tecla H na Arena, de 46 a 53 ms, sem gravar nada.
- **Sem causa conhecida:** em uma sessão anterior, a etapa de imagem travou por 78 a 146 ms, sem gravar nada. Isso não voltou nas quatro sessões seguintes. O pico de 247 ms também não voltou, e as sessões de duas horas não foram repetidas com esta medida.

## Executado nesta rodada (23/12/2026)

O que segue mediu a `main` de antes dos PRs 102 a 107.

### Compilação e testes

| O que | Resultado | Onde |
| --- | --- | --- |
| Release com avisos como erros | 0 avisos | GCC 13.3, Ubuntu 24.04; MSVC na CI |
| Sem janela, sem raylib e sem rede (`-DRATOS_BUILD_GAME=OFF`) | compila e passa no CTest completo | local e CI (`headless`) |
| CTest | 5/5 no Linux, com 74.280 verificações unitárias e 0 falhas; 4/4 no Windows (a comparação diferencial é só do Linux) | local e CI |
| ASan + UBSan na suíte unitária | 74.279 verificações, 0 achados. A última verificação entrou depois e roda na CI | local e CI |
| ASan + UBSan + detecção de vazamento nos roteiros com janela | acusou o defeito do campo Fôlego. Depois da correção, 46/46 sem achados | local e CI |
| ASan + UBSan + detecção de vazamento no jogo com janela, som e CRT | 0 achados em três voltas da sessão longa | local |
| Programas gerados | 100.000 em Release e 5.000 com sanitizadores, semente 230000000, 0 divergências; 256 comparados com GCC e 256 com Clang | local |
| Roteiros com janela | 39 roteiros, 46 execuções, 0 falhas | local, CI Linux, CI Windows e PC com Windows |
| Resoluções | 9/9, de 1024 × 768 a 3840 × 2160 | local |
| `tests/test_balance.py` | passou | local e CI |

### Pacotes: instalar, executar e remover

- **Linux:** o `.tar.gz` portátil e o AppImage foram montados e jogados com janela. `install-desktop.sh` criou e removeu o atalho sem tocar nos saves. A remoção pela lista de `cmake --install` não deixou nenhum arquivo.
- **Windows (máquina da CI, não um PC comum):** o zip e o instalador foram montados. O instalador instalou, criou o atalho, o jogo instalado abriu a janela e jogou o primeiro dia, e a desinstalação removeu tudo e manteve os saves em `%APPDATA%\RatOS`. A janela é desenhada pelo Mesa (`llvmpipe`), sem placa de vídeo. Com o driver que o Mesa escolhe sozinho nessa máquina, o processo caiu ao abrir a janela. Trocando só o driver, tudo passou, o que aponta para o driver, mas a causa exata não foi investigada.

### PC comum com Windows

Windows 11 Home 10.0.26300, i5-9400F, 24 GB de RAM, RTX 2060 (driver 32.0.16.1088), 1920 × 1080 a 60 Hz com escala de 100%, MSVC 19.52, commit `cb1cf26`.

| O que | Resultado |
| --- | --- |
| Compilação Release com avisos como erros | nenhum aviso no código |
| CTest | 4/4, com 74.280 verificações e 0 falhas |
| Roteiros com janela | 46/46 |
| Som e CRT ligados | 6 execuções seguidas, cerca de 4 minutos somados. Média de 16,70 a 16,78 ms por quadro, o ritmo do monitor de 60 Hz. O pico de cada execução ficou entre 87 e 102 ms, com causa não investigada |
| Processo encerrado à força (`taskkill /F`) | 19/19: as mesmas sete situações do Linux e doze momentos sorteados. A ferramenta foi adaptada fora do repositório |
| Pacote portátil | montado, aberto e jogado, 18/18 verificações |
| Instalador | o da CI (SHA-256 `a152181038dccbddd958c3ba9673f74a0ce24d0e2f6abc526ce4f544174ae0d5`) instalou em modo silencioso, abriu e jogou (18/18) e saiu sem deixar arquivos, atalho ou registro |
| Saves que já existiam no PC | os 84 arquivos ficaram iguais, com o mesmo SHA-256 |

Ninguém julgou a imagem nem o som: o jogo informou que CRT, áudio e música estavam ativos.

### Sessão longa em um único processo

Um único processo ficou aberto por **2 h 10 min** (7.816 s) no Linux, com CRT, áudio e RAT-FM ativos, e fez 85 voltas pelo jogo todo. Terminou sem travar, com saída 0, e um processo novo abriu o save. Binário do commit `b45991c`, SHA-256 `e9fb04c8…`. Os commits seguintes só mudam testes, CI e documentos.

| Medida, depois de 10 minutos de aquecimento | Resultado |
| --- | --- |
| Memória (RSS) | entre 175 e 205 MB |
| Pico de memória ao longo do tempo | 201,4 MB no minuto 7, 201,7 MB no minuto 92 e 204,9 MB no fim |
| Inclinação da memória | +4,7 MB por hora |
| Threads e descritores | 11 constantes, e 19 a 20 |
| Quadros | 222.752, com média de 35 ms e pico de 139 ms |
| Duração da volta | 80,9 s no começo e 89,3 s no fim, na média |

- **Memória:** o pico subiu cerca de 3,5 MB nas duas horas. A detecção de vazamento não acusou nada nos mesmos caminhos, mas uma sessão de seis horas ainda não foi feita para dizer se a subida para. Nesse ritmo, seis horas somariam menos de 30 MB.
- **Desempenho:** a máquina não tem placa de vídeo e rodava outros testes ao mesmo tempo, com o desenho feito pelo processador. Os tempos por quadro daqui não representam um PC de jogador. No PC com Windows, a média foi de 16,7 ms.

### Sessão de duas horas no PC com Windows

O pacote da `main` em `5b9d039` ficou aberto por 7.206 s em um só processo, com CRT e RAT-FM ativos no volume zero, e fez 2.052 voltas com saída 0.

| Medida | Resultado |
| --- | --- |
| Memória privada, fases com a tela ligada | média de 157, 158, 157 e 158 MB, na ordem em que aconteceram |
| Memória privada, fases com a tela desligada | média de 223, 233, 223 e 237 MB |
| Threads e identificadores | 9 e 409 aos 10 minutos, 8 e 409 no fim |
| Quadros | 5.338.919, com pico de 247 ms |

- **Duas velocidades:** com a tela desligada, o Windows deixou de segurar os quadros e o roteiro correu muito mais rápido, com mais memória. O jogo normal tem limite próprio de 60 quadros por segundo. A inclinação de +32 MB por hora que a ferramenta calcula mistura as duas fases. Comparando fases iguais, a memória com a tela ligada não cresceu.
- **Reabertura do save:** falhou na hora, porque o PC suspendeu logo depois de o jogo fechar e a janela não abriu. Repetida em uma cópia do mesmo save, passou.

### Recuperação depois de queda

`tests/crash_recovery.py` mata o processo com `SIGKILL` e confere tudo em um processo novo.

- **Sete situações, sete recuperadas:** perfil da Academia, configurações, vitória na História, resposta certa no Catálogo e código digitado e nunca rodado na História, no Catálogo e na campanha. Na `main`, o perfil da Academia e as configurações se perdiam.
- **Doze quedas em momentos sorteados**, sem perda do que já estava ganho.
- `save_faults` cobre falta de espaço, escrita pela metade e queda entre as etapas da gravação, no Linux e no Windows.
- **Limite conhecido:** o que foi digitado depois da última gravação automática se perde. Queda de energia não foi testada.

### Arena 12 × 12 no limite de turnos

Em 2.400 partidas entre bots, 1.098 (45,8%) chegam ao limite. A causa principal é a contagem de território: ela começa em 66,5% dessas partidas e se quebra antes do sexto turno, porque um rato de passagem tira o setor da conta. Também pesam o pouco ataque ao ninho e a falta de uma segunda fazenda. Mais tempo não resolve a maior parte: com 60 turnos a mais, 63% continuam sem decisão. Esse diagnóstico não alterou regras. A mudança seguinte, a reta final de 20 turnos, baixa a taxa para 27,2% nas mesmas partidas. Números, causas descartadas e como repetir estão em [VALIDACAO-ARENA.md](docs/VALIDACAO-ARENA.md).

### Catálogo Competitivo

Cada um dos 20 problemas foi conferido com uma ou mais soluções corretas de método diferente. Três deles, os mais sujeitos a engano, também com programas errados, que o juiz precisa recusar. A `main` falhava em quatro verificações, todas ligadas aos dois problemas da tabela acima. Depois da correção não há falhas. Identificadores, recompensas e progresso salvo não mudaram.

### Divisão do código

Feita depois das correções e sem mudar comportamento. Os arquivos de código têm até cerca de 500 linhas e nenhuma função de `src/` passa de 90. A exceção é a tabela da fonte, que é dado. Alguns testes continuam longos porque são listas de conferências em sequência. Para comprovar que nada mudou:

- 7.200 partidas da Arena com resultado idêntico, byte a byte, ao da `main`;
- 40 trechos de 40 s da RAT-FM (4 modos × 10 faixas) idênticos, amostra a amostra;
- telas idênticas em português e inglês, em três tamanhos de grade, fora o relógio;
- 360.125 combinações de perfil da Academia com a mesma recomendação;
- as mesmas 74.279 verificações antes e depois de dividir os testes (a 74.280ª cobre o campo Fôlego).

### Como repetir

```sh
# sem raylib e sem rede
cmake -S . -B build-headless -DRATOS_BUILD_GAME=OFF -DRATOS_WERROR=ON
cmake --build build-headless -j && ctest --test-dir build-headless --output-on-failure

# com janela (em um servidor, use xvfb-run)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DRATOS_WERROR=ON && cmake --build build -j
sh tests/play.sh build/ratos
python3 -B tests/layout.py build/ratos
python3 -B tests/crash_recovery.py build/ratos --kills 12
python3 tools/soak_single.py build/ratos build/sessao --seconds 7200

# Arena 12 × 12
cmake --build build --target stalemate && python3 tools/stalemate.py build/stalemate
```

Os detalhes de cada comando estão em [VALIDACAO.md](docs/VALIDACAO.md).

## Pendências

### Dependem de outra máquina

- **[PENDENTE]** Sessão de seis horas, para descartar um vazamento muito lento.
- **[PENDENTE]** Windows com escala de tela diferente de 100% e o aviso do SmartScreen em um instalador baixado pelo navegador, que não tem assinatura.
- **[PENDENTE]** Instalador do Windows com as telas do assistente e para todos os usuários. Só o modo silencioso foi testado.
- **[PARCIAL]** Picos isolados por quadro no PC com Windows. Uma causa foi achada e reduzida no PR 137; o que sobra está em [Quadros lentos no Windows](#quadros-lentos-no-windows).
- **[PENDENTE]** Linux com placa de vídeo e som físicos. Nesta rodada, o desenho foi por software e o som foi para uma saída nula, então a memória de vídeo e o tempo real por quadro não foram medidos.
- **[PENDENTE]** Sistema recém-instalado, sem ferramentas de desenvolvimento.
- **[PENDENTE]** Mouse, teclado ABNT2 e divisores redimensionáveis com equipamento físico.

### Dependem de pessoas

- **[DEPENDE DE PLAYTEST HUMANO]** Ficha de [playtest acompanhado](docs/TREINO.md#playtest-acompanhado), com iniciantes, estudantes de C e pessoas experientes: autonomia, compreensão, diversão, frustração e abandono.
- **[DEPENDE DE PLAYTEST HUMANO]** Clareza das dicas, dos diagramas e do começo da Academia. Os roteiros provam que as telas abrem e respondem, não que alguém as entende.
- **[DEPENDE DE PLAYTEST HUMANO]** Escuta da RAT-FM em fones e caixas, conforme o [AUDIO-PIPELINE.md](docs/AUDIO-PIPELINE.md).
- **[DEPENDE DE PLAYTEST HUMANO]** Se partidas de pessoas na 12 × 12 também acabam no limite de turnos. Além da reta final de 20 turnos, regras, preços e prazos ficam como estão até lá.

---

# Resultados históricos

O que segue foi medido em rodadas anteriores, em outras revisões e máquinas, e **não foi repetido agora**, salvo quando aparece acima. Alguns testes citados mudaram de arquivo na divisão de 23/12/2026.

## Revisão de 22/12/2026

Revisão local de 22/12/2026 (base `b96c4dd` — PRs #95 e #96 integrados — + rodada de estabilização pré-beta `feat/pre-beta-audio-tutorials-polish`). O binário informa `0.1.0`. O número da versão pública foi preservado.

**[PARCIAL] Candidato para avaliação interna em Linux.** A rodada cobre toda a base expandida (trilha de 144 etapas com 120 missões + 24 campos, Lousa Viva dos Ratinhos em `src/core/diagram.c`, Modo História de 10 capítulos, Catálogo Competitivo de 20 problemas e 8 conquistas, Academia R-07 de 10 módulos incluindo Memória/Ponteiros/Heap, transparência RatVM vs GCC/Clang & trade-offs, Sandbox do Editor e RatVision, rádio procedural RAT-FM de 10 faixas de Atmospheric/Liquid/Jungle DnB, painéis redimensionáveis e persistência unificada selada), validada por CTest, ASan/UBSan/LSan, 10.800 + 2.400 partidas da Arena, 35 roteiros gráficos + roteiros E2E da Academia/Lousa/Sandbox/RatVision e 9 resoluções. Ainda faltam sessões humanas prolongadas em um único processo, escuta crítica humana da RAT-FM e verificação em máquina limpa Linux/Windows. Nenhum dado desta revisão representa sessões de jogadores.

## Estabilização pré-beta (pós-PR #95 e #96)

| Estado | Área / Achado | Alteração e verificação |
| --- | --- | --- |
| [VERIFICADO] | Persistência inconsistente entre modos novos (`catalogo.dat` usava `file_write` sem selo; `saves_delete` não removia arquivos de História/Catálogo). | `src/core/catalog.c` (`catalogo.dat` v1) e `src/story/story.c` (`historia.dat` v1) unificados no protocolo selado (`file_write_record`, `file_load_record_from`, `saves_note_recovery()`, proteção contra versões futuras, migração pré-selo em `src/core/files.c`). `save_file_name()` em `src/progress/save_files.c` agora cobre `historia.dat`, `catalogo.dat`, `story-*.wt` e `cat-*.c`. Validado por `test_new_modes_persistence` (hoje em `tests/test_modes.c`). |
| [VERIFICADO] | `tools/analyze_campaign.py` lançava `ZeroDivisionError` quando apontado para um diretório vazio ou sem turnos ativos. | Validação de entrada com mensagem clara em `stderr` e saída `1`; verificado em diretório vazio. |
| [VERIFICADO] | Travessia recursiva da AST em `src/vm/facts.c` podia pressionar a pilha C em programas grandes ou expressões profundas. | `reads_variable` e `walk_ast` reescritos de forma iterativa com pilhas limitadas a `VM_MAX_NODES` e guardas `seen[]`; validado por `test_facts_stress` (expressões profundas, 3 laços aninhados e ciclo de recursão mútua de 10 funções) sob Release e ASan/UBSan. |
| [VERIFICADO] | `tools/doccheck.py` só verificava a trilha original sem conferir os novos modos e a RAT-FM. | Ampliado para conferir trilha de 144 etapas (120 missões + 24 campos), `STORY_CHAPTERS` (10), `CATALOG_PROBLEMS` (20), `CATALOG_ACHIEVEMENTS` (8), `GUIDE_MODULES` (10), `RADIO_TRACK_COUNT` (10), `docs/AUDIO-PROVENANCE.md` e pular diretórios `build-*`. Passa no teste `docs` do CTest. |
| [VERIFICADO] | Saltos bruscos entre variáveis/vetores/ponteiros/heap/BFS, falta de diagramas visuais e necessidade de transparência sobre RatVM vs C real e trade-offs. | Criada a **Lousa Viva dos Ratinhos** (`src/core/diagram.c`, 9 diagramas animados passo a passo integrados à Academia R-07 e ao `Ctrl+E` da RatStudio), adicionadas **9 pontes pedagógicas intermediárias** (`tipos`, `soma_v`, `buscar`, `grade`, `endereco`, `ponteiro_v`, `zerado`, `mapa_din`, `labirinto`), **2 novos módulos na Academia** (`Memória, Tipos, Vetores, Ponteiros & Heap` e `RatVM vs C Real & Trade-offs`), páginas dedicadas no manual `F9` e transparência no comando `sobre`. Validado por `test_campaign`, `test_teaching`, `test_trail`, `test_diagrams` e `test_guide_and_tracks` (72.282 checks, 0 falhas). |
| [VERIFICADO] | Áudio cortava em Alt-Tab/troca de janela. | Streaming migrado para callback dedicado do `miniaudio` (`src/fx/music.c`) com handoff lock-free + comando `radio list` / `radio play <0-9>`, mantendo o catálogo original de **10 faixas de Atmospheric/Liquid/Jungle DnB** (146–176 BPM, 0 clipes, crossfade DJ com swap de sub-bass). Veja [AUDIO-PIPELINE.md](docs/AUDIO-PIPELINE.md) e [AUDIO-PROVENANCE.md](docs/AUDIO-PROVENANCE.md). |
| [VERIFICADO] | Acessibilidade para iniciantes no editor de texto e na visualização de Pilha/Memória/RatVision. | Check-in ampliado para 3 perguntas (terminal, editor de texto e programação, persistidos em `settings.ini`), **Módulo 2 (`O Editor de Texto é Seu Amigo`)** com **Sandbox interativo real** (`EditorView` + `RatVM`) e **Módulo 4 (`RatVision, Pilha e Memória`)** com tour ao vivo `TRACK_VISION` (`F5 -> F7 -> PgDn -> Ctrl+B`). Validado em PT e EN por `test_guide_and_tracks` e roteiros E2E dedicados. |
| [VERIFICADO] | Balanceamento da Arena precisava de medição ampliada pós-PR #96 (10.800 + 2.400 partidas). | Validado contra `build/balance` atual (`b96c4dd`): `step_errors` caiu de `1.866` para **`0`** em 10.800 jogos (e de `250` para **`0`** em `--beta`, corrigindo Parasita/seed `3112`), todos os 9 perfis competitivos em `45,7%–58,8%` (Holdout `45,7%–59,0%`), simetria Purista de `49,5%/49,4%` em 32×32 e `49,6%/50,1%` em 64×64, e `at_limit` global reduzido de `32,6%` para `26,2%` (`12×12`: `56,4%` → `44,8%`). Veja [VALIDACAO-ARENA.md](docs/VALIDACAO-ARENA.md). |

## Evidência técnica atual (22/12/2026)

- **[VERIFICADO]** GCC 16.2.1, Linux x86-64, CMake Release com `-DRATOS_WERROR=ON` (0 avisos em todos os alvos). CTest **5/5 passou** (`generated`, `unit` com **70.834 verificações e 0 falhas**, `save_faults`, `docs` e `differential`).
- **[VERIFICADO]** Debug com **ASan + UBSan + LeakSanitizer** (`-fsanitize=address,undefined`, `-DRATOS_WERROR=ON`, `detect_leaks=1:halt_on_error=1`): **70.834 verificações unitárias (0 falhas, 0 vazamentos, 0 UB)** e **50.000 programas gerados** da semente `173000000` sem nenhum achado.
- **[VERIFICADO]** **35/35 roteiros gráficos** em `tests/play.sh` (42 execuções), **3 roteiros E2E** novos (Check-in de 3 perguntas + Sandbox 5/5 do Editor + RatVision/Tour `TRACK_VISION` em PT e EN), **9/9 resoluções** em `tests/layout.py` (`1024×768` a `3840×2160`, incluindo `2560×1080`) e **8/8 testes** em `tests/test_balance.py`.
- **[VERIFICADO]** Matriz pareada de **10.800 partidas** (7.200 ajuste `4xxx` + 3.600 holdout `5xxx`, sendo 5.400 Puristas) + revalidação **2.400 partidas `--beta`** documentadas em [docs/VALIDACAO-ARENA.md](docs/VALIDACAO-ARENA.md).
- **[PARCIAL]** Amostras sintéticas confirmam eliminação de `step_errors` e equilíbrio 45,7%–58,8% entre bots de referência, mas `12×12` ainda encerra no limite em `44,8%` das partidas (`43,1%` Purista) e preserva leve vantagem visitante (`45,9%` vs `53,1%` Purista). Não há base para afirmar equilíbrio entre jogadores humanos.

## Ponto de partida anterior (`c6c3f09`..`43caf46`)

- **[VERIFICADO]** O repositório local já continha `11ae060`, que protege formatos futuros de saves e comunica recuperação, e `c6c3f09`, que trata limites de alocação, biblioteca e orçamento da RatVM. As mudanças desses commits foram mantidas. A referência em Linux passou em 67.845 verificações unitárias e nos testes de geração, falhas de gravação, documentação e comparação diferencial.
- **[VERIFICADO]** O comparativo inicial incluiu a matriz histórica de 1.024 jogos e os 800 jogos de fronteira. O resultado comparável por chave é o destes últimos. A nova matriz acrescenta tamanhos e configurações sem alterar as regras.
- **[FORA DE ESCOPO]** Campanhas, novos rivais, balanceamento por intuição, troca do motor, reescrita da VM, mudanças de licença e publicação externa ficaram fora da revisão.

## Achados, correções e regressões

| Estado | Evidência e causa | Alteração e teste |
| --- | --- | --- |
| [VERIFICADO] | Um programa podia imprimir a resposta literal em acordar ou resolver filtro na pilha e esconder a técnica exigida em `if (0)`. O verificador contava ocorrências no fonte. | `src/vm/machine.c`, `memory.c`, `src/core/mission.c` e o painel de custo usam execução observada. Os dois casos passaram a indicar conceito ausente. Uma função auxiliar válida passa. Testes em `test_campaign.c` e `test_vm_memory.c`. |
| [PARCIAL] | O pico de heap informa bytes vivos simultâneos e o relatório mantém o máximo entre casos. | A primeira missão avalia uma expressão durante a impressão e filtro exige alocação positiva. Isso não prova dependência causal dos dados nem obriga um algoritmo. Veja [C17](docs/C17.md). |
| [VERIFICADO] | Digitar uma declaração de C no terminal gerava uma mensagem genérica. A remoção de bot.c não guardava a versão automaticamente. | `src/shell/` oferece uma orientação, preserva o projeto e informa como restaurá-lo. A tentativa de remover o arquivo com o histórico inacessível foi repetida duas vezes. O arquivo permaneceu intacto. Cobertura em `test_shell.c` e no roteiro 5. |
| [VERIFICADO] | O monitor exibia uma direção em pedidos sem direção, agrupava o limite de passos com outros erros e mostrava sugestões em contexto competitivo. | `src/arena/waste*`, `src/scenes/arena/waste_view.c` e `troops_view.c` distinguem consultas sem ação, descanso, recusa e limite. Os roteiros 20 e 32 e `test_waste.c` cobrem o comportamento. |
| [PARCIAL] | A observação anterior mostrava apenas parte dos acessos e não resumia padrões de movimento. | O RatMonitor mostra até 12 turnos por rato e os 256 acessos mais recentes do programa, com aviso de descarte. A navegação confere a revisão antes de abrir o código. Testes verificam truncamento e igualdade da simulação com e sem gravação. O registro não é uma gravação persistente da partida. Veja [Arena](docs/ARENA.md#investigar-um-turno). |
| [VERIFICADO] | Em rodadas, as dicas não explicavam a regra mutável da rodada. Listas compridas podiam ficar cortadas. | `side_panels.c` e `ops.c` corrigem as dicas de estratégia e algoritmo e permitem rolar as listas. O roteiro 35 abre os cinco níveis, desce e volta. O doccheck verifica presença de estratégia e algoritmo para cada campo. |
| [PARCIAL] | Faltava uma relação explícita de pré-requisitos. O código inicial exigia interpretar deslocamentos, índice e fila. | `src/arena/fields.c`, `field_lessons.c`, `campaign_bridges.c` e `scenarios.c` esclarecem os exemplos. A [matriz](docs/TREINO.md#matriz-da-trilha) cobre 120 missões e 24 campos (144 etapas). O teste de legibilidade exige todos os comentários de código inicial em até 52 colunas. |
| [PARCIAL] | A seleção por mouse dependia da conversão de pixels e o tamanho fixo desperdiçava espaço. | `src/term/grid.c`, `src/core/buffer.c`, `src/scenes/editor_view.c` e as cenas de abertura, tutorial e Arena receberam ajustes. Testes em `test_editor.c`, roteiros 33 e 34 e `tests/layout.py`. Monitor, preparação de partida e algumas telas modais ainda usam grade fixa. |
| [VERIFICADO] | Os primeiros ciclos gráficos usavam tempos de espera inadequados aos roteiros do tutorial. | `tools/soak.py` usa movimento reduzido nesses roteiros. O laço `tests/soak.txt` mantém o desenho contínuo com `--soak` em `src/main.c`. Perfis temporários independentes isolam os saves. |

A lista completa por arquivo pode ser reproduzida com `git diff --name-status c6c3f09..43caf46`. A documentação, os scripts de empacotamento e este relatório complementam o intervalo.

## Evidência técnica

- **[VERIFICADO]** GCC 16.2.1, Linux x86-64, CMake Release e Debug com `RATOS_WERROR=ON`. Release passou nos cinco testes do CTest. Foram 68.149 verificações unitárias sem falhas, incluindo exemplos da API compilados pela RatVM, custos, persistência, replay, projetos e soluções alternativas. Também passaram os oito testes Python de balanceamento e 250.000 programas gerados a partir da semente 173000000.
- **[VERIFICADO]** Os 35 roteiros em janela oculta passaram, com 42 execuções contando repetições e variações. Foram testadas quatro sequências por resolução em nove dimensões de 1024 × 768 a 3840 × 2160, incluindo 2560 × 1080. Os testes medem grade, conteúdo e atalhos. Não avaliam conforto visual. Veja [como repetir](docs/VALIDACAO.md).
- **[VERIFICADO]** Em 2.400 confrontos, os 800 pares de dados comuns à referência mantiveram os valores anteriores. Três coletas repetiram os resultados. A quarta separou os 12.812 acessos deliberadamente inválidos dos 250 limites de passos sem alterar os campos comuns. Não houve erro de execução sem classificação. P95 de 436 turnos e 760 partidas no limite. O mapa pequeno concentrou 473 delas. Veja a [análise por mapa, semente e perfil](docs/VALIDACAO-ARENA.md).
- **[PARCIAL]** Amostras sintéticas apontam diferenças entre posições e entre sementes. Os perfis têm partidas espelhadas e enfrentam a si mesmos. Não há base para afirmar equilíbrio entre jogadores. Os custos e regras permanecem iguais.

## Desempenho e distribuição

- **[PARCIAL]** O teste longo usa o binário do início da revisão gráfica (`071c692`) com o controlador corrigido de `be17db9`. Os processos são reciclados a cada cenário. Na versão `43caf46`, um ciclo curto com duas repetições e áudio concluiu em 11,7 s. O trecho de 381 quadros levou em média 17,20 ms por quadro e no máximo 19,98 ms. Os tempos de atualização de F5 e F7 foram 0,661 e 0,438 ms em média. Incluem a atualização do jogo. Não são medições isoladas do compilador ou da VM.
- **[PARCIAL]** A sessão longa de 30 minutos concluiu 9 ciclos em 1.811,0 s, com 63 processos e CRT, áudio e música ativos nos nove processos de laço. Cada processo de laço durou cerca de 196 a 199 s e desenhou 11.401 quadros, com média entre 17,21 e 17,45 ms e pico por processo entre 19,32 e 44,03 ms. Depois do aquecimento, o RSS ficou entre 127,5 e 129,1 MB, com crescimento de 24 a 28 KiB nos últimos 150 s de cada processo, e os descritores ficaram em 20 (um pico de 21). A VRAM não foi exposta pelo ambiente. O progresso retomado e os arquivos de cada ciclo foram conferidos pelo próprio controlador; não houve observação de uma única sessão de várias horas.
- **[IMPLEMENTADO, NÃO VERIFICADO]** Perfis de duas e seis horas em `tools/soak.py`. Os tempos definem a duração mínima do conjunto. Para testar um único processo por horas é preciso aumentar também as repetições e o tempo limite.
- **[BLOQUEADO PELO AMBIENTE]** Sem leitura de VRAM disponível, Windows nativo, AppImageTool ou segundo sistema limpo para instalar. Mouse físico, teclado ABNT2 e escalas reais de HiDPI precisam de verificação manual. Os testes injetam eventos em coordenadas da grade e conferem a transformação CRT separadamente.

## Critérios de liberação

- **[PARCIAL]** Repetir no executável a distribuir a sessão longa, com áudio e CRT, monitorar recursos em um único processo, retomar o progresso e investigar qualquer crescimento sustentado, travamento ou perda de dados. Conferir execução e remoção em máquina limpa para cada formato oferecido.
- **[DEPENDE DE PLAYTEST HUMANO]** Aplicar a [ficha local de playtest](docs/TREINO.md#playtest-acompanhado) com consentimento. Incluir iniciantes, estudantes de C e pessoas experientes em estruturas de dados. Registrar separadamente autonomia, ajuda, compreensão, transferência, diversão, frustração e abandono. Não há telemetria remota ou resultados humanos neste relatório.
- **[DEPENDE DE PLAYTEST HUMANO]** Antes de ampliar o grupo, verificar se as pessoas explicam por que o rato parou, recuperam uma edição e transferem a solução a outro mapa. Investigar bloqueios recorrentes e repetir os trechos corrigidos. Manter pesos, prazos e regras estáveis até haver evidência comparável.
- **[DEPENDE DE PLAYTEST HUMANO]** Escuta crítica da RAT-FM (todas as 10 faixas de Atmospheric/Liquid/Jungle DnB em 146–176 BPM e crossfades em sessões prolongadas via fones e caixas — protocolo em [AUDIO-PIPELINE.md](docs/AUDIO-PIPELINE.md)), observação de iniciantes reais na Academia R-07 (check-in de 3 perguntas, Sandbox do Editor e RatVision/Pilha) e verificação física de mouse/HiDPI nos divisores redimensionáveis.
