/* @pt O primeiro setor do disco. A BIOS lê estes 512 bytes para 0x7C00 e pula */
/* @pt para cá, ainda em modo real, de 16 bits. Aqui só cabe o bastante para */
/* @pt ler o resto do carregador, que vem nos setores seguintes. */
/* @en The first sector of the disk. The BIOS reads these 512 bytes to 0x7C00 */
/* @en and jumps here, still in real mode, 16-bit. There is only room to read */
/* @en the rest of the loader, which comes in the next sectors. */

.code16
.section .boot, "ax"
.global _start
_start:
    cli
    cld
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov $0x7C00, %sp
    ljmp $0, $here
here:
    sti
    /* @pt A BIOS já deixou em dl o número do disco de onde veio. */
    /* @en The BIOS has already left in dl the number of the disk it came from. */
    mov $0x42, %ah
    mov $packet, %si
    int $0x13
    jnc real_mode
    /* @pt Sem disco, resta uma letra na tela. */
    /* @en With no disk, all that is left is a letter on the screen. */
    mov $0x0E45, %ax
    int $0x10
dead:
    hlt
    jmp dead

/* @pt O pedido à BIOS: quantos setores, para onde, a partir de qual. */
/* @en The request to the BIOS: how many sectors, where to, from which one. */
.align 4
packet:
    .byte 16, 0
    .word loader_sectors
    .word 0x7E00, 0
    .quad 1

/* @pt Sem estes dois bytes no fim, a BIOS diz que o disco não inicia. */
/* @en Without these two bytes at the end, the BIOS says it is not bootable. */
.org 510
.byte 0x55, 0xAA

/* @pt O segundo passo, ainda com a BIOS: depois do modo protegido, ela se vai. */
/* @en The second step, still with the BIOS: after protected mode, it is gone. */
.section .loader16, "ax"
real_mode:
    /* @pt Que regiões de memória existem? Uma por chamada, até ebx voltar a 0. */
    /* @pt Cada uma entra no formato do Multiboot: o tamanho (20) vem antes. */
    /* @en Which memory regions exist? One per call, until ebx is 0 again. Each */
    /* @en goes in the format of Multiboot: the size (20) comes before. */
    xor %ebx, %ebx
    mov $map_items, %di
region:
    movl $20, (%di)
    add $4, %di
    mov $0xE820, %eax
    mov $20, %ecx
    mov $0x534D4150, %edx
    int $0x15
    jc regions_done
    add $20, %di
    test %ebx, %ebx
    jz regions_end
    cmp $map_items_end, %di
    jb region
    jmp regions_end
regions_done:
    sub $4, %di
regions_end:
    sub $map_items, %di
    mov %di, map_bytes

    /* @pt A linha 20 de endereços vem desligada, por herança de 1981. */
    /* @en Address line 20 comes turned off, a legacy from 1981. */
    in $0x92, %al
    or $2, %al
    and $0xFE, %al
    out %al, $0x92

    cli
    lgdt segments_where
    mov %cr0, %eax
    or $1, %eax
    mov %eax, %cr0
    ljmp $0x08, $protected

.code32
protected:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %fs
    mov %ax, %gs
    mov %ax, %ss
    mov $0x7C00, %esp
    call loader_main

.align 8
segments:
    .quad 0
    .quad 0x00CF9B000000FFFF
    .quad 0x00CF93000000FFFF
segments_where:
    .word segments_where - segments - 1
    .long segments

.section .bss
.align 4
.global map_items, map_bytes
map_bytes:
    .skip 4
map_items:
    .skip 24 * 32
map_items_end:

.section .note.GNU-stack, "", @progbits
