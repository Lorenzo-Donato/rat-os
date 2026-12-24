# RatKernel

A real kernel, small enough to read in an afternoon. The three functions that put text on the screen are yours: `celula.c`, `escreve.c` and `numero.c` came from RatStudio.

## Running it

Here your code leaves the game and goes to a compiler and a virtual machine on your computer.

- **Windows**: install with `winget install LLVM.LLVM` and `winget install SoftwareFreedomConservancy.QEMU`. In this folder, run `powershell -ExecutionPolicy Bypass -File build.ps1`.
- **Ubuntu and Debian**: `sudo apt install clang lld qemu-system-x86`, then `sh build.sh`.
- **macOS**: `brew install llvm lld qemu`, then `sh build.sh`.

The QEMU window shows the kernel's screen. The terminal shows a copy, which the kernel read back and sent through the serial port.

## What to read first

| File | What it does |
| --- | --- |
| `boot.S` | the first steps, in assembly: Multiboot header, stack and the call to `kernel_main` |
| `kernel.ld` | where each part lives in memory |
| `kernel.c` | what the kernel does when it wakes up |
| `video.h` | the contract between the kernel and your three functions |
| `serial.c`, `ports.h` | talking to a device, through ports |
| `support.c` | `memcpy` and friends, which the compiler expects to find |

## Try it

1. In `messages.h`, make the kernel say your name.
2. Show `lower_kib`, the memory below 1 MiB.
3. Write more than 25 lines. What is missing for the screen to scroll?

The game's `kernel` command brings your three RatStudio functions again. What you change in the other files stays as it is. To get the original of one of them back, delete it and repeat the command.
