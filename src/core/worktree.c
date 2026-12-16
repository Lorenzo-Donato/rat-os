#include "core/worktree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/i18n.h"

#define WT_MAGIC "RATWT 1\n"

void wt_init(Worktree *wt)
{
    memset(wt, 0, sizeof *wt);
}

void wt_free(Worktree *wt)
{
    for (int i = 0; i < wt->count; i++) {
        free(wt->nodes[i].text);
    }
    memset(wt, 0, sizeof *wt);
}

static bool name_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '-' || c == '.';
}

WtError wt_resolve(const char *cwd, const char *input, char *out, size_t size)
{
    char parts[WT_MAX_DEPTH + 1][WT_NAME_MAX + 1];
    int depth = 0;
    const char *sources[2] = {cwd, input};
    int first = (input[0] == '/') ? 1 : 0;
    for (int s = first; s < 2; s++) {
        const char *p = sources[s];
        while (*p != 0) {
            while (*p == '/') {
                p++;
            }
            if (*p == 0) {
                break;
            }
            char part[WT_NAME_MAX + 2];
            size_t n = 0;
            while (*p != 0 && *p != '/') {
                if (!name_char(*p) || n > WT_NAME_MAX) {
                    return WT_BAD_PATH;
                }
                part[n++] = *p++;
            }
            part[n] = 0;
            if (n > WT_NAME_MAX) {
                return WT_BAD_PATH;
            }
            if (strcmp(part, ".") == 0) {
                continue;
            }
            if (strcmp(part, "..") == 0) {
                if (depth == 0) {
                    return WT_BAD_PATH; /* never above the project */
                }
                depth--;
                continue;
            }
            if (depth > WT_MAX_DEPTH) {
                return WT_BAD_PATH;
            }
            memcpy(parts[depth], part, n + 1);
            depth++;
        }
    }
    if (depth > WT_MAX_DEPTH + 1) {
        return WT_BAD_PATH;
    }
    size_t len = 0;
    for (int i = 0; i < depth; i++) {
        len += strlen(parts[i]) + (i > 0 ? 1 : 0);
    }
    if (len >= WT_PATH_BYTES || len >= size) {
        return WT_BAD_PATH;
    }
    out[0] = 0;
    for (int i = 0; i < depth; i++) {
        if (i > 0) {
            strcat(out, "/");
        }
        strcat(out, parts[i]);
    }
    return WT_OK;
}

/* A stored path is already clean; this rejects anything that is not. */
static bool clean_path(const char *path)
{
    char again[WT_PATH_BYTES];
    return path[0] != 0 && wt_resolve("", path, again, sizeof again) == WT_OK && strcmp(again, path) == 0;
}

int wt_find(const Worktree *wt, const char *path)
{
    for (int i = 0; i < wt->count; i++) {
        if (strcmp(wt->nodes[i].path, path) == 0) {
            return i;
        }
    }
    return -1;
}

bool wt_is_dir(const Worktree *wt, const char *path)
{
    if (path[0] == 0) {
        return true;
    }
    int i = wt_find(wt, path);
    return i >= 0 && wt->nodes[i].is_dir;
}

const char *wt_read(const Worktree *wt, const char *path)
{
    int i = wt_find(wt, path);
    return (i >= 0 && !wt->nodes[i].is_dir) ? wt->nodes[i].text : NULL;
}

const char *wt_basename(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

int wt_depth(const char *path)
{
    int d = 0;
    for (const char *p = path; *p != 0; p++) {
        if (*p == '/') {
            d++;
        }
    }
    return d;
}

static bool parent_exists(const Worktree *wt, const char *path)
{
    char parent[WT_PATH_BYTES];
    snprintf(parent, sizeof parent, "%s", path);
    char *slash = strrchr(parent, '/');
    if (slash == NULL) {
        return true;
    }
    *slash = 0;
    return wt_is_dir(wt, parent);
}

/* Sorting puts '/' before every other character, so "src/a" comes right
 * after "src" and before "src-old". */
static int path_cmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        unsigned char ca = (unsigned char)(*a == '/' ? 1 : *a);
        unsigned char cb = (unsigned char)(*b == '/' ? 1 : *b);
        if (ca != cb || ca == 0) {
            return (int)ca - (int)cb;
        }
    }
}

