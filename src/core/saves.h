#ifndef RATOS_SAVES_H
#define RATOS_SAVES_H

#include <stdbool.h>
#include <stddef.h>

/* The player's saved games. Each one is a folder with everything that
 * belongs to it: the code of each mission, the campaign, the farm and
 * the Arena's project, plus save.ini with what the title screen shows.
 * One save is open at a time, and save_file_path says where its files
 * live. Without a data folder (--no-save) nothing is open and the game
 * stays in memory. */

#define SAVE_SLOTS 6
#define SAVE_FORMAT 2
#define SAVE_PATH_BYTES 700
#define SAVE_NAME_BYTES 48
#define SAVE_LEVELS 4        /* how many there are; see battle/difficulty.h */
#define SAVE_LEVEL 1         /* the Level of a save that does not say one */
#define SAVE_NAME_MAX 16     /* characters the player may type */

typedef struct {
    bool used;
    bool recovered;          /* restored from a backup or surviving files */
    bool incompatible;       /* from a newer format: never overwrite */
    int format;              /* format=N from save.ini */
    char name[SAVE_NAME_BYTES];
    long long created;       /* unix seconds */
    long long played_at;     /* last time it was open */
    double seconds;          /* time played */
    int level;               /* a Level, see difficulty.h */
} SaveInfo;

/* The name of each file a save may hold, by index; false past the last.
 * Each may have a .bak beside it. The modules above know them: the game
 * gives save_file_name, of progress/save_files.h. */
typedef bool SaveFileName(int i, char *out, size_t size);

/* Reads the slots under dir. Files left there by versions without saves
 * move into a free slot, named legacy_name. Returns false, with saving
 * off, if the folders cannot be made. */
bool saves_init(const char *dir, const char *legacy_name, SaveFileName *files);
bool saves_enabled(void);

const SaveInfo *saves_slot(int slot);
int saves_latest(void);      /* the one played last, or -1 */
int saves_free_slot(void);   /* or -1 */
int saves_current(void);     /* or -1 */

/* Creating opens it too. Both write save.ini. */
bool saves_create(int slot, const char *name, long long now);
bool saves_open(int slot, long long now);
void saves_close(void);      /* nothing is open: the game stays in memory */
bool saves_delete(int slot); /* for good */

/* What is known about the open save; when none is, a scratch one. */
SaveInfo *saves_info(void);
void saves_note_recovery(void);  /* marks that an open save file came from backup */
bool saves_write(long long now); /* keeps it */

/* The path of a file of the open save. False if none is open. */
bool save_file_path(const char *name, char *buf, size_t size);

/* A file of any slot, for the title screen's summary. */
bool saves_slot_path(int slot, const char *name, char *buf, size_t size);

/* Where projects are exchanged between saves and with other players:
 * trocas/name.wt, in the data folder. False when saving is off. */
bool saves_shared_path(const char *name, char *buf, size_t size);

/* The folder of the RatKernel of the open save, in the data folder. It is
 * the player's own work, outside the game: deleting the save leaves it. */
bool saves_kernel_path(char *buf, size_t size);

#endif
