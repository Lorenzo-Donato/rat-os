#ifndef _WIN32
#  define _POSIX_C_SOURCE 200809L
#  define _DARWIN_C_SOURCE /* F_BARRIERFSYNC */
#endif
#include "core/files.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#  include <direct.h>
#  include <io.h>
#  include <windows.h>
#  define MKDIR(p) _mkdir(p)
#else
#  include <fcntl.h>
#  include <unistd.h>
#  define MKDIR(p) mkdir((p), 0700)
#endif

#define PATH_MAX_BYTES 720

bool file_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    fclose(f);
    return true;
}

bool file_make_dir(const char *path)
{
    return MKDIR(path) == 0 || errno == EEXIST;
}

/* path + suffix; false if it does not fit. */
static bool beside(const char *path, const char *suffix, char *out, size_t size)
{
    return snprintf(out, size, "%s%s", path, suffix) < (int)size;
}

/* Only the standalone crash-test executable can interrupt a write. */
#ifdef RATOS_TEST_IO
bool io_fault(const char *step);
#else
#  define io_fault(step) false
#endif

static bool sync_file(FILE *f)
{
    if (fflush(f) != 0 || io_fault("sync")) return false;
#ifdef _WIN32
    return _commit(_fileno(f)) == 0;
#elif defined(__APPLE__)
    /* There, fsync alone lets the disk reorder what it was given. The barrier
     * puts this data before the rename that follows, without the long wait
     * of F_FULLFSYNC. Not every file system has it. */
    return fcntl(fileno(f), F_BARRIERFSYNC) == 0 || fsync(fileno(f)) == 0;
#else
    return fsync(fileno(f)) == 0;
#endif
}

static bool sync_parent(const char *path)
{
#ifdef _WIN32
    (void)path; /* The moves below request write-through. */
    return true;
#else
    char dir[PATH_MAX_BYTES];
    const char *slash = strrchr(path, '/');
    if (!slash) strcpy(dir, ".");
    else {
        size_t n = (size_t)(slash - path) + 1;
        memcpy(dir, path, n);
        dir[n] = 0;
    }
    int fd = open(dir, O_RDONLY | O_DIRECTORY);
    if (fd < 0) return false;
    bool ok = fsync(fd) == 0;
    return close(fd) == 0 && ok;
#endif
}

static bool replace_file(const char *from, const char *to)
{
#ifdef _WIN32
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(from, to) == 0;
#endif
}

/* The whole text in its own file, on the disk; nothing left if it fails. */
static bool write_stage(const char *stage, const char *text)
{
    FILE *f = io_fault("open") ? NULL : fopen(stage, "wb");
    if (f == NULL) {
        return false;
    }
    size_t n = strlen(text);
    size_t bytes = io_fault("short") ? n / 2 : n;
    size_t written = fwrite(text, 1, bytes, f);
#ifdef RATOS_TEST_IO
    if (written < n && fflush(f) == 0) (void)io_fault("partial");
#endif
    bool ok = written == n && !ferror(f) && sync_file(f);
    ok = fclose(f) == 0 && ok && !io_fault("close");
    if (!ok) {
        remove(stage);
        return false;
    }
    (void)io_fault("written");
    return true;
}

/* The committed file becomes the backup. */
static bool rotate(const char *path, const char *bak)
{
    if (!sync_parent(path) || io_fault("rotate") || !replace_file(path, bak) || !sync_parent(path)) {
        return false;
    }
    (void)io_fault("rotated");
    return true;
}

static bool publish(const char *stage, const char *path, const char *bak)
{
    if (io_fault("publish") || !replace_file(stage, path)) {
        /* Readers can still use .bak. Never discard it for a failed rollback. */
        if (!file_exists(bak)) remove(stage);
        return false;
    }
    (void)io_fault("published");
    return sync_parent(path);
}

static bool write_and_rotate(const char *path, const char *text)
{
    char tmp[PATH_MAX_BYTES];
    char bak[PATH_MAX_BYTES];
    char retry[PATH_MAX_BYTES];
    if (!beside(path, ".tmp", tmp, sizeof tmp) || !beside(path, ".bak", bak, sizeof bak) ||
        !beside(path, ".new", retry, sizeof retry)) {
        return false;
    }
    /* A sealed .tmp may be the only surviving generation. Never truncate it. */
    const char *stage = file_exists(tmp) ? retry : tmp;
    if (!write_stage(stage, text)) {
        return false;
    }
    if (file_exists(path)) {
        /* If both committed files were damaged, keep a complete sealed
         * candidate visible to readers throughout the rotation. */
        if (stage == retry) {
            if (!replace_file(retry, tmp)) {
                remove(retry);
                return false;
            }
            stage = tmp;
        }
        if (!rotate(path, bak)) {
            return false;
        }
    }
    if (!publish(stage, path, bak)) {
        return false;
    }
    remove(stage == retry ? tmp : retry);
    return true;
}

/* The disk already has this text, whole and in its final place. */
static bool already_there(const char *path, const char *text)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    char part[4096];
    size_t n;
    bool same = true;
    while (same && (n = fread(part, 1, sizeof part, f)) > 0) {
        same = strnlen(text, n) == n && memcmp(part, text, n) == 0;
        text += same ? n : 0;
    }
    same = same && !ferror(f) && *text == 0;
    fclose(f);
    return same;
}

static FileWork work;

FileWork file_work(void)
{
    return work;
}

