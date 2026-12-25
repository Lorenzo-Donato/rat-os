/* @pt A imagem do disco, setor por setor: o de boot, o carregador e o kernel. */
/* @pt Os dois primeiros também são os endereços onde ficam na memória. */
/* @en The disk image, sector by sector: the boot one, the loader and the */
/* @en kernel. The first two are also the addresses where they are in memory. */
ENTRY(_start)

SECTIONS
{
    . = 0x7C00;
    .boot : { *(.boot) }
    .loader : {
        *(.loader16)
        *(.text .text.*)
        *(.rodata .rodata.*)
        *(.data .data.*)
        *(COMMON)
        *(.bss .bss.*)
        . = ALIGN(512);
        loader_end = .;
    }
    .kernel : {
        kernel_start = .;
        *(.kernel)
        . = ALIGN(512);
        kernel_stop = .;
    }
    loader_sectors = (loader_end - 0x7E00) / 512;
    /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) }
}
ASSERT(loader_end <= 0x10000, "the loader does not fit in the first 64 KiB")
