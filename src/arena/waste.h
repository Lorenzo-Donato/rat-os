#ifndef RATOS_WASTE_H
#define RATOS_WASTE_H

#include <stddef.h>

#include "arena/match.h"

/* The turns the player's rats lost: why, who, when, and the line of code
 * that asked. The same mistake made from the same line is one site, even
 * if the line moved between two builds. What the rules count as refused
 * or blocked is all here, one by one, so the sites add up to the totals
 * of ColonyStats; the causes from SPARE_BACK on are turns that went well
 * for the rules and got nothing done, and are counted apart. */

/* An ArenaRefusal, or one of these. */
typedef enum {
    LOST_RESTING = REFUSE_COUNT, /* into a rat that stood there doing nothing */
    LOST_WORKING,                /* into one that was busy with something else */
    LOST_QUEUE,                  /* behind one that could not move either */
    LOST_FOE,                    /* into an enemy */
    LOST_RACE,                   /* two for the same cell, and the other got it */
    LOST_SWAP,                   /* face to face */
    SPARE_BACK,                  /* a step that undid the one before */
    SPARE_EMPTY,                 /* the deposit ran out before its turn */
    SPARE_IDLE,                  /* the program asked for nothing */
    SPARE_FAULT,                 /* the program broke */
    SPARE_STEPS,                 /* instruction budget exhausted */
    WASTE_CAUSES
} WasteCause;

static inline bool waste_counts(int cause)
{
    return cause < SPARE_BACK;
}

#define WASTE_SITES 250 /* a WasteNote counts them in a byte */
#define WASTE_NOTES ((ARENA_MAX_UNITS + 8) * MATCH_MAX_TURNS) /* one a rat, and the orders */

typedef struct {
    int cause;
    bool order;                 /* the colony asked, not a rat */
    char path[WT_PATH_BYTES];   /* "" when the player's code did not ask: an ally, a rehearsal */
    char fn[32];
    char code[64];              /* the line, as it was */
    char seen[60];              /* the variables there, the last time */
    int line;                   /* where it was, the last time */
} WasteSite;

typedef struct {
    uint16_t turn;
    uint16_t unit;              /* id; 0 for an order */
    uint8_t site;
} WasteNote;

typedef struct {
    uint8_t rats, lost, spare;
    uint8_t version;            /* of the code, from 1 in each match */
} WasteTurn;

/* Where a rat was before its last turn, to tell a step back. */
typedef struct {
    int unit, x, y, cargo;
    bool walked;
} WasteStep;

/* Facts from consecutive live turns, never part of scoring or the save. */
#define RECENT_TURNS 12
typedef struct {
    int x, y, cargo, cause;
    bool still, resting;
} RatTurn;

typedef struct {
    int unit, last, count;
    RatTurn turns[RECENT_TURNS]; /* indexed by turn modulo RECENT_TURNS */
} RatWindow;

typedef struct {
    int count, still, idle, refused, rests, limits, same_cargo, period;
} RatFacts;

RatFacts waste_facts(const RatWindow *window);

typedef struct {
    RatWindow recent[ARENA_MAX_UNITS];
    MemoryHistory memory;
    WasteSite sites[WASTE_SITES];
    int site_count;
    WasteNote notes[WASTE_NOTES]; /* in the order of the turns */
    int note_count;
    WasteTurn at[MATCH_MAX_TURNS + 1];
    int last;
    uint64_t revision;          /* of the code of the last turn */
    WasteStep steps[ARENA_MAX_UNITS];
} Waste;

void waste_start(Waste *w, const Arena *a);

/* After a turn. bot is the player's program; NULL in a replay, which has
 * no program to ask. */
void waste_note(Waste *w, const Match *m, const BotProgram *bot);

/* The match goes on from a, with what came after forgotten. */
void waste_cut(Waste *w, const Arena *a);

/* A site in a stretch of turns. */
typedef struct {
    int site;
    int count;
    int turn, unit;    /* the last time; unit 0 for an order */
    int rats;          /* how many different ones */
} WasteRow;

/* From one turn to another, both included: what counts first, and then
 * by how often. Returns how many rows. */
int waste_rows(const Waste *w, int from, int to, WasteRow out[WASTE_SITES]);

typedef struct {
    int rats;          /* turns of living rats */
    int lost, spare;
} WasteSum;

WasteSum waste_sum(const Waste *w, int from, int to);

/* Turns one rat lost, in the whole match. */
int waste_of_rat(const Waste *w, int unit);

/* Out of a hundred turns of a rat, how many were lost. */
int waste_percent(WasteSum s);

/* The stretches played with the same code, newest first. */
typedef struct {
    int version, from, to;
} WasteVersion;

int waste_versions(const Waste *w, WasteVersion *out, int max);

/* What a cause is called, what to ask oneself about it, and the words of
 * the API that answer. */
const char *waste_name(int cause);
const char *waste_question(int cause);
const char *waste_advice(int cause);   /* what to do about it */
const char *waste_words(int cause);

/* The line in a text where a site's code is now, the nearest to where it
 * was; 0 if it was rewritten. */
int waste_line_in(const WasteSite *s, const char *text);

/* As text, to keep with a match left in the middle: bytes needed without
 * the NUL. Loading replaces the sites and notes and keeps the rest. */
size_t waste_save(const Waste *w, char *out, size_t size);
bool waste_load(Waste *w, const char *text);

#endif