static WtError insert(Worktree *wt, const char *path, bool is_dir, const char *text)
{
    if (!clean_path(path)) {
        return WT_BAD_PATH;
    }
    if (wt_depth(path) >= WT_MAX_DEPTH + (is_dir ? 0 : 1)) {
        return WT_BAD_PATH;
    }
    if (wt_find(wt, path) >= 0) {
        return WT_EXISTS;
    }
    if (!parent_exists(wt, path)) {
        return WT_NO_PARENT;
    }
    if (wt->count == WT_MAX_NODES) {
        return WT_FULL;
    }
    size_t len = text != NULL ? strlen(text) : 0;
    if (len > WT_FILE_MAX) {
        return WT_TOO_BIG;
    }
    if (wt->total + len > WT_TOTAL_MAX) {
        return WT_FULL;
    }
    char *copy = NULL;
    if (!is_dir) {
        copy = malloc(len + 1);
        if (copy == NULL) {
            return WT_FULL;
        }
        memcpy(copy, text != NULL ? text : "", len + 1);
    }
    int at = 0;
    while (at < wt->count && path_cmp(wt->nodes[at].path, path) < 0) {
        at++;
    }
    memmove(&wt->nodes[at + 1], &wt->nodes[at], sizeof(WtNode) * (size_t)(wt->count - at));
    WtNode *n = &wt->nodes[at];
    memset(n, 0, sizeof *n);
    snprintf(n->path, sizeof n->path, "%s", path);
    n->is_dir = is_dir;
    n->text = copy;
    n->len = len;
    wt->count++;
    wt->total += len;
    return WT_OK;
}

WtError wt_mkdir(Worktree *wt, const char *path)
{
    return insert(wt, path, true, NULL);
}

WtError wt_touch(Worktree *wt, const char *path)
{
    int i = wt_find(wt, path);
    if (i >= 0) {
        return wt->nodes[i].is_dir ? WT_IS_DIR : WT_OK;
    }
    return insert(wt, path, false, "");
}

WtError wt_write(Worktree *wt, const char *path, const char *text)
{
    int i = wt_find(wt, path);
    if (i < 0) {
        return insert(wt, path, false, text);
    }
    WtNode *n = &wt->nodes[i];
    if (n->is_dir) {
        return WT_IS_DIR;
    }
    size_t len = strlen(text);
    if (len > WT_FILE_MAX) {
        return WT_TOO_BIG;
    }
    if (wt->total - n->len + len > WT_TOTAL_MAX) {
        return WT_FULL;
    }
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        return WT_FULL;
    }
    memcpy(copy, text, len + 1);
    free(n->text);
    wt->total = wt->total - n->len + len;
    n->text = copy;
    n->len = len;
    return WT_OK;
}

static bool is_inside(const char *path, const char *dir)
{
    size_t n = strlen(dir);
    return strncmp(path, dir, n) == 0 && path[n] == '/';
}

static void drop(Worktree *wt, int i)
{
    wt->total -= wt->nodes[i].len;
    free(wt->nodes[i].text);
    memmove(&wt->nodes[i], &wt->nodes[i + 1], sizeof(WtNode) * (size_t)(wt->count - i - 1));
    wt->count--;
}

WtError wt_remove(Worktree *wt, const char *path, bool recursive)
{
    if (path[0] == 0) {
        return WT_BAD_PATH; /* the root stays */
    }
    int i = wt_find(wt, path);
    if (i < 0) {
        return WT_NOT_FOUND;
    }
    if (wt->nodes[i].is_dir) {
        bool has_children = i + 1 < wt->count && is_inside(wt->nodes[i + 1].path, path);
        if (has_children && !recursive) {
            return WT_NOT_EMPTY;
        }
        while (i + 1 < wt->count && is_inside(wt->nodes[i + 1].path, path)) {
            drop(wt, i + 1);
        }
    }
    drop(wt, i);
    return WT_OK;
}

