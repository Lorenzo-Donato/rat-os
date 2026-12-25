#ifndef RATOS_ARENA_RUN_DESK_H
#define RATOS_ARENA_RUN_DESK_H

#include "app/app.h"
#include "guide/live_code.h"

/* What happens between the turns of a run: the cards, the files they
 * bring, the round's task, the rehearsals. The screen of the cards is in
 * draft.h and the panels in run_view.h; here is what they change. */

typedef struct ArenaSession ArenaSession;

typedef enum { DESK_CLOSED, DESK_CARDS, DESK_TASK } DeskPage;

typedef struct {
    DeskPage page;       /* on the screen now */
    int card;            /* the one under the cursor, 1 to CARD_BYTES */
    int read;            /* rounds whose task was read */
    double age;          /* seconds since the page opened */
    int leaving;         /* the turn at which starting over was asked for, or 0 */
    bool warned;         /* that a file still has something to be written */
    int rehearsed;       /* times, in this round */
    int trying;          /* turns left of a rehearsal */
    bool tried;          /* it ended, and its last turn is still shown */
    bool told;           /* the last turn left something in the status line */
    bool returned;       /* the module's file came back from the shelf */
    char module_file[40]; /* that came in this round, or "" */
} RunDesk;

enum { DESK_FILES = 6 };

/* True if the match being played is a run. */
bool desk_run(const ArenaSession *s);

void desk_begin(ArenaSession *s);       /* a run starts, again or not */
void desk_round(ArenaSession *s);       /* a round starts: opens the cards or the task */

/* Opens what is still to be chosen or read before anything else is
 * played. False if there is nothing. */
bool desk_waits(ArenaSession *s);
void desk_skip(ArenaSession *s);        /* as if it had been read */

/* Takes the card: its file comes to the project. False if there is none. */
bool desk_take(ArenaSession *s, int card);
void desk_read(ArenaSession *s);        /* the task was read: closes the page */

/* The project again as the match is: after a round is taken up. */
void desk_sync(ArenaSession *s);

/* The player's text of a file the run gave, beside what it gave. False if
 * it gives no such file, or the player has it no more. */
bool desk_file_live(const ArenaSession *s, const char *file, LiveCode *out);

/* The files of this round that still have a TODO: where it is and what it
 * asks for. */
typedef struct {
    const char *path;
    Todo todo;
} DeskTodo;

int desk_pending(const ArenaSession *s, DeskTodo out[DESK_FILES]);

/* True if starting over would throw a run away that was not confirmed
 * yet: the second time at the same turn, it is. */
bool desk_holds(ArenaSession *s);

/* True, once a round, if it would be played with something unwritten. */
bool desk_warns(ArenaSession *s);

/* Plays some turns with the code as it is and then puts everything back.
 * How many times a round, the level says. */
int desk_rehearsals_left(const ArenaSession *s);
int desk_rehearsal_turns(const ArenaSession *s); /* most of a round */
void desk_rehearse(ArenaSession *s, App *app);
void desk_rehearsal_turn(ArenaSession *s, App *app); /* one of them */
void desk_rehearsal_end(ArenaSession *s);            /* puts it back, if there was one */

/* Sounds and words for what the task's marks did in the last turn. True
 * if it is worth stopping for. */
bool desk_tell(ArenaSession *s, App *app, unsigned triggers);

#endif
