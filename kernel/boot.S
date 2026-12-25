/* @pt O começo de tudo. O QEMU procura o cabeçalho Multiboot nos primeiros */
/* @pt 8 KiB do arquivo, carrega o kernel e pula para _start em modo */
/* @pt protegido de 32 bits. Ainda não há pilha: sem ela, C não funciona. */
/* @en Where it all starts. QEMU looks for the Multiboot header in the first */
/* @en 8 KiB of the file, loads the kernel and jumps to _start in 32-bit */
/* @en protected mode. There is no stack yet: without one, C cannot run. */

.set MAGIC, 0x1BADB002
/* @pt Páginas alinhadas, e quero saber da memória. */
/* @en Aligned pages, and tell me about the memory. */
.set FLAGS, 0x00000003

/* @pt Os três números somam zero: é assim que o QEMU sabe que não é acaso. */
/* @en The three numbers add up to zero: that is how QEMU knows it is no accident. */
.section .multiboot, "a"
.align 4
.long MAGIC
.long FLAGS
.long -(MAGIC + FLAGS)

.section .bss
.align 16
stack_bottom:
.skip 16384
stack_top:

.section .text
.global _start
_start:
    cli
    cld
    /* @pt O Multiboot não promete deixar a tabela de segmentos dele. Esta é nossa: */
    /* @pt o código em 0x08, os dados em 0x10, e os dois são a memória inteira. */
    /* @en Multiboot does not promise to leave its segment table. This one is ours: */
    /* @en code at 0x08, data at 0x10, and both are the whole memory. */
    lgdt segments_where
    ljmp $0x08, $reload
reload:
    mov $0x10, %cx
    mov %cx, %ds
    mov %cx, %es
    mov %cx, %fs
    mov %cx, %gs
    mov %cx, %ss
    /* @pt A pilha cresce para baixo, então começa no fim do seu espaço. */
    /* @en The stack grows down, so it starts at the end of its room. */
    mov $stack_top, %esp
    /* @pt No call, o topo precisa ser múltiplo de 16: 8 de folga e 8 de argumentos. */
    /* @en At the call, the top must be a multiple of 16: 8 spare and 8 of arguments. */
    sub $8, %esp
    /* @pt O que o Multiboot descobriu (2º argumento) e a assinatura dele (1º). */
    /* @en What Multiboot found out (2nd argument) and its signature (1st). */
    push %ebx
    push %eax
    call kernel_main
stop:
    hlt
    jmp stop

.section .rodata
.align 8
/* @pt O bit "usado" já vem aceso: esta página vai virar só de leitura. */
/* @en The "accessed" bit is already lit: this page will become read-only. */
segments:
    .quad 0
    .quad 0x00CF9B000000FFFF
    .quad 0x00CF93000000FFFF
segments_where:
    .word segments_where - segments - 1
    .long segments

.section .note.GNU-stack, "", @progbits
