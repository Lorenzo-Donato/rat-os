#ifndef MULTIBOOT_H
#define MULTIBOOT_H

#include <stdint.h>

enum { MULTIBOOT = 0x2BADB002, HAS_MEMORY = 1, HAS_COMMAND = 4, HAS_MAP = 64, HAS_LOADER = 512 };

/* @pt O começo do que o Multiboot deixa na memória para o kernel. */
/* @en The beginning of what Multiboot leaves in memory for the kernel. */
typedef struct {
    uint32_t flags;
    uint32_t lower_kib;
    uint32_t upper_kib;
    uint32_t boot_device;
    const char *command;
    uint32_t modules[2];
    uint32_t symbols[4];
    uint32_t map_bytes;
    uint32_t map;
    uint32_t drives[2];
    uint32_t config;
    const char *loader;
} BootInfo;

/* @pt Um item do mapa. size não conta a si mesmo. */
/* @en One item of the map. size does not count itself. */
typedef struct __attribute__((packed)) {
    uint32_t size;
    uint64_t start;
    uint64_t bytes;
    uint32_t type;
} MapItem;

#endif
