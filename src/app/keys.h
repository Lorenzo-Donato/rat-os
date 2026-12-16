#ifndef RATOS_KEYS_H
#define RATOS_KEYS_H

#include <stdbool.h>

#include "raylib.h"

/* Small keyboard questions every scene asks the same way. */

static inline bool key_ctrl(void)
{
    return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
}

/* Pressed now, or repeating while held. */
static inline bool key_hit(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

/* Drops typed characters, so a shortcut is not also typed as text. */
static inline void key_discard_text(void)
{
    while (GetCharPressed() != 0) {
    }
}

#endif
