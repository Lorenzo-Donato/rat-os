/* @pt Onde cada parte do kernel mora na memória. Abaixo de 1 MiB ficam a BIOS */
/* @pt e a tela (0xB8000); por isso ele começa em 1 MiB. */
/* @en Where each part of the kernel lives in memory. Below 1 MiB are the BIOS */
/* @en and the screen (0xB8000); that is why it starts at 1 MiB. */
ENTRY(_start)

SECTIONS
{
    . = 1M;
    .text   : { KEEP(*(.multiboot)) *(.text .text.*) }
    .rodata : ALIGN(4K) { *(.rodata .rodata.*) }
    kernel_data = ALIGN(4K);
    .data   : ALIGN(4K) { *(.data .data.*) }
    .bss    : ALIGN(4K) { *(COMMON) *(.bss .bss.*) }
    kernel_end = .;
    /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