static int cmp_nodes(const void *a, const void *b)
{
    return path_cmp(((const WtNode *)a)->path, ((const WtNode *)b)->path);
}

WtError wt_move(Worktree *wt, const char *from, const char *to)
{
    int i = wt_find(wt, from);
    if (i < 0) {
        return WT_NOT_FOUND;
    }
    if (!clean_path(to)) {
        return WT_BAD_PATH;
    }
    if (strcmp(from, to) == 0) {
        return WT_OK;
    }
    if (wt_find(wt, to) >= 0) {
        return WT_EXISTS;
    }
    if (!parent_exists(wt, to)) {
        return WT_NO_PARENT;
    }
    bool dir = wt->nodes[i].is_dir;
    if (dir && is_inside(to, from)) {
        return WT_INTO_ITSELF;
    }
    /* check every new path first, so a failed move changes nothing */
    size_t from_len = strlen(from);
    for (int k = 0; k < wt->count; k++) {
        const char *p = wt->nodes[k].path;
        if (k == i || (dir && is_inside(p, from))) {
            char moved[WT_PATH_BYTES * 2];
            snprintf(moved, sizeof moved, "%s%s", to, p + from_len);
            if (strlen(moved) >= WT_PATH_BYTES ||
                wt_depth(moved) >= WT_MAX_DEPTH + (wt->nodes[k].is_dir ? 0 : 1)) {
                return WT_BAD_PATH;
            }
        }
    }
    for (int k = 0; k < wt->count; k++) {
        WtNode *n = &wt->nodes[k];
        if (k == i || (dir && is_inside(n->path, from))) {
            char moved[WT_PATH_BYTES * 2];
            snprintf(moved, sizeof moved, "%s%s", to, n->path + from_len);
            memcpy(n->path, moved, strlen(moved) + 1); /* length checked above */
        }
    }
    qsort(wt->nodes, (size_t)wt->count, sizeof(WtNode), cmp_nodes);
    return WT_OK;
}

int wt_list(const Worktree *wt, const char *dir, int *out, int max)
{
    int n = 0;
    int want_depth = dir[0] == 0 ? 0 : wt_depth(dir) + 1;
    for (int i = 0; i < wt->count && n < max; i++) {
        const char *p = wt->nodes[i].path;
        if ((dir[0] == 0 || is_inside(p, dir)) && wt_depth(p) == want_depth) {
            out[n++] = i;
        }
    }
    return n;
}

/* --- archive ---------------------------------------------------------------- */

size_t wt_serialize(const Worktree *wt, char *out, size_t size)
{
    size_t need = 0;
#define EMIT(...)                                                        \
    do {                                                                 \
        int w = snprintf(size > need ? out + need : NULL, size > need ? size - need : 0, __VA_ARGS__); \
        need += w > 0 ? (size_t)w : 0;                                   \
    } while (0)
    EMIT("%s", WT_MAGIC);
    for (int i = 0; i < wt->count; i++) {
        const WtNode *n = &wt->nodes[i];
        if (n->is_dir) {
            EMIT("D %s\n", n->path);
        } else {
            EMIT("F %s %zu\n", n->path, n->len);
            if (size > need + n->len) {
                memcpy(out + need, n->text, n->len);
                out[need + n->len] = 0;
            }
            need += n->len;
            EMIT("\n");
        }
    }
    EMIT("END\n");
#undef EMIT
    if (size > 0 && need >= size) {
        out[size - 1] = 0;
    }
    return need;
}

static bool read_line(const char *data, size_t len, size_t *pos, char *line, size_t size)
{
    size_t n = 0;
    while (*pos < len && data[*pos] != '\n') {
        if (n + 1 >= size) {
            return false;
        }
        line[n++] = data[(*pos)++];
    }
    if (*pos >= len) {
        return false;
    }
    (*pos)++;
    line[n] = 0;
    return true;
}

