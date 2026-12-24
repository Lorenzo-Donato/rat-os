#ifndef MESSAGES_H
#define MESSAGES_H

/* A tela da VGA não conhece UTF-8: aqui só entram letras sem acento. */
#define SAY_TITLE "RatKernel 0.1\n"
#define SAY_OWNER "Este texto passou pelo seu codigo.\n\n"
#define SAY_SCREEN "Tela de texto em 0x"
#define SAY_MEMORY "Memoria alta (KiB): "
#define SAY_NO_LOADER "Nao fui carregado por um Multiboot.\n"
#define SAY_END "\nNada mais a fazer. O processador dorme.\n"

#endif
