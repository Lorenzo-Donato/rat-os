/* The memory rats share, and what the monitor watches in it. */
#include <stdio.h>
#include <string.h>

#include "arena/bot_api.h"
#include "arena/bot_api_parts.h"

/* Past the part that is everyone's, only what grab() gave. */
static void check_shared(const BotCtx *c, int32_t slot, const char *fn)
{
    if (slot < 0 || slot >= ARENA_SHARED_MAX) {
        vm_host_fail("%s(%d): o mural da colônia tem %d posições, de 0 a %d", fn, slot, ARENA_SHARED, ARENA_SHARED - 1);
    }
    if (slot >= ARENA_SHARED && !archive_holds(c->arena, c->side, slot)) {
        vm_host_fail("%s(%d): esse pedaço do arquivo não foi pedido com grab(), ou já foi devolvido", fn, slot);
    }
}

/* --- what the monitor watches ---------------------------------------------------- */

static BotWatch watched[BOT_WATCH_MAX];
static int watched_count;
typedef struct {
    bool hit, shared;
    int slot, unit;
} WatchHit;
static WatchHit watched_last;

void bot_watch_reset(void)
{
    watched_count = 0;
    memset(&watched_last, 0, sizeof watched_last);
}

void bot_watch_add(bool shared, int from, int to)
{
    if (watched_count < BOT_WATCH_MAX && from <= to) {
        watched[watched_count++] = (BotWatch){shared, from, to};
    }
}

bool bot_watch_hit(bool *shared, int *slot, int *unit)
{
    if (!watched_last.hit) {
        return false;
    }
    if (shared != NULL) *shared = watched_last.shared;
    if (slot != NULL) *slot = watched_last.slot;
    if (unit != NULL) *unit = watched_last.unit;
    return true;
}

/* The first watched region touched, and by which rat. */
static void note_watch(const BotCtx *c, bool shared, int slot)
{
    if (c->side != SIDE_COLONY || watched_last.hit) {
        return;
    }
    for (int i = 0; i < watched_count; i++) {
        if (watched[i].shared == shared && slot >= watched[i].from && slot <= watched[i].to) {
            watched_last = (WatchHit){true, shared, slot, c->index};
            return;
        }
    }
}

const MemoryEvent *bot_access(const MemoryHistory *history, int unit, int offset)
{
    for (int i = 0; i < history->count; i++) {
        int index = (history->next + MEMORY_HISTORY - 1 - i) % MEMORY_HISTORY;
        const MemoryEvent *ev = &history->events[index];
        if ((ev->shared || ev->unit == unit) && offset-- == 0) return ev;
    }
    return NULL;
}

/* Keeps the last read and the last write of the turn, for the monitor. */
void observe_memory(const BotCtx *c, bool shared, int slot, bool write, int32_t old, int32_t value)
{
    note_watch(c, shared, slot);
    if (c->report == NULL) {
        return;
    }
    MemoryAccess *pair = shared ? c->report->board : c->report->personal;
    const MemoryAccess access = {slot, old, value, write, true};
    pair[write ? 1 : 0] = access;
    MemoryHistory *h = c->program ? c->program->history : NULL;
    if (h == NULL || c->side != SIDE_COLONY || c->report->ally || (c->index < 0 && !shared)) return;
    MemoryEvent *ev = &h->events[h->next];
    *ev = (MemoryEvent){.access = access, .turn = h->turn, .unit = caller(c)->id, .line = vm_host_line(),
                        .shared = shared, .revision = c->program->revision};
    const char *path = NULL;
    if (bot_source_at(c->program, vm_host_file(), &path) != NULL) {
        snprintf(ev->path, sizeof ev->path, "%s", path);
    }
    h->next = (h->next + 1) % MEMORY_HISTORY;
    if (h->count < MEMORY_HISTORY) h->count++;
    else h->truncated = true;
}

int32_t api_shared(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_shared(ctx, args[0], "shared");
    const int32_t value = our_colony(ctx)->shared[args[0]];
    observe_memory(ctx, true, args[0], false, value, value);
    return value;
}

int32_t api_grab(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    return c->arena->goal_kind == GOAL_RIVAL ? archive_grab(c->arena, c->side, args[0]) : -1;
}

int32_t api_release(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    BotCtx *c = ctx;
    if (!archive_release(c->arena, c->side, args[0])) {
        vm_host_fail("release(%d): nenhum pedaço do arquivo começa aí", args[0]);
    }
    return 0;
}

int32_t api_share(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_shared(ctx, args[0], "share");
    BotCtx *c = ctx;
    observe_memory(c, true, args[0], true, our_colony(ctx)->shared[args[0]], args[1]);
    c->arena->colony[c->side].shared[args[0]] = args[1];
    return 0;
}