bool wt_deserialize(Worktree *wt, const char *data, size_t len)
{
    size_t magic = strlen(WT_MAGIC);
    if (len < magic || memcmp(data, WT_MAGIC, magic) != 0) {
        return false;
    }
    Worktree fresh;
    wt_init(&fresh);
    size_t pos = magic;
    char line[WT_PATH_BYTES + 32];
    char *text = malloc(WT_FILE_MAX + 1);
    bool ok = text != NULL;
    bool ended = false;
    while (ok && !ended && read_line(data, len, &pos, line, sizeof line)) {
        if (strcmp(line, "END") == 0) {
            ended = true;
        } else if (line[0] == 'D' && line[1] == ' ') {
            ok = wt_mkdir(&fresh, line + 2) == WT_OK;
        } else if (line[0] == 'F' && line[1] == ' ') {
            char *space = strrchr(line + 2, ' ');
            if (space == NULL) {
                ok = false;
                break;
            }
            *space = 0;
            char *end = NULL;
            unsigned long size = strtoul(space + 1, &end, 10);
            if (end == space + 1 || *end != 0 || size > WT_FILE_MAX || pos + size + 1 > len ||
                data[pos + size] != '\n') {
                ok = false;
                break;
            }
            memcpy(text, data + pos, size);
            text[size] = 0;
            if (strlen(text) != size) {
                ok = false; /* a NUL inside a file means the archive is damaged */
                break;
            }
            pos += size + 1;
            ok = wt_write(&fresh, line + 2, text) == WT_OK;
        } else {
            ok = false;
        }
    }
    free(text);
    if (!ok || !ended) {
        wt_free(&fresh);
        return false;
    }
    wt_free(wt);
    *wt = fresh;
    return true;
}

bool wt_save(const Worktree *wt, const char *path)
{
    size_t need = wt_serialize(wt, NULL, 0);
    char *data = malloc(need + 1);
    if (data == NULL) {
        return false;
    }
    wt_serialize(wt, data, need + 1);
    char tmp[600];
    char bak[600];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    snprintf(bak, sizeof bak, "%s.bak", path);
    FILE *f = fopen(tmp, "wb");
    bool ok = f != NULL && fwrite(data, 1, need, f) == need;
    if (f != NULL && fclose(f) != 0) {
        ok = false;
    }
    free(data);
    if (!ok) {
        remove(tmp);
        return false;
    }
    remove(bak);
    rename(path, bak);   /* fails harmlessly on the first save */
    if (rename(tmp, path) != 0) {
        rename(bak, path);
        return false;
    }
    return true;
}

bool wt_load(Worktree *wt, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    size_t cap = WT_TOTAL_MAX + (size_t)WT_MAX_NODES * (WT_PATH_BYTES + 32) + 64;
    char *data = malloc(cap + 1);
    if (data == NULL) {
        fclose(f);
        return false;
    }
    size_t len = fread(data, 1, cap + 1, f);
    fclose(f);
    bool ok = len <= cap && wt_deserialize(wt, data, len);
    free(data);
    return ok;
}

bool wt_load_or_backup(Worktree *wt, const char *path)
{
    if (wt_load(wt, path)) {
        return true;
    }
    char bak[600];
    snprintf(bak, sizeof bak, "%s.bak", path);
    return wt_load(wt, bak);
}

const char *wt_error_text(WtError e)
{
    switch (e) {
    case WT_BAD_PATH: return tr(S_WT_BAD_PATH);
    case WT_EXISTS: return tr(S_WT_EXISTS);
    case WT_NOT_FOUND: return tr(S_WT_NOT_FOUND);
    case WT_NO_PARENT: return tr(S_WT_NO_PARENT);
    case WT_NOT_DIR: return tr(S_WT_NOT_DIR);
    case WT_IS_DIR: return tr(S_WT_IS_DIR);
    case WT_NOT_EMPTY: return tr(S_WT_NOT_EMPTY);
    case WT_FULL: return tr(S_WT_FULL);
    case WT_TOO_BIG: return tr(S_WT_TOO_BIG);
    case WT_INTO_ITSELF: return tr(S_WT_INTO_ITSELF);
    default: return "";
    }
}
