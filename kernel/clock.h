#ifndef CLOCK_H
#define CLOCK_H

void clock_start(void);

/* @pt Batidas desde clock_start; são BATIDAS por segundo. */
/* @en Ticks since clock_start; there are BATIDAS per second. */
unsigned clock_ticks(void);

#endif
