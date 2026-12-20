#ifndef RATOS_PLAY_CLOCK_H
#define RATOS_PLAY_CLOCK_H

/* Same catch-up limit as live play. Keep fractional time and defer any
 * backlog rather than dropping turns when a frame takes too long. */
static inline int replay_due(double *clock, double dt, int rate, int remaining)
{
    const double interval = 1.0 / rate;
    int due = 0;
    *clock += dt;
    while (due < remaining && due < 8 && *clock >= interval) {
        *clock -= interval;
        due++;
    }
    return due;
}
#endif
