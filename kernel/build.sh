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
elif command -v gcc >/dev/null && command -v ld >/dev/null; then
    cc="gcc -m32"
    link="ld"
else
    echo "RatKernel: clang + lld | gcc + ld ?" >&2
    exit 1
fi

objects=""
for source in boot.S *.c; do
    # shellcheck disable=SC2086
    $cc $FLAGS -c "$source" -o "${source%.*}.o"
    objects="$objects ${source%.*}.o"
done
# shellcheck disable=SC2086
$link -m elf_i386 -T kernel.ld -z noexecstack -o ratkernel.elf $objects
echo "ratkernel.elf"

if [ "$1" = "--build-only" ]; then
    exit 0
fi
if ! command -v qemu-system-i386 >/dev/null; then
    echo "RatKernel: qemu-system-i386 ?" >&2
    exit 1
fi
exec qemu-system-i386 -kernel ratkernel.elf -serial stdio "$@"
