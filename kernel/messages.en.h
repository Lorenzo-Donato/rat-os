#ifndef MESSAGES_H
#define MESSAGES_H

/* The VGA screen does not know UTF-8: only plain letters go here. */
#define SAY_TITLE "RatKernel 0.2\n"
#define SAY_OWNER "This text went through your code.\n\n"
#define SAY_SCREEN "Text screen at 0x"
#define SAY_MEMORY "Upper memory (KiB): "
#define SAY_NO_LOADER "I was not loaded by a Multiboot loader."
#define SAY_ASKED "A panic was asked for in -append."
#define SAY_END "\nNothing left to do. The processor sleeps.\n"

#endif
