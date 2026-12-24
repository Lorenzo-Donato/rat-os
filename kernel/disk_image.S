/* @pt O kernel inteiro, como o ligador o deixou, dentro da imagem do disco. */
/* @en The whole kernel, as the linker left it, inside the disk image. */
.section .kernel, "a"
.incbin "ratkernel.elf"

.section .note.GNU-stack, "", @progbits
