#ifndef MESSAGES_H
#define MESSAGES_H

/* A tela da VGA não conhece UTF-8: aqui só entram letras sem acento. */
#define SAY_TITLE "RatKernel 0.6\n"
#define SAY_OWNER "Este texto passou pelo seu codigo.\n\n"
#define SAY_SCREEN "Tela de texto em 0x"
#define SAY_MEMORY "Memoria alta (KiB): "
#define SAY_PAGES "Paginas livres: "
#define SAY_KEPT "Guardei em 0x"
#define SAY_LEFT ", bytes livres: "
#define SAY_NO_ROOM "Sem memoria para guardar.\n"
#define SAY_NO_LOADER "Nao fui carregado por um Multiboot."
#define SAY_ASKED "Panico pedido em -append."
#define SAY_SLEEP "\nNada mais a fazer. O processador dorme.\n"
#define SAY_TYPE "\nDigite: cada tecla e uma interrupcao.\n"
#define SAY_EXCEPTION "Excecao "
#define SAY_AT " em 0x"

#define SAY_COMMANDS "Digite ajuda para ver os comandos.\n"
#define SAY_PROMPT "rato> "
#define SAY_UNKNOWN "Nao conheco: "
#define SAY_BYTES "Bytes livres no heap: "
#define SAY_ORDERED "Panico pedido no shell."
#define CMD_HELP "ajuda"
#define CMD_ECHO "eco"
#define CMD_CLEAR "limpa"
#define CMD_MEMORY "memoria"
#define CMD_KEEP "guarda"
#define CMD_NOTES "notas"
#define CMD_PANIC "panico"

#endif
