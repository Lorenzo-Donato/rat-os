# Validação automatizada

Este documento diz o que roda sozinho para conferir o RatOS, o que a evidência atual cobre e o que ainda depende de gente. Os números históricos de balanceamento ficam em [VALIDACAO-ARENA.md](VALIDACAO-ARENA.md), na etapa em que foram medidos.

**Não houve playtest com pessoas.** Nenhum resultado abaixo é de jogador: são testes automáticos e programas que jogam. O que falta está na lista do fim.

## Ciclo local de 23/12/2026

O [relatório de prontidão](../BETA_READINESS.md) separa o que foi executado nesta rodada, o que é histórico e o que falta. A rodada usou GCC 13.3 no Ubuntu 24.04, sem placa de vídeo e com o som em uma saída nula. O Windows foi coberto pela CI e por um PC com Windows 11 e RTX 2060.

## Ciclo local de 22/12/2026

Acompanhe o escopo no [relatório local](../BETA_READINESS.md). Em Linux x86-64, o build Release e o Debug com ASan/UBSan usam GCC 16.2.1 e warnings como erros no projeto. Os roteiros de jogo injetam entradas no aplicativo e verificam a grade. O teste de janela verifica tamanho e marcadores em nove resoluções. O doccheck cruza a matriz pedagógica com a trilha e confere a cobertura das dicas.

Para repetir com um display Linux disponível e um diretório de saída novo, execute na raiz do projeto.

```sh
sh tests/play.sh build/ratos
python3 tests/layout.py build/ratos
python3 -u tools/soak.py build/ratos build/sessao.csv --profile 30m --loops 60 --audio
```

O perfil estabelece o tempo mínimo e termina o ciclo em curso. Cada ciclo abre processos independentes para tutorial, saves, missão, replay, run e retomada. O último processo repete `tests/soak.txt` com desenho de todos os quadros. Use `--profile 2h` ou `--profile 6h` para ampliar a duração total. O limite por processo é configurável por `--timeout`. O CSV registra RSS, descritores e VRAM quando exposta por DRM no Linux. Campo vazio indica ausência de medição. Uma segunda execução pede outro nome de arquivo.

## Registros de ciclos anteriores

