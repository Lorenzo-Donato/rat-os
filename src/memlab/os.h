#ifndef RATOS_MEMLAB_OS_H
#define RATOS_MEMLAB_OS_H

#include <stdbool.h>
#include <stddef.h>

/* What memlab asks of the system: the clock, pages and threads. */

double os_seconds(void);

/* The memory of this process that is in RAM now; 0 if it cannot be known. */
size_t os_resident(void);

/* Whole pages straight from the system, by mmap or VirtualAlloc. */
void *os_pages(size_t bytes);   /* NULL if refused */
void os_give_back(void *pages, size_t bytes);

/* What a block of the system's malloc really has. */
size_t os_usable(void *p);

/* Runs work on n threads, each with its own index, and waits for them all. */
enum { OS_THREADS_MAX = 16 };
bool os_together(void (*work)(int index), int n);

#endif
