#include "core/files.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#  include <direct.h>
#  define MKDIR(p) _mkdir(p)
#else
#  define MKDIR(p) mkdir((p), 0700)
#endif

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

bool file_write(const char *path, const char *text)
{
    char tmp[700];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) {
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
#ifdef _WIN32
    remove(path); /* rename does not replace there */
#endif
    return rename(tmp, path) == 0;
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
