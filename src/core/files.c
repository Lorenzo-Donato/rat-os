#include "core/files.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#  include <direct.h>
#  define MKDIR(p) _mkdir(p)
#else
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

bool file_write(const char *path, const char *text)
{
    char tmp[PATH_MAX_BYTES];
    char bak[PATH_MAX_BYTES];
    if (!beside(path, ".tmp", tmp, sizeof tmp) || !beside(path, ".bak", bak, sizeof bak)) {
        return false;
    }
    FILE *f = fopen(tmp, "wb");
    if (f == NULL) {
        return false;
    }
    size_t n = strlen(text);
    bool ok = fwrite(text, 1, n, f) == n;
    ok = fclose(f) == 0 && ok;
    if (!ok) {
        remove(tmp);
        return false;
    }
    if (file_exists(path)) {
        remove(bak); /* on Windows rename does not replace */
        if (rename(path, bak) != 0) {
            remove(tmp);
            return false;
        }
    }
    if (rename(tmp, path) != 0) {
        if (!file_exists(path)) rename(bak, path);
        remove(tmp);
        return false;
    }
    return true;
}

bool file_read(const char *path, char *out, size_t size)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    size_t n = fread(out, 1, size, f);
    fclose(f);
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

static bool intact(const char *text)
{
    size_t len = strlen(text);
    if (strncmp(text, "#sealed\n", 8) != 0) {
        return len > 0; /* written by an older version */
    }
    char seal[SEAL_BYTES + 1];
    if (len < SEAL_BYTES) {
        return false;
    }
    len -= SEAL_BYTES;
    snprintf(seal, sizeof seal, SEAL "%08x\n", (unsigned)sum_of(text, len));
    return strcmp(text + len, seal) == 0;
}

bool file_read_record(const char *path, char *out, size_t size)
{
    char bak[PATH_MAX_BYTES];
    if ((file_read(path, out, size) && intact(out)) ||
        (beside(path, ".bak", bak, sizeof bak) && file_read(bak, out, size) && intact(out))) return true;
    /* On the first write there is no previous generation. Never accept
     * an unsealed temporary file as a legacy save. */
    char tmp[PATH_MAX_BYTES];
    return beside(path, ".tmp", tmp, sizeof tmp) && file_read(tmp, out, size) &&
           strncmp(out, "#sealed\n", 8) == 0 && intact(out);
}

void file_remove_all(const char *path)
{
    static const char *const suffixes[] = {"", ".bak", ".tmp"};
    char name[PATH_MAX_BYTES];
    for (int i = 0; i < 3; i++) {
        if (beside(path, suffixes[i], name, sizeof name)) {
            remove(name);
        }
    }
}
