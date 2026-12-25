/* @pt A memória: o mapa da máquina, páginas inteiras e, dentro de uma delas, */
/* @pt um heap para pedidos pequenos. */
/* @en Memory: the map of the machine, whole pages and, inside one of them, a */
/* @en heap for small requests. */
#include "memory.h"

#include "memoria.h"

enum { REGIONS = 16, POOL = 1024 };

/* @pt O fim do kernel; quem sabe é o ligador (kernel.ld). */
/* @en The end of the kernel; the linker knows it (kernel.ld). */
extern char kernel_end[];

static Regiao regions[REGIONS];
static uint8_t taken[POOL / 8];
static uint32_t pool_start;
static int pool_pages;
static Cabecalho *heap;
static int heap_bytes;

/* @pt O mapa vem em 64 bits; o kernel só alcança 4 GiB. */
/* @en The map comes in 64 bits; the kernel only reaches 4 GiB. */
static int read_map(const BootInfo *info)
{
    const uint64_t limit = 0xFFFFF000u;
    int count = 0;
    uint32_t at = info->map;
    while ((info->flags & HAS_MAP) != 0 && at < info->map + info->map_bytes && count < REGIONS) {
        const MapItem *item = (const MapItem *)at;
        if (item->start < limit) {
            uint64_t room = limit - item->start;
            uint64_t bytes = item->bytes < room ? item->bytes : room;
            regions[count++] = (Regiao){(uint32_t)item->start, (uint32_t)bytes, item->type};
        }
        at += item->size + sizeof item->size;
    }
    return count;
}

/* @pt As páginas que o kernel empresta começam logo depois dele. */
/* @en The pages the kernel lends start right after it. */
static void find_pool(int count)
{
    pool_start = ((uint32_t)kernel_end + PAGINA - 1) / PAGINA * PAGINA;
    for (int i = 0; i < count; i++) {
        uint32_t end = regions[i].inicio + regions[i].tamanho;
        if (regions[i].tipo == LIVRE && regions[i].inicio <= pool_start && pool_start < end) {
            uint32_t pages = (end - pool_start) / PAGINA;
            pool_pages = pages < POOL ? (int)pages : POOL;
        }
    }
}

int memory_start(const BootInfo *info)
{
    int count = read_map(info);
    find_pool(count);
    return paginas(regions, count);
}

void *memory_page(void)
{
    int i = quadro(taken, pool_pages);
    return i < 0 ? 0 : (void *)(pool_start + (uint32_t)i * PAGINA);
}

int memory_pages_used(void)
{
    int used = 0;
    for (int i = 0; i < pool_pages; i++) {
        used += taken[i / 8] >> i % 8 & 1;
    }
    return used;
}

uint32_t memory_end(void)
{
    return pool_start + (uint32_t)pool_pages * PAGINA;
}

void memory_heap_start(void *start, int bytes)
{
    heap = start;
    heap_bytes = bytes;
    if (heap != 0) {
        *heap = (Cabecalho){bytes - (int)sizeof *heap, 1};
    }
}

static char *heap_end(void)
{
    return (char *)heap + heap_bytes;
}

bool memory_heap(void)
{
    return heap != 0;
}

void *memory_take(int bytes)
{
    return heap == 0 ? 0 : kmalloc(heap, heap_end(), bytes);
}

void memory_give(void *p)
{
    if (heap != 0) {
        kfree(heap, heap_end(), p);
    }
}

int memory_left(void)
{
    int left = 0;
    for (char *at = (char *)heap; heap != 0 && at < heap_end();) {
        const Cabecalho *block = (const Cabecalho *)at;
        left += block->livre ? block->tamanho : 0;
        at += sizeof *block + (uint32_t)block->tamanho;
    }
    return left;
}
