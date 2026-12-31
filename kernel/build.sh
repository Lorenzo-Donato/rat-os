#!/bin/sh
# @pt Compila o RatKernel e o inicia no QEMU. Com --build-only, só compila.
# @pt O resto vai para o QEMU: -append panic faz o kernel entrar em pânico.
# @pt Precisa de clang e lld, ou de gcc e ld (binutils), e do qemu-system-i386.
# @en Compiles RatKernel and starts it in QEMU. With --build-only, only compiles.
# @en The rest goes to QEMU: -append panic makes the kernel panic.
# @en Needs clang and lld, or gcc and ld (binutils), and qemu-system-i386.
set -e
cd "$(dirname "$0")"

# @pt Sem biblioteca, sem SSE (o kernel ainda não o ligou) e sem endereços móveis.
# @en No library, no SSE (the kernel has not turned it on) and no movable addresses.
FLAGS="-std=c17 -Wall -Wextra -O2 -march=i686 -mno-sse -mno-mmx -ffreestanding -fno-stack-protector -fno-pic -fno-pie"

if command -v clang >/dev/null && command -v ld.lld >/dev/null; then
    cc="clang --target=i386-unknown-none-elf"
    link="ld.lld"
elif [ "$(uname)" = Darwin ]; then
    # @pt No Mac, gcc e ld são os da Apple, que não fazem um kernel ELF.
    # @en On a Mac, gcc and ld are Apple's, which do not make an ELF kernel.
    echo "RatKernel: brew install lld qemu" >&2
    exit 1
elif command -v gcc >/dev/null && command -v ld >/dev/null; then
    cc="gcc -m32"
    link="ld"
else
    echo "RatKernel: clang + lld | gcc + ld ?" >&2
    exit 1
fi

# @pt disk_* é o carregador, que mora no disco e não faz parte do kernel.
# @en disk_* is the loader, which lives on the disk and is not part of the kernel.
objects=""
for source in *.S *.c; do
    case $source in disk_*) continue ;; esac
    # shellcheck disable=SC2086
    $cc $FLAGS -c "$source" -o "${source%.*}.o"
    objects="$objects ${source%.*}.o"
done
# shellcheck disable=SC2086
$link -m elf_i386 -T kernel.ld -z noexecstack -o ratkernel.elf $objects
echo "ratkernel.elf"

# @pt O carregador usa estas peças do kernel, e o kernel vai dentro da imagem.
# @en The loader uses these parts of the kernel, and the kernel goes in the image.
objects="disk.o celula.o escreve.o spare.o support.o"
for part in pedido carrega; do
    if [ -f "$part.c" ]; then objects="$objects $part.o"; fi
done
for source in disk_*.S disk_*.c; do
    # shellcheck disable=SC2086
    $cc $FLAGS -c "$source" -o "${source%.*}.o"
    objects="$objects ${source%.*}.o"
done
# shellcheck disable=SC2086
$link -m elf_i386 -T disk.ld -z noexecstack --oformat binary -o ratkernel.img $objects
echo "ratkernel.img"

if [ "$1" = "--build-only" ]; then
    exit 0
fi
if ! command -v qemu-system-i386 >/dev/null; then
    echo "RatKernel: qemu-system-i386 ?" >&2
    exit 1
fi
# @pt Com as suas duas peças do disco, a máquina inicia por ele. Sem elas, ou
# @pt com -append, que só o QEMU sabe entregar, o QEMU carrega o kernel.
# @en With your two parts of the disk, the machine starts from it. Without them,
# @en or with -append, which only QEMU can deliver, QEMU loads the kernel.
kernel="-kernel ratkernel.elf"
if [ -f pedido.c ] && [ -f carrega.c ]; then
    case " $* " in *" -append "*) ;; *) kernel="" ;; esac
fi
# shellcheck disable=SC2086
exec qemu-system-i386 $kernel -drive file=ratkernel.img,format=raw,if=ide -serial stdio "$@"
