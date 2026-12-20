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

bool file_load_record(const char *path, char *out, size_t size, RecordReader accept, void *ctx)
{
    static const char *const suffix[] = {"", ".bak", ".tmp"};
    char candidate[PATH_MAX_BYTES];
    for (int i = 0; i < 3; ++i) {
        if (beside(path, suffix[i], candidate, sizeof candidate) &&
            file_read(candidate, out, size) && intact(out, i == 2) &&
            (!accept || accept(ctx, out))) return true;
    }
    return false;
}

bool file_read_record(const char *path, char *out, size_t size)
{
    return file_load_record(path, out, size, NULL, NULL);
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
