# RatKernel

A real kernel, small enough to read in an afternoon. The functions behind the screen, the clock, the keyboard, the memory, the tasks and the shell are yours: `celula.c`, `escreve.c`, `numero.c`, `rola.c`, `panico.c`, `entrada.c`, `relogio.c`, `tecla.c`, `paginas.c`, `quadro.c`, `kmalloc.c`, `kfree.c`, `prepara.c`, `proxima.c`, `edita.c`, `separa.c`, `executa.c`, `mapeia.c`, `traduz.c`, `falta.c`, `pedido.c` and `carrega.c` came from RatStudio.

## Running it

Here your code leaves the game and goes to a compiler and a virtual machine on your computer.

- **Windows**: install with `winget install LLVM.LLVM` and `winget install SoftwareFreedomConservancy.QEMU`. In this folder, run `powershell -ExecutionPolicy Bypass -File build.ps1`.
- **Ubuntu and Debian**: `sudo apt install clang lld qemu-system-x86`, then `sh build.sh`.
- **macOS**: `brew install llvm lld qemu`, then `sh build.sh`.

The QEMU window shows the kernel's screen. Click on it and type; Ctrl+Alt+G lets the mouse go. The terminal shows a copy, which the kernel read back and sent through the serial port.

To see your panic, pass `-append panic` to `build.sh` or `-Append panic` to `build.ps1`. With `fault` instead of `panic`, it is the processor that complains.

## What to read first

| File | What it does |
| --- | --- |
| `boot.S` | the first steps, in assembly: Multiboot header, stack and the call to `kernel_main` |
| `kernel.ld` | where each part lives in memory |
| `kernel.c` | what the kernel does when it wakes up |
| `console.c` | the cursor, and when to scroll the screen |
| `panic.h`, `panic.c` | stopping, and telling at which line |
| `interrupts.c`, `vectors.S` | the interrupt table, and what answers each one |
| `clock.c`, `keyboard.c` | the two devices that interrupt |
| `memory.c`, `multiboot.h` | the memory map, the pages and the heap |
| `paging.c` | the page tables, and what to do when a page is missing |
| `disk_boot.S`, `disk_loader.c` | the boot sector and the loader, which put the kernel in memory |
| `disk.c` | reading sectors; the kernel and the loader use the same one |
| `disk.ld`, `disk_image.S` | the disk image, `ratkernel.img` |
| `tasks.c`, `rats.c` | changing tasks, and three rats that use it |
| `shell.c`, `commands.c` | the line you type, and what each command does |
| `notes.c` | keeps notes in the heap |
| `video.h`, `aparelhos.h`, `memoria.h`, `tarefas.h`, `comandos.h`, `paginacao.h`, `disco.h` | the contract between the kernel and your functions |
| `serial.c`, `ports.h` | talking to a device, through ports |
| `spare.c` | the simplest thing in the place of missing parts |
| `support.c` | `memcpy` and friends, which the compiler expects to find |

## Try it

1. In `messages.h`, make the kernel say your name.
2. Show `lower_kib`, the memory below 1 MiB.
3. Put a `PANIC("here")` on a line of `kernel.c`. What does the screen say?
4. Take out the call to `rola` in `console.c`. What goes missing, and why?
5. Change `BATIDAS` in `aparelhos.h` to 20. Does the clock run slow?
6. Keep notes with `keep` until an address comes back. Why did it?
7. In `rats.c`, trade `task_sleep` for a long empty loop. Do the other rats stop?
8. Make a command in `commands.c`: a function and a line in the table. What about one that tells how long the kernel has been on?
9. Type `null`. Then, in `paging.c`, start the map at 0 instead of `PAGINA` and try again. What was lost?
10. In `disk_boot.S`, trade `0x55` for another number. What does the BIOS say?

The kernel starts with `celula.c` and `escreve.c`. Each new part changes something you can see: repeat the game's `kernel` command after each mission. It brings your RatStudio functions again. The other files follow the game, except the ones you change: those stay as they are. To get the original of one of them back, delete it and repeat the command.
