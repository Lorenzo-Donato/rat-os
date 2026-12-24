#ifndef NOTES_H
#define NOTES_H

/* @pt Guarda no heap uma cópia do texto. Só as quatro últimas ficam. */
/* @en Keeps a copy of the text in the heap. Only the last four stay. */
void notes_keep(const char *text);

/* @pt Da mais antiga à mais nova. */
/* @en From the oldest to the newest. */
void notes_show(void);

#endif
