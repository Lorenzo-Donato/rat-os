#ifndef RATOS_ARENA_SESSION_H
#define RATOS_ARENA_SESSION_H

#include "battle/difficulty.h"
#include "app/app.h"
#include "arena/bot.h"
#include "arena/chronicle.h"
#include "arena/ledger.h"
#include "arena/match.h"
#include "arena/reactions.h"
#include "arena/rewind.h"
#include "arena/trace.h"
#include "arena/waste.h"
#include "battle/battles.h"
#include "guide/ladder.h"
#include "progress/project.h"
#include "arena/breaks.h"
#include "scenes/arena/run_desk.h"
#include "scenes/arena/tabs.h"

/* What the four workspaces share: the project and its open tabs, the
 * build, the match and the turn controls. How a workspace shows them
 * (cursor, scroll, views) stays inside that workspace's own file. */

typedef enum { MODE_MANUAL, MODE_SEMI, MODE_AUTO, MODE_COUNT } Autonomy;

/* What the turns are doing now. The mode is what the player chose; this is
 * what happens because of it, and the only thing that says so. */
typedef enum {
    PLAY_PAUSED,    /* nothing moves until the player asks */
    PLAY_STEPPING,  /* the last turn was asked for by itself, and so will be the next */
    PLAY_RUNNING    /* turns follow one another with nobody at the keys */
} PlayState;

typedef struct {
    Autonomy mode;
    PlayState state;
    double clock;
    int speed;      /* index; see playback_rate */
    unsigned stops; /* STOP_*: what pauses the semi-automatic mode */
} Playback;

/* What the screen is following in an autonomous match: see director.c. */
typedef struct {
    int weight, until;  /* of the last event shown, and the turn it gives way */
    int yielded;        /* the player chose a rat: leave it until this turn */
} SceneCue;

#define HAND_CALLS 8    /* kept while rehearsing */

struct ArenaSession {
    Project *project;
    TabSet tabs;
    BotProgram bot;
    BotProgram foe;       /* the other colony's, in a battle */
    BotProgram ally;      /* shares the player's colony, when there is one */
    bool allied;
    Battles battle;       /* the one being played */
    char foe_name[80];
    int build_number;
    Match match;
    Playback play;
    int field;            /* see arena/fields.h */
    Breaks breaks;
    int stop_step;        /* of the rat followed, where a breakpoint stopped; or 0 */
    int rat;              /* the one being followed, an index in the units */
    HintLevel hint_level;
    bool replaying;       /* match shows replay_turn; present is the real one */
    int replay_turn;
    Match present;
    Rewind rewind;        /* what looking back needs */
    Chronicle story;      /* the battle in numbers, turn by turn */
    Waste waste;          /* the turns its rats lost, and where in the code */
    RunTrace trace;       /* which lines of its program ran since the last build */
    Proved proved;        /* the TODOs shown to work */
    Reactions told;       /* what the game told its program, heard or not */
    Ledger ledger;        /* its economy by turn, and its rats one by one */
    int retakes;          /* rounds taken up again in this battle */
    bool practice;        /* too many of them: the result does not count */
    double turn_age;      /* seconds since the last turn */
    double turn_progress; /* of its playback: 0 to 1 */
    bool by_hand;         /* rehearsing: the operator drives the rat */
    Intent hand[HAND_CALLS];
    int hand_count;
    bool unsaved;         /* the last attempt to save failed */
    char status[240];
    char mistake[240];    /* what the compiler says of the text being typed */
    RunDesk desk;         /* between the turns of a run */
    SceneCue scene;
    int go_to;            /* another workspace asked for: its F key, or 0 */
    int bottom;           /* the first row the workspaces may not draw on */
};

void session_init(ArenaSession *s);
void session_free(ArenaSession *s);
void session_say(ArenaSession *s, const char *fmt, ...);

/* Both write the open tabs into the worktree first. */
bool session_sync(ArenaSession *s);
bool session_save(ArenaSession *s, bool quiet);

