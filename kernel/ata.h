#ifndef FLUIDOS_ATA_H
#define FLUIDOS_ATA_H
#include <stdint.h>
int ata_init(void);
int ata_read(uint32_t lba, void *buffer);
int ata_write(uint32_t lba, const void *buffer);
int ata_flush(void);
#endif
