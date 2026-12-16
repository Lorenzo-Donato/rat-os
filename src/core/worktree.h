#ifndef RATOS_WORKTREE_H
#define RATOS_WORKTREE_H

#include <stdbool.h>
#include <stddef.h>

/* Rat Worktree: the files of one project, kept in memory and saved as a
 * single archive in the player's data folder. It never maps to host
 * folders: every path is checked against a small alphabet, cannot leave
 * the project's root, and has bounded depth and size. The RatStudio
 * editor, the Arena's compiler and the shell (ls, cd, mkdir...) all
 * work on the same tree. */

#define WT_MAX_NODES 64
#define WT_PATH_BYTES 64
#define WT_NAME_MAX 24       /* bytes in one path component */
#define WT_MAX_DEPTH 4
#define WT_FILE_MAX 16384    /* bytes in one file */
#define WT_TOTAL_MAX 131072  /* bytes in all files */

typedef enum {
    WT_OK,
    WT_BAD_PATH,     /* characters, length, depth or leaves the root */
    WT_EXISTS,
    WT_NOT_FOUND,
    WT_NO_PARENT,    /* the folder that should hold it does not exist */
    WT_NOT_DIR,
    WT_IS_DIR,
    WT_NOT_EMPTY,
    WT_FULL,         /* too many files or bytes */
    WT_TOO_BIG,      /* one file over WT_FILE_MAX */
    WT_INTO_ITSELF,  /* moving a folder inside itself */
} WtError;

/* The error in the player's language; "" for WT_OK. */
const char *wt_error_text(WtError e);

typedef struct {
    char path[WT_PATH_BYTES]; /* "src/main.c"; the root itself is "" */
    bool is_dir;
    char *text;               /* files only; never NULL for a file */
    size_t len;
} WtNode;

/* Nodes stay sorted by path, so a folder comes right before its content. */
typedef struct {
    WtNode nodes[WT_MAX_NODES];
    int count;
    size_t total;             /* bytes of text in all files */
} Worktree;

void wt_init(Worktree *wt);
void wt_free(Worktree *wt);

/* Resolves input against cwd ("" is the root) into a clean path:
 * "." and ".." are applied, "/" at the start means the root. Fails with
 * WT_BAD_PATH for anything outside the root or the path rules. */
WtError wt_resolve(const char *cwd, const char *input, char *out, size_t size);

int wt_find(const Worktree *wt, const char *path);   /* index or -1 */
bool wt_is_dir(const Worktree *wt, const char *path); /* the root is a folder */
const char *wt_read(const Worktree *wt, const char *path); /* NULL unless a file */

WtError wt_mkdir(Worktree *wt, const char *path);
WtError wt_touch(Worktree *wt, const char *path);     /* creates an empty file if missing */
WtError wt_write(Worktree *wt, const char *path, const char *text); /* creates or replaces */
WtError wt_remove(Worktree *wt, const char *path, bool recursive);
WtError wt_move(Worktree *wt, const char *from, const char *to);

/* The direct children of a folder, in order. Returns how many were written. */
int wt_list(const Worktree *wt, const char *dir, int *out, int max);

/* The last component of a path, and how deep it is (0 for "a"). */
const char *wt_basename(const char *path);
int wt_depth(const char *path);

/* Saves atomically: writes path.tmp, keeps the old file as path.bak,
 * then renames. Loading checks every path and size again; a damaged
 * file leaves wt untouched and returns false, and wt_load_or_backup
 * then tries the .bak copy. */
bool wt_save(const Worktree *wt, const char *path);
bool wt_load(Worktree *wt, const char *path);
bool wt_load_or_backup(Worktree *wt, const char *path);

/* Serialization used by save, load, snapshots and export. Returns the
 * bytes needed (excluding the NUL), like snprintf. */
size_t wt_serialize(const Worktree *wt, char *out, size_t size);
bool wt_deserialize(Worktree *wt, const char *data, size_t len);

#endif
