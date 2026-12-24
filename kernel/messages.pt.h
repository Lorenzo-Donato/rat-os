#ifndef MESSAGES_H
#define MESSAGES_H

/* A tela da VGA não conhece UTF-8: aqui só entram letras sem acento. */
#define SAY_TITLE "RatKernel 0.3\n"
#define SAY_OWNER "Este texto passou pelo seu codigo.\n\n"
#define SAY_SCREEN "Tela de texto em 0x"
#define SAY_MEMORY "Memoria alta (KiB): "
#define SAY_NO_LOADER "Nao fui carregado por um Multiboot."
#define SAY_ASKED "Panico pedido em -append."
#define SAY_SLEEP "\nNada mais a fazer. O processador dorme.\n"
#define SAY_TYPE "\nDigite: cada tecla e uma interrupcao.\n"
#define SAY_EXCEPTION "Excecao "
#define SAY_AT " em 0x"

#endif
