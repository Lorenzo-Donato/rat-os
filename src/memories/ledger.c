#include "memories/ledger.h"

int heap_ledger(const VmResult *vm, HeapEvent *out, int max)
{
    int count = 0;
    for (int i = 0; i < vm->trace_count && count < max; i++) {
        const VmSnapshot *now = &vm->trace[i];
        const VmSnapshot *next = i + 1 < vm->trace_count ? &vm->trace[i + 1] : &vm->last;
        const int bytes = next->heap_bytes - now->heap_bytes;
        const int blocks = next->heap_blocks - now->heap_blocks;
        if (bytes != 0 || blocks != 0) {
            out[count++] = (HeapEvent){i, now->line, now->file, bytes, blocks, next->heap_bytes};
        }
    }
    return count;
}

int heap_ledger_at(const HeapEvent *events, int count, int step)
{
    int at = -1;
    for (int i = 0; i < count && events[i].step < step; i++) {
        at = i;
    }
    return at;
}

/* A change made by step s shows from s + 1 on. */
int heap_ledger_jump(const HeapEvent *events, int count, int step, int dir)
{
    if (dir > 0) {
        for (int i = 0; i < count; i++) {
            if (events[i].step + 1 > step) return events[i].step + 1;
        }
    } else {
        for (int i = count - 1; i >= 0; i--) {
            if (events[i].step + 1 < step) return events[i].step + 1;
        }
    }
    return step;
}
