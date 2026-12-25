/* @pt O carregador, já em 32 bits: lê o kernel do disco com pedido, põe cada */
/* @pt pedaço no lugar com carrega e pula para ele, dizendo o que o Multiboot */
/* @pt diria. O kernel nem percebe a diferença. */
/* @en The loader, now in 32 bits: it reads the kernel from the disk with */
/* @en pedido, puts each stretch in place with carrega and jumps to it, saying */
/* @en what Multiboot would say. The kernel does not even notice. */
#include <stdint.h>

#include "cpu.h"
#include "disco.h"
#include "disk.h"
#include "messages.h"
#include "multiboot.h"
#include "video.h"

/* @pt O cabeçalho de um arquivo ELF de 32 bits. */
/* @en The header of a 32-bit ELF file. */
typedef struct {
    uint32_t magic;
    uint8_t kind[12];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint32_t entry;
    uint32_t segments;
    uint32_t sections;
    uint32_t flags;
    uint16_t bytes;
    uint16_t segment_bytes;
    uint16_t segment_count;
} Elf;
enum { ELF = 0x464C457F, IMAGE = 0x7C00, MIB = 0x100000, SEGMENTS = 16 };

/* @pt O arquivo espera aqui, longe de onde o kernel vai morar. */
/* @en The file waits here, far from where the kernel will live. */
static char *const file = (char *)(4 * MIB);
static uint16_t *const screen = (uint16_t *)0xB8000;

/* @pt O carrega escreve em memoria + endereco. A base é MIB, não nula, e os
 * @pt endereços dos segmentos viram deslocamentos a partir dela. */
/* @en carrega writes to memoria + endereco. The base is MIB, not null, and
 * @en the segment addresses become offsets from it. */
static Segmento segments[SEGMENTS];

/* @pt De disk.ld e de disk_boot.S. */
/* @en From disk.ld and from disk_boot.S. */
extern char kernel_start[], kernel_stop[];
extern char map_items[];
extern uint32_t map_bytes;

_Noreturn void loader_main(void);

_Noreturn static void give_up(const char *why)
{
    escreve(screen, COLUNAS, why, PANICO);
    for (;;) {
        cpu_off();
        cpu_sleep();
    }
}

/* @pt A memória acima de 1 MiB, em KiB. */
/* @en The memory above 1 MiB, in KiB. */
static uint32_t upper_kib(void)
{
    for (uint32_t at = 0; at < map_bytes; at += sizeof(MapItem)) {
        const MapItem *item = (const MapItem *)(map_items + at);
        if (item->start == MIB) {
            return (uint32_t)(item->bytes >> 10);
        }
    }
    return 0;
}

_Noreturn static void jump(uint32_t entry)
{
    static BootInfo info;
    info.flags = HAS_MEMORY | HAS_MAP | HAS_LOADER;
    info.lower_kib = 640;
    info.upper_kib = upper_kib();
    info.map = (uint32_t)map_items;
    info.map_bytes = map_bytes;
    info.loader = "RatLoader";
    /* @pt "memory" avisa que o kernel vai ler info. Sem isso, o compilador */
    /* @pt pode achar que ninguém a lê e não a preencher: o GCC 14 faz assim. */
    /* @en "memory" says that the kernel will read info. Without it, the */
    /* @en compiler may think no one does and not fill it: GCC 14 does so. */
    __asm__ volatile("jmp *%2" : : "a"(MULTIBOOT), "b"(&info), "r"(entry) : "memory");
    __builtin_unreachable();
}

_Noreturn void loader_main(void)
{
    uint32_t sector = (uint32_t)(kernel_start - (char *)IMAGE) / SETOR;
    int count = (kernel_stop - kernel_start) / SETOR;
    for (int i = 0; i < COLUNAS * LINHAS; i++) {
        screen[i] = celula(' ', 0x0F);
    }
    escreve(screen, 0, SAY_READING, 0x0A);
    if (!disk_read(sector, count, file)) {
        give_up(SAY_NO_DISK);
    }
    const Elf *elf = (const Elf *)file;
    if (elf->magic != ELF) {
        give_up(SAY_NOT_ELF);
    }
    if (elf->segment_count > SEGMENTS) {
        give_up(SAY_NOT_LOADED);
    }
    const Segmento *from = (const Segmento *)(file + elf->segments);
    for (int i = 0; i < elf->segment_count; i++) {
        segments[i] = from[i];
        if (segments[i].tipo != CARREGAR) {
            continue;
        }
        if (segments[i].endereco < MIB || segments[i].fisico < MIB) {
            give_up(SAY_NOT_LOADED);
        }
        segments[i].endereco -= MIB;
        segments[i].fisico -= MIB;
    }
    if (carrega(file, segments, elf->segment_count, (char *)MIB) == 0) {
        give_up(SAY_NOT_LOADED);
    }
    jump(elf->entry);
}