/* Builds what is in the project into trial, with the words the colony has. */
bool session_check(const ArenaSession *s, BotProgram *trial);

/* The modules whose words do not build here, as MODULE_BITs: in a run, the
 * ones the colony has not taken. 0 outside a battle. */
unsigned session_locks(const ArenaSession *s);

/* An autonomous battle: the program is written before it and plays alone.
 * Sealed, from the first turn to the last, nothing changes it: what is
 * written meanwhile is for the next one. */
bool session_solo(const ArenaSession *s);
bool session_sealed(const ArenaSession *s);

/* Saves, then builds. Sealed, it only checks. In a lesson the match starts again. */
bool session_build(ArenaSession *s);

/* A file of the project as it is now, in its tab or not; NULL if there is
 * none. Good until the next call. */
const char *session_text(const ArenaSession *s, const char *path);

/* True if any source of the project, open or not, is not the one built. */
bool session_stale(const ArenaSession *s);

/* Builds if stale. False if the code now in the project cannot run. */
bool session_refresh(ArenaSession *s);

void session_restart(ArenaSession *s, uint32_t seed);

/* A battle of colonies, set up in battle/battles.h: a run, or one in free
 * mode. Starting one builds the foe; false if it cannot play. */
bool session_battle(const ArenaSession *s);
bool session_start_battle(ArenaSession *s);

/* Runs and free battles have a project each: opens the one that the setup
 * asks for now. False if the open one could not be saved. */
bool session_follow_setup(ArenaSession *s);

/* What the hints are about: the chapter of the story, or the field. */
Subject session_subject(const ArenaSession *s);

/* True in the middle of a run. */
bool session_under_way(const ArenaSession *s);

/* After the end: the same match, or the next battle of a conquest. */
void session_again(ArenaSession *s);

/* True for a rat that the player's own program runs. */
bool session_runs(const ArenaSession *s, int unit);

/* The match ended: the whole map, rival included, may be shown. */
bool session_over(const ArenaSession *s);

/* Who plays this match; and the player's program as it ran in the turn
 * shown, which in a replay may be an older build. */
Programs session_programs(ArenaSession *s);
const BotProgram *session_program(const ArenaSession *s);

/* Looks back at the match, turn by turn (replay.c). */
void session_replay(ArenaSession *s, bool on);
void session_replay_to(ArenaSession *s, int turn);

static inline bool playback_runs(const Playback *p)
{
    return p->state == PLAY_RUNNING;
}

/* Turns per second at the current speed. */
int playback_rate(const Playback *p);
int session_rate(const ArenaSession *s); /* the same, but faster in a rehearsal */
void playback_faster(Playback *p);
void playback_slower(Playback *p);

/* Follows the next living rat. */
void session_next_rat(ArenaSession *s);

/* Rehearsal: the arrows drive the rat and the game writes the call each
 * key stands for. Entering and leaving start the match again. */
void session_rehearse(ArenaSession *s, bool on);
void session_drive(ArenaSession *s, App *app, int dir);  /* -1 waits */

/* After a turn: keeps the TODOs that have just shown their result. True if
 * one did; then tells it, and what comes next. */
bool session_prove(ArenaSession *s);
void session_tell_proved(ArenaSession *s);

/* What a person walking into a cell would do there. */
ActionKind session_natural_action(const Arena *a, int x, int y);

/* Starts or stops the turns by themselves. False if the code cannot run. */
bool session_go(ArenaSession *s);

/* The next mode: manual, semi-automatic, autonomous. The autonomous one
 * starts at once; the others wait. False if the code cannot run. */
bool session_next_mode(ArenaSession *s);

/* One turn now, whatever the mode; builds first if the text changed. */
void session_step(ArenaSession *s, App *app);

/* Plays one turn; pauses and explains why when the mode asks for it. */
void session_play_turn(ArenaSession *s, App *app);

/* Plays the turns due after dt seconds while running. */
void session_tick(ArenaSession *s, App *app, double dt);

#endif
