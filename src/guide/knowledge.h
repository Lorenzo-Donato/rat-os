#ifndef RATOS_KNOWLEDGE_H
#define RATOS_KNOWLEDGE_H

#include "guide/activity.h"

/* What the player already met, shared by every module. A module says
 * which activity it opened; what was practiced is read from the progress
 * each one keeps, so an old save already knows what its player did. Only
 * "this was presented" is kept here, in manual.dat.
 *
 * It decides what the guided Handbook shows first. It locks nothing. */

#define KNOWLEDGE_FORMAT 1
#define KNOWLEDGE_CONSOLIDATED 3  /* activities done well, or all when there are fewer */

typedef enum {
    KNOWLEDGE_NEW,           /* not presented yet */
    KNOWLEDGE_DISCOVERED,    /* an activity about it was opened */
    KNOWLEDGE_PRACTICED,     /* one was done */
    KNOWLEDGE_MASTERED,      /* KNOWLEDGE_CONSOLIDATED of them */
} KnowledgeState;

typedef struct {
    bool topic;              /* false: not a lesson, always shown; the rest is zero */
    KnowledgeState state;
    int done;                /* activities */
    bool current;            /* the activity open now is about it */
} Knowledge;

/* A module opened this activity. */
void knowledge_present(ActivityKind kind, int index);

/* What is known of a page of the Handbook. */
Knowledge knowledge_of(const char *page);

/* The page of the activity open now if it is of this kind, or NULL. */
const char *knowledge_page_now(ActivityKind kind);

/* A page revealed since the last call, or NULL. */
const char *knowledge_news(void);

bool knowledge_incompatible(void);  /* manual.dat is from a newer game: never overwritten */
void knowledge_forget(void);        /* the save closed */

#endif