static double wall_seconds(void)
{
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

bool file_write(const char *path, const char *text)
{
    /* Scenes save when the player leaves them, changed or not. The second
     * save is still made, because it is the one that leaves a .bak. */
    char bak[PATH_MAX_BYTES];
    if (beside(path, ".bak", bak, sizeof bak) && file_exists(bak) && already_there(path, text)) {
        return true;
    }
    const double begin = wall_seconds();
    const bool ok = write_and_rotate(path, text);
    work.seconds += wall_seconds() - begin;
    work.writes++;
    return ok;
}

bool file_read(const char *path, char *out, size_t size)
{
    if (size == 0) return false;
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    size_t n = fread(out, 1, size, f);
    bool failed = ferror(f) != 0 || memchr(out, 0, n) != NULL;
    fclose(f);
    if (failed) return false;
    if (n == size) {
        out[size - 1] = 0;
        return false;
    }
    out[n] = 0;
    return true;
}

bool file_read_or_backup(const char *path, char *out, size_t size)
{
    char bak[PATH_MAX_BYTES];
    return file_read(path, out, size) || (beside(path, ".bak", bak, sizeof bak) && file_read(bak, out, size));
}

/* --- records ------------------------------------------------------------------ */

#define SEAL "end "
#define SEAL_BYTES 13  /* "end 0123abcd\n" */

static uint32_t sum_of(const char *text, size_t len)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; i++) {
        h = (h ^ (unsigned char)text[i]) * 16777619u;
    }
    return h;
}

bool file_write_record(const char *path, const char *text)
{
    const size_t size = strlen(text) + 8 + SEAL_BYTES + 1;
    char *sealed = malloc(size);
    if (sealed == NULL) {
        return false;
    }
    const size_t len = (size_t)snprintf(sealed, size, "#sealed\n%s", text);
    snprintf(sealed + len, size - len, SEAL "%08x\n", (unsigned)sum_of(sealed, len));
    const bool ok = file_write(path, sealed);
    free(sealed);
    return ok;
}

static bool starts(const char *text, const char *prefix)
{
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

/* Older Windows saves used text mode. Leave sealed records byte-exact. */
static const char *skip_legacy_header(const char *text, const char *header)
{
    if (!starts(text, header)) return text;
    const char *end = text + strlen(header);
    if (*end == '\r') ++end;
    return *end == '\n' ? end + 1 : text;
}

/* Recognize the first row of each pre-seal format. Never downgrade a
 * damaged envelope to legacy, even if the entire header disappeared. */
static bool legacy(const char *text)
{
    if (strstr(text, "\nend ") != NULL) return false;
    text = skip_legacy_header(text, "# RatOS farm");
    text = skip_legacy_header(text, "# RatOS campaign");
    text = skip_legacy_header(text, "# RatOS save");
    if (starts(text, "units=")) return strspn(text + 6, "0123456789") > 0;
    if (starts(text, "name=")) return strcspn(text + 5, "\r\n") > 0 && strstr(text, "\ncreated=") != NULL;
    if (starts(text, "last ")) return strcspn(text + 5, " \r\n") > 0 && strstr(text, "\nmission ") != NULL;
    if (starts(text, "done cp_")) return true; /* pre-seal PR #96 catalog record */
    int fields = 11; /* original match history */
    if (starts(text, "next ")) { text += 5; fields = 6; }
    else if (starts(text, "colony ")) { text += 7; fields = 6; }
    else if (starts(text, "desk ")) {
        if (!strstr(text, "\nmatch ")) return false;
        text += 5;
        fields = 6;
    } else if (starts(text, "v2 ")) text += 3;
    else if (starts(text, "v3 ")) { text += 3; fields = 15; }
    for (int i = 0; i < fields; ++i) {
        if (*text == '-') ++text;
        size_t n = strspn(text, "0123456789");
        if (n == 0 || n > 20) return false;
        text += n;
        if (i + 1 < fields && *text++ != ' ') return false;
    }
    return fields == 6 ? *text == '\n' || *text == '\r' : *text == ' ' && text[1] != 0;
}

static bool intact(const char *text, bool temporary)
{
    if (!starts(text, "#sealed\n")) return !temporary && legacy(text);
    size_t len = strlen(text);
    if (len < 8 + SEAL_BYTES) return false;
    char seal[SEAL_BYTES + 1];
    len -= SEAL_BYTES;
    snprintf(seal, sizeof seal, SEAL "%08x\n", (unsigned)sum_of(text, len));
    return strcmp(text + len, seal) == 0;
}

bool file_load_record_from(const char *path, char *out, size_t size, RecordReader accept, void *ctx, int *source)
{
    static const char *const suffix[] = {"", ".bak", ".tmp"};
    char candidate[PATH_MAX_BYTES];
    for (int i = 0; i < 3; ++i) {
        if (beside(path, suffix[i], candidate, sizeof candidate) &&
            file_read(candidate, out, size) && intact(out, i == 2) &&
            (!accept || accept(ctx, out))) {
            if (source != NULL) {
                *source = i;
            }
            return true;
        }
    }
    return false;
}

bool file_load_record(const char *path, char *out, size_t size, RecordReader accept, void *ctx)
{
    return file_load_record_from(path, out, size, accept, ctx, NULL);
}

bool file_read_record(const char *path, char *out, size_t size)
{
    return file_load_record(path, out, size, NULL, NULL);
}

void file_remove_all(const char *path)
{
    static const char *const suffixes[] = {"", ".bak", ".tmp", ".new"};
    char name[PATH_MAX_BYTES];
    for (size_t i = 0; i < sizeof suffixes / sizeof suffixes[0]; i++) {
        if (beside(path, suffixes[i], name, sizeof name)) {
            remove(name);
        }
    }
}
