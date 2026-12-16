#ifndef RATOS_ARENA_SESSION_H
#define RATOS_ARENA_SESSION_H

#include "app/app.h"
#include "arena/bot.h"
#include "arena/match.h"
#include "core/project.h"
#include "scenes/arena/tabs.h"

/* What the four workspaces share: the project and its open tabs, the
 * build, the match and the turn controls. How a workspace shows them
 * (cursor, scroll, views) stays inside that workspace's own file. */

typedef enum { MODE_MANUAL, MODE_SEMI, MODE_AUTO, MODE_COUNT } Autonomy;

typedef struct {
    Autonomy mode;
    bool running;
    double clock;
    int speed;      /* index; see playback_rate */
} Playback;

typedef struct {
    Project *project;
    TabSet tabs;
    BotProgram bot;
    int build_number;
    Match match;
    Playback play;
    char status[240];
    int bottom;           /* the first row the workspaces may not draw on */
} ArenaSession;

void session_init(ArenaSession *s);
void session_free(ArenaSession *s);
void session_say(ArenaSession *s, const char *fmt, ...);

/* Both write the open tabs into the worktree first. */
bool session_sync(ArenaSession *s);
bool session_save(ArenaSession *s, bool quiet);

/* Saves, then builds. */
bool session_build(ArenaSession *s);

void session_restart(ArenaSession *s, uint32_t seed);

/* Turns per second at the current speed. */
int playback_rate(const Playback *p);
void playback_faster(Playback *p);
void playback_slower(Playback *p);

/* Plays one turn; pauses and explains why when the mode asks for it. */
void session_play_turn(ArenaSession *s, App *app);

/* Plays the turns due after dt seconds while running. */
void session_tick(ArenaSession *s, App *app, double dt);

#endif
