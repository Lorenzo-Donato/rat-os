/* @pt Uma interrupção chega no meio de qualquer coisa. Cada uma das 48 rotinas */
/* @pt daqui empilha o próprio número; o resto é igual para todas: guardar os */
/* @pt registradores, chamar o C, devolvê-los e voltar com iret. */
/* @en An interrupt arrives in the middle of anything. Each of the 48 routines */
/* @en here pushes its own number; the rest is the same for all: keep the */
/* @en registers, call the C, give them back and return with iret. */

.section .text
.global vectors
.align 16
vectors:
.set i, 0
.rept 48
    .align 16
    /* @pt Em algumas exceções o processador já empilhou um código de erro. */
    /* @en In some exceptions the processor has already pushed an error code. */
    .if (i != 8) && (i != 10) && (i != 11) && (i != 12) && (i != 13) && (i != 14) && (i != 17)
        push $0
    .endif
    /* @pt push i */
    /* @en push i */
    .byte 0x6A, i
    jmp common
    .set i, i + 1
.endr

common:
    pusha
    cld
    push %esp
    call interrupt_handle
    /* @pt O C devolve a pilha com que se volta. Se for outra, os registradores */
    /* @pt e o iret abaixo já são de outra tarefa. */
    /* @en The C returns the stack to go back with. If it is another, the */
    /* @en registers and the iret below already belong to another task. */
    mov %eax, %esp
    popa
    /* @pt Tira o número e o código de erro. */
    /* @en Takes the number and the error code off. */
    add $8, %esp
    iret

.section .note.GNU-stack, "", @progbits
