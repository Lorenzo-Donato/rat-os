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

/* Live play goes a turn at a time, because any of them may stop it. True
 * if one is due now; the clock pays for it. */
static inline int live_due(double *clock, int rate)
{
    const double interval = 1.0 / rate;
    if (*clock < interval) return 0;
    *clock -= interval;
    return 1;
}

/* After a frame's turns: what a slow frame or a change of speed left over
 * is forgotten, or the turns would go on in a rush. No turn is lost, they
 * only come later, so the match is the same at any speed. */
static inline void live_settle(double *clock, int rate)
{
    const double interval = 1.0 / rate;
    if (*clock > interval) *clock = interval;
}
#endif
