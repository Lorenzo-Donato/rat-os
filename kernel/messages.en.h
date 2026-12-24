#ifndef MESSAGES_H
#define MESSAGES_H

/* The VGA screen does not know UTF-8: only plain letters go here. */
#define SAY_TITLE "RatKernel 0.6\n"
#define SAY_OWNER "This text went through your code.\n\n"
#define SAY_SCREEN "Text screen at 0x"
#define SAY_MEMORY "Upper memory (KiB): "
#define SAY_PAGES "Free pages: "
#define SAY_KEPT "Kept at 0x"
#define SAY_LEFT ", bytes free: "
#define SAY_NO_ROOM "No memory to keep it.\n"
#define SAY_NO_LOADER "I was not loaded by a Multiboot loader."
#define SAY_ASKED "A panic was asked for in -append."
#define SAY_SLEEP "\nNothing left to do. The processor sleeps.\n"
#define SAY_TYPE "\nType: each key is an interrupt.\n"
#define SAY_EXCEPTION "Exception "
#define SAY_AT " at 0x"

#define SAY_COMMANDS "Type help to see the commands.\n"
#define SAY_PROMPT "rat> "
#define SAY_UNKNOWN "I do not know: "
#define SAY_BYTES "Bytes free in the heap: "
#define SAY_ORDERED "A panic was asked for in the shell."
#define CMD_HELP "help"
#define CMD_ECHO "echo"
#define CMD_CLEAR "clear"
#define CMD_MEMORY "memory"
#define CMD_KEEP "keep"
#define CMD_NOTES "notes"
#define CMD_PANIC "panic"

#endif
