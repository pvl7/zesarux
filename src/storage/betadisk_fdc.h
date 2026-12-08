/* GPL-3.0-or-later. Controlador de lectura para Pentagon + TRD. */
#ifndef BETADISK_FDC_H
#define BETADISK_FDC_H
#include <stdint.h>
#include <stddef.h>
struct betadisk_fdc {
    uint8_t track, sector, data, cylinder, side, drive, command, error;
    int direction, position, length, intrq, irq_pending, type1;
    uint64_t first_byte, busy_until;
    uint8_t buffer[256];
};
void betadisk_fdc_reset(struct betadisk_fdc *f);
uint8_t betadisk_fdc_read(struct betadisk_fdc *f, uint8_t port, uint64_t now);
void betadisk_fdc_write(struct betadisk_fdc *f, uint8_t port, uint8_t value,
                       uint64_t now, const uint8_t *disk, size_t size);
#endif
