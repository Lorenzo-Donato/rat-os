#include "core/history.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/files.h"

#define MAGIC "RATHISTORY 1\n"
#define ENTRY_BYTES (WT_TOTAL_MAX + WT_MAX_NODES * (WT_PATH_BYTES + 32) + 256)
#define FILE_BYTES ((size_t)ENTRY_BYTES * HISTORY_MAX + 64)

void history_init(Versions *h)
{
    memset(h, 0, sizeof *h);
}

void history_free(Versions *h)
{
    for (int i = 0; i < h->count; i++) {
        free(h->at[i].data);
    }
    history_init(h);
}

static char *serialized(const Worktree *wt)
{
    size_t need = wt_serialize(wt, NULL, 0) + 1;
    char *data = malloc(need);
    if (data != NULL) {
        wt_serialize(wt, data, need);
    }
    return data;
}

/* The note in one line. */
static void set_note(Version *v, const char *note)
{
    snprintf(v->note, sizeof v->note, "%s", note + strspn(note, " "));
    v->note[strcspn(v->note, "\r\n")] = 0;
    size_t n = strlen(v->note); /* never ends in half a character */
    while (strlen(note) >= sizeof v->note && n > 0 && ((unsigned char)v->note[n - 1] & 0x80) != 0) {
        v->note[--n] = 0;
    }
}

static void drop(Versions *h, int at)
{
    free(h->at[at].data);
    memmove(&h->at[at], &h->at[at + 1], sizeof h->at[0] * (size_t)(h->count - at - 1));
    h->count--;
}

/* Those of battles, and where the oldest of them is. */
static int count_battles(const Versions *h, int *oldest)
{
    int n = 0;
    for (int i = h->count - 1; i >= 0; i--) {
        if (h->at[i].battle) {
            *oldest = i;
            n++;
        }
    }
    return n;
}

static void push(Versions *h, Version v)
{
    int oldest = 0;
    int battles = count_battles(h, &oldest);
    if (h->count == HISTORY_MAX || (v.battle && battles == HISTORY_BATTLES)) {
        drop(h, oldest);
    }
    h->at[h->count++] = v;
    h->last = v.number;
}

static int add(Versions *h, const Worktree *wt, const char *note, long long when, bool battle)
{
    Version v = {.number = h->last + 1, .when = when, .battle = battle, .data = serialized(wt)};
    if (v.data == NULL) {
        return -1;
    }
    if (h->count > 0 && strcmp(h->at[h->count - 1].data, v.data) == 0) {
        free(v.data);
        return 0;
    }
    set_note(&v, note);
    push(h, v);
    return v.number;
}

int history_add(Versions *h, const Worktree *wt, const char *note, long long when)
{
    return add(h, wt, note, when, false);
}

int history_add_battle(Versions *h, const Worktree *wt, const char *note, long long when)
{
    int oldest;
    bool room = h->count < HISTORY_MAX || count_battles(h, &oldest) > 0;
    return room ? add(h, wt, note, when, true) : 0;
}

bool history_same(const Version *v, const Worktree *wt)
{
    char *now = serialized(wt);
    bool same = now != NULL && strcmp(now, v->data) == 0;
    free(now);
    return same;
}

const Version *history_find(const Versions *h, int number)
{
    for (int i = 0; i < h->count; i++) {
        if (h->at[i].number == number || (number == 0 && i == h->count - 1)) {
            return &h->at[i];
        }
    }
    return NULL;
}

bool history_read(const Version *v, Worktree *out)
{
    return wt_deserialize(out, v->data, strlen(v->data));
}

/* --- the file ------------------------------------------------------------------- */

/* One "v number when bytes note" line and its data; "b" when a battle
 * kept it. */
static const char *read_version(Versions *h, const char *at)
{
    Version v = {0};
    unsigned long bytes;
    int used = 0;
    char mark;
    if (sscanf(at, "%c %d %lld %lu%n", &mark, &v.number, &v.when, &bytes, &used) != 4 || (mark != 'v' && mark != 'b') || v.number <= h->last || bytes > ENTRY_BYTES) {
        return NULL;
    }
    v.battle = mark == 'b';
    set_note(&v, at + used);
    at += strcspn(at, "\n");
    if (*at == 0 || strlen(at + 1) < bytes + 1 || (v.data = malloc(bytes + 1)) == NULL) {
        return NULL;
    }
    memcpy(v.data, at + 1, bytes);
    v.data[bytes] = 0;
    push(h, v);
    return at + 1 + bytes + 1;
}

static bool parse(Versions *h, const char *text)
{
    const char *at = strncmp(text, MAGIC, strlen(MAGIC)) == 0 ? text + strlen(MAGIC) : NULL;
    while (at != NULL && *at != 0) {
        if (strcmp(at, "end\n") == 0) {
            return true;
        }
        at = read_version(h, at);
    }
    history_free(h); /* cut or scrambled */
    return false;
}

bool history_load(Versions *h, const char *path)
{
    static const char *const suffixes[] = {"", ".bak", ".tmp"};
    char candidate[720];
    char *text = malloc(FILE_BYTES);
    history_free(h);
    bool ok = false;
    for (size_t i = 0; text != NULL && !ok && i < sizeof suffixes / sizeof suffixes[0]; i++) {
        if (snprintf(candidate, sizeof candidate, "%s%s", path, suffixes[i]) < (int)sizeof candidate) {
            ok = file_read(candidate, text, FILE_BYTES) && parse(h, text);
        }
    }
    free(text);
    return ok;
}

bool history_save(const Versions *h, const char *path)
{
    size_t size = sizeof MAGIC + 8;
    for (int i = 0; i < h->count; i++) {
        size += strlen(h->at[i].data) + HISTORY_NOTE_BYTES + 64;
    }
    char *text = malloc(size);
    if (text == NULL) {
        return false;
    }
    size_t n = (size_t)snprintf(text, size, "%s", MAGIC);
    for (int i = 0; i < h->count; i++) {
        const Version *v = &h->at[i];
        n += (size_t)snprintf(text + n, size - n, "%c %d %lld %lu %s\n%s\n", v->battle ? 'b' : 'v', v->number, v->when,
                              (unsigned long)strlen(v->data), v->note, v->data);
    }
    snprintf(text + n, size - n, "end\n");
    bool ok = file_write(path, text);
    free(text);
    return ok;
}
