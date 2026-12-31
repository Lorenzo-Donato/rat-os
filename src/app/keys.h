#ifndef RATOS_KEYS_H
#define RATOS_KEYS_H

#include <stdbool.h>

#include "raylib.h"

/* Small keyboard questions every scene asks the same way. Nothing here
 * depends on F keys or on PgUp/PgDn alone: on many laptops they need Fn
 * or change the brightness, so Ctrl+1..9 stand for F1..F9, Ctrl+Enter
 * for F5, and Alt+arrows for the page keys.
 *
 * On a Mac, Command does what Ctrl does (Ctrl works too), and Alt is
 * Option, which many layouts also need to type { [ or ~. */
#ifdef __APPLE__
#  define KEYS_MAC true
#else
#  define KEYS_MAC false
#endif

/* AltGr is a letter key: Windows reports it as Ctrl+Alt, and a player
 * typing { or / with it must not trigger a shortcut. */
static inline bool key_altgr(void)
{
    return IsKeyDown(KEY_RIGHT_ALT);
}

static inline bool key_command(void)
{
    return KEYS_MAC && (IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER));
}

static inline bool key_ctrl(void)
{
    return key_command() ||
           (!key_altgr() && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)));
}

static inline bool key_shift(void)
{
    return IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
}

static inline bool key_alt(void)
{
    return !key_altgr() && IsKeyDown(KEY_LEFT_ALT);
}

/* A character that arrives now is text, and not half of a shortcut. */
static inline bool key_typing(void)
{
    return !key_ctrl() && (KEYS_MAC || !key_alt());
}

/* Pressed now, or repeating while held. */
static inline bool key_hit(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

static inline bool key_enter(void)
{
    return !key_ctrl() && !key_alt() && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER));
}

/* F1..F9 by number, or Ctrl and the digit. */
static inline bool key_f(int n)
{
    return key_ctrl() ? IsKeyPressed(KEY_ZERO + n) : IsKeyPressed(KEY_F1 + n - 1);
}

/* The editor alone on the screen. */
static inline bool key_focus(void)
{
    return key_ctrl() ? IsKeyPressed(KEY_ZERO) : IsKeyPressed(KEY_F10);
}

/* R-07 over the screen: F12, or Ctrl+M where F keys do something else. */
static inline bool key_mentor(void)
{
    return IsKeyPressed(KEY_F12) || (key_ctrl() && IsKeyPressed(KEY_M));
}

/* Runs the mission or builds the project. */
static inline bool key_run(void)
{
    return key_f(5) || (key_ctrl() && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)));
}

/* -1 for PgUp or Alt+Left, 1 for PgDn or Alt+Right, 0 for neither. */
static inline int key_page(void)
{
    bool up = key_hit(KEY_PAGE_UP) || (key_alt() && key_hit(KEY_LEFT));
    bool down = key_hit(KEY_PAGE_DOWN) || (key_alt() && key_hit(KEY_RIGHT));
    return (down ? 1 : 0) - (up ? 1 : 0);
}

/* Debuggers keep key_page semantics. Only readers consume the wheel. */
static inline int reading_delta(int rows)
{
    float wheel = GetMouseWheelMove();
    int lines = rows < 3 ? rows : 3;
    return key_page() * rows + (wheel < 0 ? lines : wheel > 0 ? -lines : 0);
}

/* The next typed character, from the keyboard or a test script; 0 when
 * there are no more. */
int key_char(void);

/* Drops typed characters, so a shortcut is not also typed as text. */
static inline void key_discard_text(void)
{
    while (key_char() != 0) {
    }
}

#endif
