#ifndef RATOS_BEEP_H
#define RATOS_BEEP_H

#include <stdbool.h>

#include "raylib.h"

typedef enum {
    BEEP_BOOT,  /* power-on chirp */
    BEEP_TICK,  /* a device answered */
    BEEP_KEY,   /* mechanical key click */
    BEEP_FAULT, /* something is broken */
    BEEP_SEAL,  /* a task of a run was solved */
    BEEP_CARD,  /* a card is dealt or turned */
    BEEP_COUNT
} BeepKind;

/* Small synthesized sounds: no audio files are shipped. */
typedef struct {
    bool ready;
    bool enabled;
    Wave waves[BEEP_COUNT];
    Sound sounds[BEEP_COUNT];             /* only if ready */
    void (*heard)(const Wave *wave);      /* told of each beep, if not NULL */
} Beeper;

void beeper_init(Beeper *beeper, bool enabled);
void beeper_free(Beeper *beeper);
void beeper_play(Beeper *beeper, BeepKind kind);
void beeper_set_volume(Beeper *beeper, float volume); /* 0..1, for the beeps */

#endif
