#include "core/starters.h"

#include <stdint.h>
#include <string.h>

/* Fingerprints (FNV-1a, without the blank end) of first codes that were
 * replaced. Add the old one here when changing a starter. */
static const uint32_t old[] = {
    0x7E642578u, /* acordar */
    0xFE02F39Bu, /* racao */
    0x4D2DD286u, /* ronda */
    0x2E46F133u, /* alarme */
    0x2E592E57u, /* limita */
    0xCDC34A22u, /* salas */
    0x5BE72427u, /* mdc */
    0xCF257E82u, /* ordenar */
    0xB66DD6A7u, /* troca */
    0xC78036D2u, /* extremos */
    0x6453E58Eu, /* passo */
    0xF1B7ADB7u, /* curva */
    0x1A8467ABu, /* entrega */
    0xD1F2DAB0u, /* dentes */
    0xE81E49C1u, /* caminho */
    0x9C552CC6u, /* rota */
    0x8F37B056u, /* radar */
    0x1DEA8043u, /* migalhas */
};

bool starter_outdated(const char *text)
{
    size_t n = strlen(text);
    while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == ' ')) {
        n--;
    }
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        h = (h ^ (unsigned char)text[i]) * 16777619u;
    }
    for (size_t i = 0; i < sizeof old / sizeof old[0]; i++) {
        if (old[i] == h) {
            return true;
        }
    }
    return false;
}