- **Windows Release, NTFS** — passaram os quatro testes do CTest na rodada final. A recarga do histórico de batalhas (`test_battle.c`, função `test_records`) falhou em uma execução anterior. As 67.767 verificações passaram tanto na pasta temporária isolada quanto na repetição na pasta original. A causa da falha isolada ficou indeterminada.
- **Ubuntu no WSL2** — passaram os cinco testes do CTest, incluindo a comparação diferencial com GCC. Na versão então testada, 31 roteiros gráficos em Xvfb sem áudio passaram, com quatro repetições adicionais da retomada de uma run e três de telas em grades alternativas.
- **Integração contínua:** a execução [50633034785](https://github.com/Lorenzo-Donato/rat-os/actions/runs/50633034785), do commit `355c24e` na `main`, passou inteira, nos trabalhos `linux`, `windows`, `sanitizers`, `package / linux`, `package / windows` e `package / checksums`. O trabalho `linux` inclui os roteiros gráficos com Xvfb.

O histórico é da `main`; cada mudança é validada de novo pela execução que acompanha o seu PR.

## Falhas de gravação

Com Python disponível, rode `ctest --test-dir build -C Release -R save_faults --output-on-failure`. O CTest usa uma compilação isolada de `files.c` com injeção de falhas. O jogo distribuído não inclui esses controles.

O teste cria arquivos em pastas temporárias e lê cada resultado em outro processo. Injeta falta de espaço na abertura, escrita parcial, sincronização, fechamento, rotação e publicação. Também interrompe o processo depois da escrita parcial, da sincronização do temporário, da rotação e da publicação. No Linux, `/dev/full` provoca um erro real de escrita sem consumir o espaço do usuário.

O leitor prefere o principal, depois o backup e por último um temporário íntegro. Antes de publicar, o escritor sincroniza os dados com `_commit` no Windows, `fsync` no Linux e `F_BARRIERFSYNC` no macOS. As trocas usam `MoveFileEx` com escrita direta no Windows e `rename` com sincronização do diretório no Linux. Se o temporário já existe, a tentativa usa `.new` para preservar o conteúdo anterior durante a escrita. Se o arquivo já tem o mesmo texto e já existe um `.bak`, nada é gravado.

Os 54 cenários passaram em NTFS, ext4 e tmpfs. Eles cobrem a primeira gravação, um save normal, apenas backup, apenas temporário, principal corrompido com backup e esse último caso com temporário incompleto. Em cada cenário, o teste compara o conteúdo recuperado e verifica se é possível gravar novamente.

`tests/crash_recovery.py` faz a mesma pergunta ao jogo inteiro: mata o processo depois do check-in da Academia, de mudar uma configuração, de vencer um capítulo, de acertar um problema do Catálogo e com código digitado mas nunca rodado, e confere tudo num processo novo. Depois mata o jogo em momentos sorteados de uma sessão variada. Código sem rodar é gravado assim que a digitação para por um instante; o que foi digitado depois da última gravação se perde.

A simulação cobre interrupções de processo por arquivo. Ela não desliga o computador, não descarta o cache do dispositivo e não garante que vários arquivos do mesmo slot sejam atualizados juntos.

## O que roda sozinho

| Camada | Onde | O que cobre |
| --- | --- | --- |
| `save_faults` | CTest com Python | Falhas de gravação, retomada em processo novo e nova tentativa |
| `unit` | CTest, Linux, Windows e macOS | a suíte unitária: RatVM, memória, tipos, Arena, batalhas, run, replay, worktree, saves, missões, trilha, editor, manual, ferramentas |
| `integration` | CTest, Linux, Windows e macOS | `tests/integration.c`: jornadas por vários módulos e pelo disco, sem janela. Resolver uma missão, lutar com o projeto do terminal, deixar uma partida no meio, fechar, reabrir e conferir; dois saves que não se misturam; e a Arena igual para quem nunca abriu a campanha e para quem terminou tudo |
| `architecture` | CTest, quando há Python | `tools/archcheck.py`: camadas, ciclos, fronteiras e complexidade ([abaixo](#arquitetura)) |
| `architecture_rules` | CTest, quando há Python | `tests/test_archcheck.py`: cada regra de arquitetura pega um exemplo que a quebra |
| `generated` | CTest, Linux, Windows e macOS | programas C17 gerados em sementes fixas, rodados na RatVM |
| `differential` | CTest, Linux e macOS (lá sem `threads.c`: a biblioteca da Apple não tem `threads.h`) | os 33 programas de `tests/c` na RatVM e no compilador do sistema, com `-fsanitize=address,undefined` e `-fwrapv`, comparando saída e retorno |
| `kernel_boot` | CTest com QEMU e um compilador; na CI, obrigatório no Linux, no Windows e no macOS | monta o RatKernel como o jogo faz, compila com clang, com o GCC do sistema e, na CI Linux, também com o GCC 14, inicia no QEMU e confere o que as funções do jogador deixaram na tela. No Windows, usa o `build.ps1` com o LLVM e também o deixa iniciar o QEMU sozinho, como o jogador faria |
| `sanitizers` | CI Linux | `unit` e `generated` compilados com ASan + UBSan (`-fno-sanitize-recover`), com detecção de vazamento e pilha no erro |
| `docs` | CTest, quando há Python | este conjunto de documentos: links, âncoras, contagens que o código determina e a referência da RatVM |
| série variável do gerador | CI Linux | `vm_generated` com a semente derivada do número da execução, mais `generated_diff.py` contra GCC e Clang |
| balanceamento | CI Linux | `tests/test_balance.py`, os oito testes das ferramentas de equilíbrio |
| roteiros de jogo | CI Linux, sob xvfb, CI Windows, com OpenGL por software, e CI macOS, em Apple Silicon e em Intel | os 73 roteiros de `tests/play`, com entradas roteirizadas; os sete em inglês falham se uma tela mostrar português |
| sem janela | CI Linux, sem rede | configuração com `-DRATOS_BUILD_GAME=OFF`, compilação e CTest completo sem raylib |
| queda do processo | CI Linux, sob xvfb | `tests/crash_recovery.py`: `SIGKILL` depois de cada tipo de progresso e em momentos aleatórios, com a retomada em processo novo |
| capturas | CI Linux, sob xvfb | 14 capturas de tela do boot à Arena, em PT e EN |
| pacotes | `package.yml` | zip, tar.gz, AppImage, `.exe`, instalador e `.dmg`; smoke test de cada um; instalação e desinstalação |

O `package.yml` roda a partir de cada push e PR. O smoke test dos pacotes executa código de jogador a partir de outro diretório: um programa correto, um laço infinito barrado pelo limite de passos, um erro de sintaxe diagnosticado e `system()` recusada. No Linux a janela do jogo é testada de forma obrigatória sob xvfb; no Windows os runners não têm GPU, então a CI põe o OpenGL por software do Mesa ao lado de uma cópia do jogo (`scripts/ci_mesa.sh`, com `GALLIUM_DRIVER=llvmpipe`). Esses arquivos não entram nos pacotes. O instalador do Windows é instalado, testado com a janela e desinstalado, conferindo que `%APPDATA%\RatOS` sobrevive; os artefatos levam `SHA256SUMS.txt`.

## Fuzzing e comparação diferencial

`tests/vm_generated.c` gera programas C válidos e determinísticos: uma função auxiliar e um `main` com 2 a 11 operações sobre uma variável `x`, um vetor `v[1]` ou um ponteiro de `malloc`, usando dez operadores, atribuições compostas e chamadas. Para uma divergência, a mesma semente reproduz o mesmo programa.

- Na série iniciada em 4511000, o GCC e a RatVM produziram a mesma saída em 2048 programas gerados. O gerador também verifica o retorno e os blocos pendentes na RatVM. Os programas fixos são comparados por saída e retorno.
- A CI varia o começo da série e compara com GCC e Clang.

O gerador também exercita union com laços e desvios limitados, além de macros com parâmetros e vetores de bool. As referências numéricas usam aritmética de 32 bits sem sinal. Para reproduzir uma semente antiga, use a revisão do gerador que a produziu. Erros de sintaxe, uso inválido de memória e os limites da VM ficam com a suíte unitária, que tem casos escritos para cada um. Estender o gerador a mais estruturas de controle continua em aberto.

## Sessões longas

`tools/soak_single.py` mantém **um único processo** do jogo aberto, com CRT, áudio e RAT-FM obrigatórios. As teclas chegam por um pipe, uma volta de cada vez: estação do rádio, RatStudio com erro de compilação e RatVision, manual, mudança de resolução, Academia, um capítulo da História, um problema do Catálogo e uma batalha 12 × 12 completa com replay. Cada volta confere o que as anteriores salvaram, e no fim um processo novo abre o mesmo save. O relatório traz memória, threads, descritores e CPU a cada 5 segundos, com a inclinação por hora depois do aquecimento. Roda no Linux e no Windows e precisa de um display e de um dispositivo de áudio (no Linux, um destino nulo do PulseAudio serve). Com `--mute`, tudo toca no volume zero. No Windows, a ferramenta impede que o PC durma por falta de uso e que a tela apague enquanto ela roda, sem mudar nenhuma configuração. Fechar a tampa, o botão de desligar e a bateria no fim continuam valendo. No Windows, a memória que vale é a privada (`private_kib`), porque o sistema recolhe a memória residente de janelas ocultas.

```sh
pulseaudio --start && pactl load-module module-null-sink
xvfb-run -a -s "-screen 0 1920x1080x24" python3 tools/soak_single.py build/ratos build/sessao --seconds 7200
```

`tools/soak.ps1` roda muitas partidas num processo só e amostra a memória, para ver se ela cresce:

```powershell
./tools/soak.ps1 -Seeds 100 -Size 12 -First 5001
./tools/soak.ps1 -Seeds 80 -Size 32 -First 9101 -Rival 9 -Profiles 10
./tools/soak.ps1 -Seeds 36 -Size 64 -First 12001 -Rival 5 -Profiles 10
./tools/soak.ps1 -Seconds 7200 -Size 32 -First 21001 -Rival 9 -Profiles 10
```

O primeiro comando usa a Engenheira em 15 partidas por semente. O segundo usa o Oráculo e o terceiro usa a Saqueadora em 19 partidas por semente. O script confere a contagem de 2 × Profiles − 1 por semente, com o espelho uma vez. O ensaio falha se houver erro de programa fora do perfil 0, a Distraída. Para comparar versões, indique em -BinaryPath o caminho relativo do executável de referência. Ele grava `matches.csv`, `memory.csv` e `errors.txt` numa pasta nova em `build/`. As amostras são aproximadamente por segundo e podem perder picos curtos.

O último comando fixa a duração mínima em duas horas. Escolha -Seconds ou -Seeds. O programa termina todos os confrontos da semente em andamento. O script verifica o tempo decorrido, os pares, as sementes, os turnos e os erros. A CI do Windows faz uma execução curta do mesmo modo. Ao comparar sessões de duração fixa, use apenas sementes completas em comum e mantenha os mesmos limites de turnos.

Na medição de referência, 480 partidas de 32 × 32 reuniram 122377 turnos em 181,38 s, com a memória privada entre 11550720 e 11554816 bytes. Em 12 × 12, sementes de 5001 a 5100 deram 1500 partidas e 211689 turnos em 320,84 s, com a memória privada variando 68 KiB e um pico de conjunto de trabalho de 13697024 bytes. A janela é curta demais para descartar crescimento em sessões de horas, e a medição cobre a simulação sem janela e sem áudio.

## Empacotamento e instalação

- **Linux:** build Release, CTest, roteiros de jogo, pacote portátil `.tar.gz`, AppImage, smoke test dos dois (com a janela como passo obrigatório sob xvfb) e somas de verificação.
- **Windows:** build Release, CTest, zip portátil, instalador Inno Setup, smoke test dos dois com a janela, instalação, execução e desinstalação, conferindo que os saves em `%APPDATA%\RatOS` ficam.
- **macOS:** build Release único para Apple Silicon e Intel, CTest, roteiros, `.dmg` com assinatura local e smoke test do app copiado de dentro dele, com a janela. O mesmo arquivo, a suíte unitária e os roteiros rodam depois em um Mac Intel. Falta testar o aviso do Gatekeeper em um download feito pelo navegador, telas Retina, som e teclado de verdade.
- **Somas:** o trabalho de checksums confere `SHA256SUMS.txt` contra os cinco arquivos.

A validação de pacote cobre a árvore do runner, não uma máquina limpa de verdade nem cada versão de Windows ou de Linux suportada.

## Documentação

`tools/doccheck.py` roda como o teste `docs` do CTest e falha quando:

- um link interno ou uma âncora de Markdown não existe (a única exceção é `../../releases`, que aponta para a página de Releases do GitHub, fora do repositório);
- uma contagem dita nos documentos diverge do que o código tem: etapas da trilha, missões, campos e lições, classes, obras, itens, vocações, jeitos de vencer, pesquisas, rodadas, feitiços, rivais, programas de `tests/c`, roteiros de `tests/play` e testes de balanceamento;
- `docs/C17.md` deixa de citar um limite `VM_*` de `src/vm/vm.h` (ou cita outro valor), uma função `vm_*` da API do hospedeiro, uma função da biblioteca ou um formato de `printf`;
- um documento de `docs/` ou um ADR não está no índice da sua pasta;
- um documento atual deixa de apontar para [C17](C17.md) ou para este arquivo, ou uma frase antiga que já foi corrigida volta.

Ele confere consistência dos documentos com o código e entre eles; não executa o jogo.

## Arquitetura

`tools/archcheck.py` lê o código e falha quando uma mudança quebra uma destas regras:

- **Camadas:** cada pasta de `src/` só inclui as que a tabela `LAYERS` permite. A tabela não pode ter ciclo. `term/` não conhece ninguém, e `vm/` só conhece os textos (`core/i18n.h`). Um cabeçalho `*_parts.h` é interno à sua pasta.
- **Ciclos:** nenhum arquivo inclui a si mesmo por meio de outros.
- **Fronteiras:** a raylib fica na janela, no desenho do terminal e no som; o sistema operacional, em quatro arquivos; e só `src/core/process.c` inicia outro programa. O código do jogador roda sempre na RatVM.
- **Partidas repetíveis:** `src/vm/` e `src/arena/` não leem o relógio nem usam `rand()`.
- **RatKernel:** `kernel/` não inclui nada do jogo.
- **Saves separados:** todo módulo que guarda algo do save aberto é avisado quando outro abre.
- **Compilação:** todo `.c` de `src/` pertence a algum alvo do CMake.
- **Complexidade:** uma função nova tem no máximo 15 caminhos (complexidade ciclomática, com um `switch` valendo um).

As decisões estão nos ADRs [0015](adr/0015-dependencias-entre-modulos.md) e [0016](adr/0016-limite-de-complexidade.md). O que já quebrava uma regra quando ela foi escrita é uma dívida conhecida: as inclusões em `LAYER_DEBTS` e `PARTS_DEBTS`, no próprio arquivo, e as funções em `tools/complexity.txt`. Uma dívida pode diminuir, nunca crescer. Depois de simplificar uma função da lista, rode `python3 tools/archcheck.py --update`.

## Limites do que foi validado

- **Sem playtests.** Ninguém de fora jogou a trilha, uma batalha, a conquista ou uma run. Ritmo, clareza e dificuldade para gente continuam sem evidência.
- A execução local atual usou Linux e GCC. Na CI, o Windows roda sem placa de vídeo nem som. Um PC com Windows 11 rodou os mesmos testes em 23/12/2026.
- **Máquina limpa:** a instalação é testada nos runners da CI; não houve inspeção manual de um sistema limpo neste ciclo.
- Os testes gráficos usam janela oculta e desenho por software. A sessão longa em um só processo rodou assim, no Linux. Falta medir a VRAM e o tempo por quadro com placa de vídeo.
- **Gerador** — as estruturas de controle são limitadas. Recursão e laços arbitrários ficam fora da geração aleatória.
- **Sanitizadores:** o trabalho `sanitizers` do CI roda `unit` e `generated` com ASan/UBSan em Linux; a comparação diferencial usa os mesmos sanitizadores, e o runner Windows compila com MSVC sem eles.
- **Equilíbrio:** as matrizes usam programas escritos por quem fez o jogo, não jogadores.
- Em `tests/test_materials.c`, test_examples compila os exemplos cadastrados e test_api_costs compara os preços aplicáveis nas duas línguas. Compilar um trecho não comprova seu resultado em todos os mapas.
- **Formatos:** a leitura de partidas antigas depende da ABI. A versão 5 usa texto e checksum. Para verificar entre plataformas, gere o mesmo perfil com 18-run em cada sistema, compare saves/1/run.dat e execute 19-run-guardada no sistema oposto com uma cópia de cada perfil.

## Como repetir

Na raiz do projeto, depois de compilar:

```powershell
ctest --test-dir build -C Release --output-on-failure
python -B tests/test_balance.py
python -B tools/doccheck.py
```

```sh
ctest --test-dir build --output-on-failure
python3 -B tests/test_balance.py
xvfb-run -a ./tests/play.sh ./build/ratos
sh tests/differential.sh ./build/ratvm gcc tests/c
```

Os comandos de balanceamento e a matriz pareada estão em [FRONTIER.md](FRONTIER.md#campeonatos); os do gerador, em [TREINO.md](TREINO.md#comparações-reproduzíveis); o subconjunto de C, em [C17.md](C17.md).
