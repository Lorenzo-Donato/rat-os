# RatKernel

O destino da trilha: o jogador inicia no QEMU um kernel que usa o código dele. Este documento diz como as partes se ligam e o que falta. O andamento está no [roadmap](ROADMAP.md#f6-ratkernel-checklist).

## Como se joga

1. O ato 11 da RatStudio tem 22 missões. Cinco são da tela: `celula` monta uma célula da tela, `escreve` põe um texto na memória da tela, `numero` transforma um número em texto, `rola` sobe a tela uma linha e `panico` mostra o motivo e o lugar de um erro sem volta. Três são das interrupções: `entrada` preenche uma linha da tabela, `relogio` transforma batidas em horas e `tecla` transforma o número de uma tecla em letra. Quatro são da memória: `paginas` conta as páginas livres, `quadro` escolhe uma, `kmalloc` a reparte e `kfree` recebe de volta. Duas são das tarefas: `prepara` monta a pilha de uma tarefa nova e `proxima` escolhe quem roda. Três são do shell: `edita` cuida da linha digitada, `separa` a corta em palavras e `executa` procura o comando e o chama. Três são da paginação: `mapeia` liga um endereço a uma página, `traduz` refaz o caminho do processador e `falta` resolve um acesso que não achou página. Duas são do disco: `pedido` diz a ele que setores ler e `carrega` põe o programa na memória.
2. Na mesa, `kernel` mostra o estado de cada peça. Com as duas primeiras aceitas, o jogo escreve a pasta `ratkernel-N`, na pasta de dados do jogo (N é o número do save), e copia o comando que a compila.
3. No terminal do computador, esse comando compila o kernel e abre o QEMU.

| Sistema | Instalar | Rodar, na pasta |
| --- | --- | --- |
| Windows | `winget install LLVM.LLVM` e `winget install SoftwareFreedomConservancy.QEMU` | `powershell -ExecutionPolicy Bypass -File build.ps1` |
| Ubuntu e Debian | `sudo apt install clang lld qemu-system-x86` | `sh build.sh` |
| macOS | `brew install llvm lld qemu` | `sh build.sh` |

No Linux, `build.sh` também aceita gcc e ld no lugar de clang e lld.

Para ver o pânico, passe `-append panic` ao `build.sh`, ou `-Append panic` ao `build.ps1`. Com `fault` no lugar de `panic`, o kernel executa uma instrução que não existe.

O comando `kernel` pode ser repetido. As peças seguem a RatStudio, e a versão anterior de cada uma fica ao lado, como `.bak`. Os outros arquivos acompanham a versão e o idioma do jogo, menos os que o jogador mudou: esses são dele. `ratkernel.stamps` guarda a soma do que o jogo escreveu, e é por ela que se sabe quem mudou. Apagar o save não apaga a pasta.

## Uma peça de cada vez

O kernel liga com `celula` e `escreve`. No lugar das outras, `kernel/spare.c` tem funções `weak`, o mais simples que deixa o kernel ligar; quando a peça do jogador entra na pasta, o ligador fica com ela.

| Peça | Sem ela | Com ela |
| --- | --- | --- |
| `numero` | os números saem como `?` | decimal e hexadecimal |
| `rola` | cabem só 8 bits na lista, e o que passa do fim cai na última linha | a lista vai a 32 bits e a tela sobe |
| `panico` | só o motivo, no meio do texto antigo | tela vermelha, com arquivo e linha |
| `entrada` | sem interrupções: o kernel mostra a tela e dorme | erros do processador, relógio e teclado |
| `relogio` | `????????` no canto | as horas |
| `tecla` | `?` a cada tecla | a letra |
| `paginas` | `Paginas livres: 0` | quantas a máquina tem |
| `quadro` | o kernel não guarda nada | Enter tenta guardar a linha |
| `kmalloc` | `Sem memoria para guardar.` | o endereço da linha guardada |
| `kfree` | os bytes livres só diminuem | da quinta linha em diante, os endereços se repetem |
| `prepara` | uma tarefa só, sem ratos | três ratos parados no canto |
| `proxima` | a vez nunca passa: os ratos sobem com o texto e somem | os ratos correm |
| `edita` | o que se digita errado fica | a tecla de apagar funciona |
| `separa` | a linha inteira vira uma nota no heap | o convite `rato>` aparece, mas nenhum comando é conhecido |
| `executa` | `Nao conheco: ajuda` | os comandos rodam |
| `mapeia` | `nulo` lê o que houver no endereço 0 | `nulo` vira pânico, com o endereço tocado |
| `traduz` | `fisico` não acha página nenhuma | `fisico b8000` diz aonde o endereço leva |
| `falta` | o heap é uma página, e `enche` não cabe | o heap tem 1 MiB, e `enche` faz as páginas em uso crescerem |
| `pedido` | `disco 0`: `O disco nao respondeu.` | `disco 0` mostra o setor de boot |
| `carrega` | `Carregado por: qemu` | a máquina inicia pelo disco: `Carregado por: RatLoader` |

Uma peça que deixou de ser aceita não entra na pasta: a versão boa que estava lá continua.

## A fronteira com a RatVM

O jogo continua sem entregar o código do jogador a um compilador. Ele julga as peças na RatVM e escreve uma pasta. Compilar é um passo do jogador, fora do jogo.

Para uma peça aceita na RatVM também compilar para o kernel, as missões do ato 11 recusam o que precisa de um sistema embaixo: `printf`, `malloc`, `strlen` e afins, `ler()`, threads e os cabeçalhos deles (`NEED_FREESTANDING`). Sobram os cabeçalhos que só definem nomes, como `stdint.h`. Antes de escrever a pasta, o jogo ainda compila as prontas juntas na RatVM, porque duas funções auxiliares com o mesmo nome só brigam quando se encontram.

Uma peça aceita ainda pode dar um aviso do compilador que a RatVM não dá. A RatVM também define casos que C deixa em aberto; veja [as divergências](C17.md#divergências-em-relação-ao-c17).

## O código

| Onde | O que faz | O que conhece |
| --- | --- | --- |
| `kernel/` | o kernel: boot Multiboot, tela, serial e os scripts | nada do jogo |
| `cmake/embed.cmake` | leva os arquivos de `kernel/` para dentro do executável | os arquivos |
| `src/kernel/files.c` | entrega cada arquivo no idioma do jogador | os arquivos embutidos |
| `src/kernel/parts.c` | quais missões são peças, e se estão prontas | missões e RatVM |
| `src/kernel/build.c` | junta as duas coisas numa pasta | saves e arquivos |
| `src/kernel/stamps.c` | o que o jogo escreveu por último na pasta | nomes e somas |
| `src/scenes/terminal_kernel.c` | o comando `kernel` | só o resultado de `build.c` |
| `src/core/campaign_kernel.c`, `teaching_kernel.c` | as missões e o que R-07 ensina nelas | como as outras missões |

O contrato entre o kernel e o jogador são `kernel/video.h`, para a tela, `kernel/aparelhos.h`, para as interrupções, `kernel/memoria.h`, para a memória, `kernel/tarefas.h`, para as tarefas, `kernel/comandos.h`, para o shell, `kernel/paginacao.h`, para a paginação, e `kernel/disco.h`, para o disco. Uma peça nova pede uma função num deles, uma missão, uma linha em `parts.c` e o mais simples dela em `spare.c`.

Os comentários de `kernel/` vêm nos dois idiomas, em linhas marcadas com `@pt` e `@en`, e a pasta do jogador só recebe um deles.

## O que o kernel faz hoje

Liga de dois jeitos. Sem as duas peças do disco, ou com `-append`, o QEMU o carrega pelo Multiboot. Com elas, a BIOS lê o primeiro setor de `ratkernel.img`, e `disk_boot.S` e `disk_loader.c` fazem o resto: pedem à BIOS o mapa da memória, entram em modo protegido, leem o arquivo do kernel com `pedido`, colocam-no com `carrega` e pulam para ele com os mesmos dados que o Multiboot daria. Por isso o kernel é um só.

Em 32 bits, monta uma pilha de 16 KiB, limpa a tela da VGA, lista os 32 bits de um número (o que já faz a tela rolar), mostra uma saudação, o endereço da tela e a memória da máquina. Depois lê a tela de volta e a manda pela porta serial: é assim que `tests/kernel_boot.py` confere, sem janela, o que as funções do jogador gravaram em `0xB8000`.

O console (`console.c`) guarda o cursor e decide quando rolar; `rola` só move as linhas. O pânico (`panic.c`) recebe de `PANIC(motivo)` o arquivo e a linha, chama `panico` e para o processador com as interrupções desligadas. Ele não usa o cursor nem `say`, então funciona mesmo se o defeito estiver ali.

Daí em diante, dorme e só acorda quando um aparelho chama. `interrupts.c` monta a tabela e não conhece aparelho nenhum: `clock.c` e `keyboard.c` registram nele as suas funções. A interrupção do teclado põe letras numa fila circular, e o laço do kernel as tira; o relógio só soma. Um erro do processador, como uma instrução inválida, vira pânico com o número da exceção e o endereço. O teste também digita no QEMU e lê a memória da tela por fora.

A tabela de teclas é a do teclado americano, sem acentos, e o shift só muda as letras. A tecla de apagar não tem letra na tabela: `keyboard.c` a entrega como `APAGA`.

`memory.c` lê o mapa do Multiboot, separa até 1024 páginas depois do fim do kernel e pede uma a `quadro` para ser o heap. `notes.c` é quem usa: guarda cada nota no heap e devolve a mais antiga das quatro. Sem `falta`, o heap é uma página só.

`paging.c` monta o diretório com `mapeia` e liga a paginação. Do segundo ao último endereço do kernel, cada um leva a ele mesmo; a página 0 fica de fora, e o código e os textos são só de leitura. O heap mora em `0xC0000000`, um endereço que a máquina não tem: quando alguém o toca, o processador para com a exceção 14, `interrupts.c` chama `falta`, e a instrução é repetida. O que `falta` recusa vira pânico. As tarefas dividem o mesmo diretório.

`tasks.c` guarda até oito tarefas, cada uma com uma página de pilha. A cada batida do relógio, `interrupts.c` entrega a pilha interrompida e volta com a que `proxima` escolheu; `vectors.S` só troca o ponteiro da pilha. O laço do kernel é a tarefa 0. `rats.c` cria as outras três: a mesma função, com um `x` em cada pilha. Como a troca pode cair no meio de qualquer coisa, quem mexe na tela desliga as interrupções por um instante (`cpu_lock`). As tarefas dividem a mesma memória: não há processos nem modo usuário.

`shell.c` junta a linha com `edita`, a corta com `separa` e a entrega a `executa`, com a tabela de `commands.c`. Ele não sabe que comandos existem. Um comando novo é uma função e uma linha nessa tabela. O shell roda na tarefa 0, dentro do kernel: não há programas para carregar.
