#include "disk.h"

#include "disco.h"
#include "ports.h"

/* @pt As portas do primeiro controlador de disco. */
/* @en The ports of the first disk controller. */
enum { DATA = 0x1F0, COUNT = 0x1F2, LOW, MIDDLE, HIGH, DRIVE, COMMAND };
enum { BUSY = 0x80, READY = 0x08, BROKEN = 0x21, TRIES = 1000000, AT_ONCE = 128 };

static bool wait_data(void)
{
    for (int i = 0; i < TRIES; i++) {
        uint8_t status = port_read(COMMAND);
        if (status == 0xFF || ((status & BUSY) == 0 && (status & BROKEN) != 0)) {
            return false;
        }
        if ((status & BUSY) == 0 && (status & READY) != 0) {
            return true;
        }
    }
    return false;
}

static bool ask(uint32_t sector, int count)
{
    Pedido p = {0};
    pedido(&p, sector, count);
    if (p.ordem != LER) {
        return false;
    }
    port_write(DRIVE, p.unidade);
    port_write(COUNT, p.quantos);
    port_write(LOW, p.baixo);
    port_write(MIDDLE, p.meio);
    port_write(HIGH, p.alto);
    port_write(COMMAND, p.ordem);
    /* @pt O disco leva um instante para se dizer ocupado: quatro leituras. */
    /* @en The disk takes a moment to say it is busy: four reads. */
    for (int i = 0; i < 4; i++) {
        port_read(COMMAND);
    }
    return true;
}

bool disk_read(uint32_t sector, int count, void *to)
{
    char *at = to;
    while (count > 0) {
        int now = count < AT_ONCE ? count : AT_ONCE;
        if (!ask(sector, now)) {
            return false;
        }
        for (int i = 0; i < now; i++, at += SETOR) {
            if (!wait_data()) {
                return false;
            }
            port_read_words(DATA, at, SETOR / 2);
        }
        sector += (uint32_t)now;
        count -= now;
    }
    return true;
}
