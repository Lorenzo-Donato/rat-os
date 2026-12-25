# RatKernel

Um kernel de verdade, pequeno o bastante para ler numa tarde. As funções que cuidam da tela, do relógio, do teclado, da memória, das tarefas e do shell são suas: `celula.c`, `escreve.c`, `numero.c`, `rola.c`, `panico.c`, `entrada.c`, `relogio.c`, `tecla.c`, `paginas.c`, `quadro.c`, `kmalloc.c`, `kfree.c`, `prepara.c`, `proxima.c`, `edita.c`, `separa.c`, `executa.c`, `mapeia.c`, `traduz.c`, `falta.c`, `pedido.c` e `carrega.c` vieram da RatStudio.

## Rodar

Aqui o código sai do jogo e vai para um compilador e uma máquina virtual do seu computador.

- **Windows**: instale com `winget install LLVM.LLVM` e `winget install SoftwareFreedomConservancy.QEMU`. Nesta pasta, rode `powershell -ExecutionPolicy Bypass -File build.ps1`.
- **Ubuntu e Debian**: `sudo apt install clang lld qemu-system-x86`, depois `sh build.sh`.
- **macOS**: `brew install llvm lld qemu`, depois `sh build.sh`.

A janela do QEMU mostra a tela do kernel. Clique nela e digite; Ctrl+Alt+G solta o mouse. No terminal aparece uma cópia, que o kernel leu de volta e mandou pela porta serial.

Para ver o seu pânico, passe `-append panic` ao `build.sh` ou `-Append panic` ao `build.ps1`. Com `fault` no lugar de `panic`, quem reclama é o processador.

## O que ler primeiro

| Arquivo | O que faz |
| --- | --- |
| `boot.S` | os primeiros passos, em assembly: cabeçalho Multiboot, pilha e a chamada de `kernel_main` |
| `kernel.ld` | onde cada parte mora na memória |
| `kernel.c` | o que o kernel faz ao acordar |
| `console.c` | o cursor, e a hora de rolar a tela |
| `panic.h`, `panic.c` | parar e dizer em que linha |
| `interrupts.c`, `vectors.S` | a tabela de interrupções, e quem atende cada uma |
| `clock.c`, `keyboard.c` | os dois aparelhos que interrompem |
| `memory.c`, `multiboot.h` | o mapa da memória, as páginas e o heap |
| `paging.c` | as tabelas de páginas, e o que fazer quando falta uma |
| `disk_boot.S`, `disk_loader.c` | o setor de boot e o carregador, que põem o kernel na memória |
| `disk.c` | ler setores; o kernel e o carregador usam o mesmo |
| `disk.ld`, `disk_image.S` | a imagem do disco, `ratkernel.img` |
| `tasks.c`, `rats.c` | trocar de tarefa, e três ratos que usam isso |
| `shell.c`, `commands.c` | a linha digitada, e o que cada comando faz |
| `notes.c` | guarda notas no heap |
| `video.h`, `aparelhos.h`, `memoria.h`, `tarefas.h`, `comandos.h`, `paginacao.h`, `disco.h` | o contrato entre o kernel e as suas funções |
| `serial.c`, `ports.h` | a conversa com um aparelho, por portas |
| `spare.c` | o mais simples no lugar das peças que faltam |
| `support.c` | `memcpy` e companhia, que o compilador espera encontrar |

## Experimente

1. Em `messages.h`, faça o kernel dizer o seu nome.
2. Mostre `lower_kib`, a memória abaixo de 1 MiB.
3. Ponha um `PANIC("aqui")` numa linha de `kernel.c`. O que a tela diz?
4. Tire a chamada de `rola` em `console.c`. O que some, e por quê?
5. Mude `BATIDAS` em `aparelhos.h` para 20. O relógio atrasa?
6. Guarde notas com `guarda` até ver um endereço se repetir. Por que ele voltou?
7. Em `rats.c`, troque `task_sleep` por um laço vazio e comprido. Os outros ratos param?
8. Crie um comando em `commands.c`: uma função e uma linha na tabela. Que tal um que diga há quanto tempo o kernel está ligado?
9. Digite `nulo`. Depois, em `paging.c`, comece o mapa em 0 no lugar de `PAGINA` e tente de novo. O que se perdeu?
10. Em `disk_boot.S`, troque `0x55` por outro número. O que a BIOS diz?

O kernel liga com `celula.c` e `escreve.c`. Cada peça nova muda algo que se vê: repita o comando `kernel` do jogo depois de cada missão. Ele traz de novo as suas funções da RatStudio. Os outros arquivos acompanham o jogo, menos os que você mudar: esses ficam como estão. Para receber a versão original de um deles, apague-o e repita o comando.
